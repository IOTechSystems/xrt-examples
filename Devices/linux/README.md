# Linux Device Example

## Example

This example uses the Linux Device component to collect metrics from the Linux host that XRT runs on, such as CPU and memory utilisation, disk and network activity, system load, swap, process counts and paging.

The Linux Device collects its metrics on schedules. Each schedule has its own interval and publishes to its own bus topic. The example also loads two components that subscribe to `device/#`:

- a log exporter, which logs every message, so the metrics can be seen on the console
- an MQTT bridge, which publishes every message to an MQTT broker on the same topic, so the metrics can be read by any MQTT client

The schedules in [`deployment/config/07-linux_device.json`](deployment/config/07-linux_device.json) are:

| Topic | Interval (ms) | Metrics | Separate events |
|-------|---------------|---------|-----------------|
| `device/metrics1` | 250 | `CPU`, `Memory` | false |
| `device/metrics2` | 500 | `NetworkIO`, `CPU` | true |
| `device/metrics3` | 1000 | `DiskIO` | false |
| `device/metrics4` | 5000 | `NetworkInterface` | false |
| `device/metrics5` | 10000 | `Memory`, `CPU`, `DiskIO` | true |
| `device/metrics6` | 5000 | `Load`, `Swap`, `ProcessCount`, `Paging` | true |

`SeparateEvents` sets how a schedule publishes. When it is false, one message holds all the metrics of the schedule. When it is true, each metric is published in its own message. The first collection of each schedule runs as soon as the component starts.

**Run XRT with the config folder:**

This is assuming that the following pre-requisites are satisfied:

- XRT is installed
- LD_LIBRARY_PATH has been correctly set
- XRT_LICENSE_FILE has been set to the location of the xrt license
- An MQTT broker is running. [`deployment/config/06-mqtt_bridge.json`](deployment/config/06-mqtt_bridge.json) reads its address and credentials from `XRT_MQTT_BROKER`, `XRT_MQTT_USERNAME` and `XRT_MQTT_PASSWORD`. `set_env_vars.sh` (sourced below) sets them to `tcp://localhost:1883` with no authentication; export other values after sourcing it to use another broker. The broker is only needed for the MQTT bridge: without it the metrics are still logged on the console, and the bridge logs a `Connect failed` warning each time it retries.

```bash
cd Devices/linux
. ../../set_env_vars.sh
xrt deployment/config
```

> **Note** Xrt must be run from this context as the configuration files use relative pathnames

Every schedule then logs its messages on its topic, one line per message, as shown below. Stop XRT with `Ctrl+C`.

**Read the metrics from the MQTT broker:**

In another terminal, subscribe to the topics of the example, for example with the Mosquitto client:

```bash
mosquitto_sub -h localhost -p 1883 -t 'device/#' -v
```

Each message arrives on the topic of its schedule, as the same JSON text that is logged on the console:

```
device/metrics6 {"Swap":{"Free":8551890944,"Systime":1797246407,"Total":8589930496,"Used":38039552}}
```

The Linux Device is a device component, not a device service: it publishes plain maps on the topic of each schedule, and the bridge forwards them as they are. They are not Sparkplug topics (`spBv1.0/...`), so a Sparkplug client does not show them. Read them with any MQTT client.

## Example output

Each log line starts with the logger prefix and the topic. The samples below show the message after the topic. `Systime` is the time of the collection in seconds since the epoch. The numbers, and the names of the network interfaces and disks, are those of the machine the example ran on, and are different on yours. The messages of the per-interface and per-disk metrics are shortened to one entry in these samples, and the console log may cut a long message.

### CPU

```json
{"CPU":{"ContextSwitches":722481563,"IOWaitP":0.0000000000000000e+00,"IdleP":9.1075050709939148e+01,"Interrupts":321765316,"InvoluntaryContextSwitches":0,"KernelP":1.8255578093306288e+00,"NiceP":0.0000000000000000e+00,"SoftInterrupts":105878693,"SwapP":0.0000000000000000e+00,"Syscalls":0,"Systime":1797245391,"UserP":7.0993914807302234e+00,"VoluntaryContextSwitches":0}}
```

### Memory

Sizes are in bytes.

```json
{"Memory":{"Cache":14224310272,"Free":15933943808,"Systime":1797245409,"Total":33070526464,"Used":17136582656}}
```

### NetworkIO

```json
{"NetworkIO":{"br-0e053418c191":{"BytesReceived":0,"BytesTransmitted":0,"Collisions":0,"PacketsReceived":0,"PacketsTransmitted":0,"ReceiveErrors":0,"Systime":1797245390,"TransmitErrors":0}}}
```

### DiskIO

```json
{"DiskIO":{"dm-0":{"Read":186054734848,"Systime":1797245391,"Write":25927086080}}}
```

### NetworkInterface

```json
{"NetworkInterface":{"docker0":{"Duplex":"Unknown","Speed":10000,"Systime":1797245399}}}
```

### Load

The load averages over the last 1, 5 and 15 minutes.

```json
{"Load":{"Min1":2.4414062500000000e+00,"Min15":1.5122070312500000e+00,"Min5":1.9375000000000000e+00,"Systime":1797245394}}
```

### Swap

Sizes are in bytes.

```json
{"Swap":{"Free":8589131776,"Systime":1797245394,"Total":8589930496,"Used":798720}}
```

### ProcessCount

The number of processes in each state. Only counts are published, nothing about any single process. `Unknown` includes idle kernel threads, so the states add up to `Total`.

```json
{"ProcessCount":{"Running":1,"Sleeping":420,"Stopped":0,"Systime":1797245394,"Total":574,"Unknown":153,"Zombie":0}}
```

### Paging

The kernel's `pgpgin` and `pgpgout` counters: the kibibytes read from and written to disk since boot. They are not memory pages and not swap activity.

```json
{"Paging":{"PagedInKiB":182878857,"PagedOutKiB":25322825,"Systime":1797245399}}
```
