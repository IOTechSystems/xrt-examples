/*
 * Copyright (c) 2026
 * IOTech Ltd
 *
 * Sensor monitor - see sensor_monitor.h.
 *
 * Config:
 *   Logger, Bus, ThreadPool  Components to use (required)
 *   AppId                    Sparkplug application id. Default: the XRT::Config NodeId
 *   Node                     Sparkplug edge node publishing the temperature sensor (required)
 *   Device                   Sparkplug device of the temperature sensor (required)
 *   Hysteresis               Degrees C below the high limit at which the alarm
 *                            output is switched off again. Default: 0.5
 *   SparkplugConfig          Sparkplug application settings (BIRTH cache,
 *                            preload, static mode, rebirths, ...)
 *
 * The Sparkplug namespace, group and MQTT bridge app ids come from the
 * XRT::Sparkplug component, via xrt_spg_app_config_init.
 */

#include <stdlib.h>
#include <string.h>

#include "iot/iot.h"
#include "xrt/bus.h"
#include "sparkplug/sparkplug_app.h"

#include "sensor_monitor.h"

#define TEMPERATURE_METRIC "temperature:present-value"
#define HIGH_LIMIT_METRIC "high-limit:present-value"
#define ALARM_METRIC "alarm-output:present-value"

#define DEFAULT_HYSTERESIS 0.5

/* What the sensor monitor needs to do after a new value */
typedef enum sensor_monitor_action_t
{
  SENSOR_MONITOR_NO_ACTION,
  SENSOR_MONITOR_ALARM_ON,
  SENSOR_MONITOR_ALARM_OFF
} sensor_monitor_action_t;

typedef struct sensor_monitor_t
{
  iot_component_t component;
  iot_logger_t *logger;
  iot_threadpool_t *pool;
  xrt_bus_t *bus;
  xrt_spg_app_t *spg_app;
  char *node;
  char *device;
  double hysteresis;
  pthread_mutex_t lock;
  bool have_temperature;
  bool have_high_limit;
  bool have_alarm;
  double temperature;
  double high_limit;
  bool alarm_on;
} sensor_monitor_t;

/* Records that the alarm output could not be set to the requested state, so
 * that the next update tries again. */
static void sensor_monitor_alarm_failed (sensor_monitor_t *sm, bool on, devsdk_quality_t quality)
{
  iot_log_warn (sm->logger, "could not switch alarm %s (quality 0x%x), will retry on the next update", on ? "on" : "off", (unsigned) quality);
  pthread_mutex_lock (&sm->lock);
  sm->alarm_on = !on;
  pthread_mutex_unlock (&sm->lock);
}

/* Handles the result of an alarm command once its DACK is received, or
 * DEVSDK_QUALITY_BAD_NO_COMMUNICATION if no DACK is received in time. */
static void sensor_monitor_alarm_result (sensor_monitor_t *sm, bool on, const devsdk_quality_t *qualities)
{
  if (qualities[0] == DEVSDK_QUALITY_GOOD)
  {
    iot_log_info (sm->logger, "alarm switched %s", on ? "on" : "off");
  }
  else
  {
    sensor_monitor_alarm_failed (sm, on, qualities[0]);
  }
}

/* Called with the result of the alarm on command. It runs on the thread
 * delivering the application's Sparkplug messages, so it must not block. */
static void sensor_monitor_alarm_on_result (size_t cmds_size, const devsdk_quality_t *qualities, void *ctx)
{
  (void) cmds_size;
  sensor_monitor_alarm_result (ctx, true, qualities);
}

/* Called with the result of the alarm off command, as above. */
static void sensor_monitor_alarm_off_result (size_t cmds_size, const devsdk_quality_t *qualities, void *ctx)
{
  (void) cmds_size;
  sensor_monitor_alarm_result (ctx, false, qualities);
}

/* A job setting the alarm output: the sensor monitor, the state to set and a
 * reference to the sensor's device, which the job releases. */
typedef struct sensor_monitor_alarm_job_t
{
  sensor_monitor_t *sm;
  xrt_spg_app_device_t *device;
  bool on;
} sensor_monitor_alarm_job_t;

/* Sends a DCMD to switch the alarm on or off. Runs as a thread pool job, so
 * that the Sparkplug application's callbacks return quickly and don't wait for
 * the command to be sent. */
static void *sensor_monitor_set_alarm (void *arg)
{
  sensor_monitor_alarm_job_t *job = arg;
  sensor_monitor_t *sm = job->sm;
  xrt_spg_app_device_t *device = job->device;
  bool on = job->on;
  xrt_spg_app_metric_t *metric = xrt_spg_app_device_get_metric (device, ALARM_METRIC);
  devsdk_quality_t quality = DEVSDK_QUALITY_BAD;
  if (metric)
  {
    /* The command would be sent even if the alarm's value is stale (the device
     * is offline), so don't send it then */
    xrt_spg_app_metric_lock (metric);
    bool stale = xrt_spg_app_metric_is_stale (metric);
    xrt_spg_app_metric_unlock (metric);
    if (stale)
    {
      quality = DEVSDK_QUALITY_UNCERTAIN_LAST_VALUE;
    }
    else
    {
      xrt_spg_metric_cmd_t cmd;
      xrt_spg_app_metric_cmd_init (&cmd, metric, iot_data_alloc_ui32 (on ? 1u : 0u));
      iot_log_info (sm->logger, "switching alarm %s", on ? "on" : "off");
      /* The result function is called exactly once if the command is sent */
      if (xrt_spg_app_device_send_cmd_with_ack (device, 1, &cmd, XRT_SPG_APP_ACK_DEFAULT_TIMEOUT, on ? sensor_monitor_alarm_on_result : sensor_monitor_alarm_off_result, sm))
      {
        quality = DEVSDK_QUALITY_GOOD;
      }
    }
  }
  if (quality != DEVSDK_QUALITY_GOOD)
  {
    sensor_monitor_alarm_failed (sm, on, quality);
  }
  xrt_spg_app_metric_free (metric);
  xrt_spg_app_device_free (device);
  free (job);
  return NULL;
}

/* Adds a job to switch the alarm on or off. The device is the one passed to
 * the callback: a reference is added so that the job can use it after the
 * callback returns. */
static void sensor_monitor_add_alarm_job (sensor_monitor_t *sm, xrt_spg_app_device_t *device, bool on)
{
  sensor_monitor_alarm_job_t *job = malloc (sizeof (*job));
  job->sm = sm;
  job->device = xrt_spg_app_device_add_ref (device);
  job->on = on;
  iot_threadpool_add_work (sm->pool, sensor_monitor_set_alarm, job, -1);
}

/* Records a new value of one of the sensor's metrics. Returns what needs doing
 * with the alarm output: switching it on when the temperature is above the high
 * limit, and off again once it has fallen to the high limit minus the
 * hysteresis or lower. */
static sensor_monitor_action_t sensor_monitor_update (sensor_monitor_t *sm, const char *name, const iot_data_t *value)
{
  double val;
  sensor_monitor_action_t action = SENSOR_MONITOR_NO_ACTION;

  if (value == NULL || !iot_data_cast (value, IOT_DATA_FLOAT64, &val)) return action;

  pthread_mutex_lock (&sm->lock);
  if (strcmp (name, TEMPERATURE_METRIC) == 0)
  {
    sm->temperature = val;
    sm->have_temperature = true;
    iot_log_info (sm->logger, "temperature %.2f C", val);
  }
  else if (strcmp (name, HIGH_LIMIT_METRIC) == 0)
  {
    sm->high_limit = val;
    sm->have_high_limit = true;
    iot_log_info (sm->logger, "high limit %.2f C", val);
  }
  else if (strcmp (name, ALARM_METRIC) == 0)
  {
    sm->alarm_on = (val != 0.0);
    sm->have_alarm = true;
    iot_log_info (sm->logger, "alarm %s", sm->alarm_on ? "on" : "off");
  }
  if (sm->have_temperature && sm->have_high_limit && sm->have_alarm)
  {
    if (!sm->alarm_on && sm->temperature > sm->high_limit)
    {
      iot_log_info (sm->logger, "temperature is %.2f C above the high limit with the alarm off", sm->temperature - sm->high_limit);
      sm->alarm_on = true; /* Don't send the command again before the new value is published */
      action = SENSOR_MONITOR_ALARM_ON;
    }
    else if (sm->alarm_on && sm->temperature <= sm->high_limit - sm->hysteresis)
    {
      iot_log_info (sm->logger, "temperature is %.2f C below the high limit with the alarm on", sm->high_limit - sm->temperature);
      sm->alarm_on = false; /* Don't send the command again before the new value is published */
      action = SENSOR_MONITOR_ALARM_OFF;
    }
  }
  pthread_mutex_unlock (&sm->lock);
  return action;
}

/* Fired for every device metric value change in a DDATA message, and for every
 * metric of a DBIRTH unchanged from the cached one. It is not fired when a
 * metric goes stale. The metric is not locked, but its own value can be read
 * without locking inside the callback. */
static void on_device_metric_value_updated (xrt_spg_app_device_t *device, xrt_spg_app_metric_t *metric, void *app_ctx)
{
  sensor_monitor_t *sm = app_ctx;
  if (strcmp (xrt_spg_app_device_get_node_id (device), sm->node) != 0 || strcmp (xrt_spg_app_device_name (device), sm->device) != 0) return;
  sensor_monitor_action_t action = sensor_monitor_update (sm, xrt_spg_app_metric_name (metric), xrt_spg_app_metric_get_value (metric));
  if (action != SENSOR_MONITOR_NO_ACTION)
  {
    sensor_monitor_add_alarm_job (sm, device, action == SENSOR_MONITOR_ALARM_ON);
  }
}

/* Fired once a device's metrics have been set from its BIRTH, whether the BIRTH
 * came from a DBIRTH message, the BIRTH cache or a preloaded BIRTH record.
 * Takes the sensor's current values from it. */
static void on_device_metrics_update_finish (xrt_spg_app_node_t *node, void *app_ctx, xrt_spg_app_device_t *device)
{
  sensor_monitor_t *sm = app_ctx;
  static const char *metrics[] = { HIGH_LIMIT_METRIC, ALARM_METRIC, TEMPERATURE_METRIC };
  sensor_monitor_action_t action = SENSOR_MONITOR_NO_ACTION;

  if (strcmp (xrt_spg_app_node_get_id (node), sm->node) != 0 || strcmp (xrt_spg_app_device_name (device), sm->device) != 0) return;

  for (size_t i = 0; i < sizeof (metrics) / sizeof (metrics[0]); i++)
  {
    xrt_spg_app_metric_t *metric = xrt_spg_app_device_get_metric (device, metrics[i]);
    if (metric == NULL)
    {
      /* Not in the BIRTH, or the device is being removed */
      iot_log_debug (sm->logger, "device '%s' has no metric '%s'", sm->device, metrics[i]);
      continue;
    }
    /* Values from a BIRTH cache or a preloaded BIRTH record are stale until
     * the device publishes them again */
    xrt_spg_app_metric_lock (metric);
    if (xrt_spg_app_metric_is_stale (metric))
    {
      iot_log_info (sm->logger, "waiting for a current value of '%s'", metrics[i]);
    }
    else
    {
      sensor_monitor_action_t metric_action = sensor_monitor_update (sm, metrics[i], xrt_spg_app_metric_get_value (metric));
      if (metric_action != SENSOR_MONITOR_NO_ACTION) action = metric_action;
    }
    xrt_spg_app_metric_unlock (metric);
    xrt_spg_app_metric_free (metric);
  }
  if (action != SENSOR_MONITOR_NO_ACTION) sensor_monitor_add_alarm_job (sm, device, action == SENSOR_MONITOR_ALARM_ON);
}

static void on_node_added (xrt_spg_app_t *app, void *app_ctx, xrt_spg_app_node_t *node)
{
  (void) app;
  sensor_monitor_t *sm = app_ctx;
  iot_log_info (sm->logger, "node '%s' added", xrt_spg_app_node_get_id (node));
}

static void on_device_added (xrt_spg_app_node_t *node, void *app_ctx, xrt_spg_app_device_t *device)
{
  sensor_monitor_t *sm = app_ctx;
  iot_log_info (sm->logger, "device '%s' added on node '%s'", xrt_spg_app_device_name (device), xrt_spg_app_node_get_id (node));
}

static void on_device_removed (xrt_spg_app_node_t *node, void *app_ctx, xrt_spg_app_device_t *device)
{
  sensor_monitor_t *sm = app_ctx;
  iot_log_info (sm->logger, "device '%s' removed from node '%s'", xrt_spg_app_device_name (device), xrt_spg_app_node_get_id (node));
}

static void sensor_monitor_start (sensor_monitor_t *sm)
{
  if (!iot_component_set_running (&sm->component)) return;
  if (!xrt_spg_app_start (sm->spg_app))
  {
    iot_log_error (sm->logger, "%s: failed to start sparkplug application", SENSOR_MONITOR_TYPE);
  }
}

static void sensor_monitor_stop (sensor_monitor_t *sm)
{
  if (!iot_component_set_stopped (&sm->component)) return;
  xrt_spg_app_stop (sm->spg_app);
}

static void sensor_monitor_free (sensor_monitor_t *sm)
{
  xrt_spg_app_free (sm->spg_app);
  xrt_bus_free (sm->bus);
  iot_threadpool_free (sm->pool);
  iot_logger_free (sm->logger);
  free (sm->node);
  free (sm->device);
  pthread_mutex_destroy (&sm->lock);
  iot_component_fini (&sm->component);
  free (sm);
}

static iot_component_t *sensor_monitor_config (iot_container_t *container, const iot_data_t *config)
{
  iot_logger_t *logger = (iot_logger_t *) iot_config_component (config, "Logger", container, NULL);
  xrt_bus_t *bus = (xrt_bus_t *) iot_config_component (config, "Bus", container, logger);
  iot_threadpool_t *pool = (iot_threadpool_t *) iot_config_component (config, "ThreadPool", container, logger);
  const char *node = iot_data_string_map_get_string (config, "Node");
  const char *device = iot_data_string_map_get_string (config, "Device");
  if (bus == NULL || pool == NULL || node == NULL || device == NULL)
  {
    iot_log_error (logger, "%s: Bus, ThreadPool, Node and Device must be configured", SENSOR_MONITOR_TYPE);
    return NULL;
  }

  xrt_spg_app_config_t app_cfg;
  xrt_spg_app_config_init (&app_cfg);

  /* When the application runs in the same XRT instance as a Sparkplug node,
   * the XRT::Config NodeId is the node's id, so give the application its own */
  const char *app_id = iot_data_string_map_get_string (config, "AppId");
  if (app_id) app_cfg.app_id = app_id;

  /* The Sparkplug application settings: how the application learns about the
   * nodes and devices it is monitoring (BIRTH messages, BIRTH cache or
   * preloaded BIRTH records), and whether it asks them to rebirth. */
  const iot_data_t *spg_config = iot_data_string_map_get_map (config, "SparkplugConfig");
  if (spg_config)
  {
    if (!xrt_spg_app_config_settings_init_from_iot (&app_cfg.settings, spg_config, logger))
    {
      iot_log_error (logger, "%s: invalid SparkplugConfig", SENSOR_MONITOR_TYPE);
      return NULL;
    }
  }

  sensor_monitor_t *sm = calloc (1, sizeof (*sm));
  iot_component_init (&sm->component, sensor_monitor_factory (), (iot_component_start_fn_t) sensor_monitor_start, (iot_component_stop_fn_t) sensor_monitor_stop);
  pthread_mutex_init (&sm->lock, NULL);
  sm->logger = logger;
  iot_logger_add_ref (logger);
  sm->bus = bus;
  xrt_bus_add_ref (bus);
  sm->pool = pool;
  iot_threadpool_add_ref (pool);
  sm->node = strdup (node);
  sm->device = strdup (device);
  sm->hysteresis = iot_data_string_map_get_f64 (config, "Hysteresis", DEFAULT_HYSTERESIS);

  app_cfg.ctx = sm;
  app_cfg.callbacks.on_node_added = on_node_added;
  app_cfg.callbacks.on_device_added = on_device_added;
  app_cfg.callbacks.on_device_removed = on_device_removed;
  app_cfg.callbacks.on_device_metrics_update_finish = on_device_metrics_update_finish;
  app_cfg.callbacks.on_device_metric_value_updated = on_device_metric_value_updated;

  iot_log_info (logger, "%s: app '%s' monitoring '%s/%s'%s%s%s", SENSOR_MONITOR_TYPE, app_cfg.app_id, sm->node, sm->device,
    app_cfg.settings.birth_cache_dir ? ", BIRTH cache enabled" : "",
    app_cfg.settings.static_mode ? ", static mode" : "",
    app_cfg.settings.issue_node_rebirths || app_cfg.settings.issue_device_rebirths ? ", issues rebirths" : "");

  sm->spg_app = xrt_spg_app_new (bus, &app_cfg, NULL, pool, logger);
  if (sm->spg_app == NULL)
  {
    iot_log_error (logger, "%s: failed to create sparkplug application", SENSOR_MONITOR_TYPE);
    sensor_monitor_free (sm);
    return NULL;
  }
  return &sm->component;
}

const iot_component_factory_t *sensor_monitor_factory (void)
{
  static iot_component_factory_t factory =
  {
    SENSOR_MONITOR_TYPE,
    IOT_CATEGORY_USER,
    sensor_monitor_config,
    (iot_component_free_fn_t) sensor_monitor_free,
    NULL,
    NULL
  };
  return &factory;
}
