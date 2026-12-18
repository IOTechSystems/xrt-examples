/*
 * Copyright (c) 2026
 * IOTech Ltd
 *
 * Sensor monitor: a Sparkplug application, packaged as an XRT component, that
 * watches the temperature sensor published by the Xrt node from Part 1. It
 * switches the sensor's alarm output on when the temperature rises above the
 * high limit, and off again once it has fallen to the high limit minus the
 * hysteresis or lower.
 */

#ifndef _SENSOR_MONITOR_H_
#define _SENSOR_MONITOR_H_

#include "iot/component.h"

#define SENSOR_MONITOR_TYPE "App::SensorMonitor"

extern const iot_component_factory_t *sensor_monitor_factory (void);

#endif
