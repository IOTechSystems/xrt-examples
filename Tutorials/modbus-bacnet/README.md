# Deploying Edge Connect 4 with Modbus and BACnet

The completed project for the Edge Connect tutorial **Deploying Edge Connect 4 with Modbus and BACnet**. The
step-by-step guide is in the [Edge Connect documentation](https://docs.iotechsys.com/), under **Getting Started >
Tutorials > Deploying Edge Connect 4 with Modbus and BACnet**.

The project runs a small simulated plant room, all as Docker containers on one network: an energy meter read
over Modbus TCP and an air handling unit read over BACnet/IP, published by Edge Xrt on Sparkplug B and exposed
over OPC UA.

| Container | What it does |
|---|---|
| `modbus-sim` | Modbus simulator: the energy meter `energy-meter`, at 172.30.50.11 |
| `bacnet-sim` | BACnet simulator: the air handling unit `air-handler`, device instance 4201, at 172.30.50.12 |
| `xrt` | Edge Xrt: reads both devices on schedules and publishes them as Sparkplug node `xrt-node` in group `tutorial` |
| `mqtt-broker` | Mosquitto MQTT broker |
| `sparkplug-client` | Sparkplug Client web UI, on port 8090 |
| `opcua-server` | Edge Connect OPC UA Server, a Sparkplug primary application for group `tutorial`, on port 4840 |
| `opcua-browser` | OPC UA Browser web UI, on port 8080 |

| Path | What it is |
|---|---|
| `docker-compose.yml`, `xrt.env` | The containers, and Xrt's environment variables |
| `deployment.pkl`, `PklProject` | PKL description the Xrt configuration, devices and schedules are generated from |
| `deployment/modbus/profiles/`, `deployment/bacnet_ip/profiles/` | Device profiles. The Modbus simulator reads its profile too |
| `deployment/config/`, `deployment/*/state/` | Xrt configuration, devices and schedules, generated from `deployment.pkl` when you run it (not committed) |
| `simulators/modbus/energy-meter.py` | Script that makes the simulated energy meter's values change |
| `simulators/bacnet/air-handler.lua` | Script that creates and animates the simulated air handling unit's BACnet objects |
| `mosquitto/mosquitto.conf` | Broker configuration (anonymous access - tutorial only) |
| `opcua-server/opcua-server-config.json` | OPC UA Server configuration |

## Prerequisites

- Linux with Docker and the Docker Compose plugin
- An Edge Connect license file, copied to `license.json` in this directory
- The [PKL CLI](https://pkl-lang.org/main/current/pkl-cli/index.html), version 0.29 or later
- Free host ports 1883, 4840, 8080 and 8090

## Run it

Follow the [Edge Connect documentation](https://docs.iotechsys.com/), under **Getting Started > Tutorials >
Deploying Edge Connect 4 with Modbus and BACnet**. In short:

```console
pkl project resolve .
pkl eval -m deployment deployment.pkl
docker compose up -d
```

The Sparkplug Client is at <http://localhost:8090> and the OPC UA Browser at <http://localhost:8080>
(connect it to `opc.tcp://opcua-server:4840`).
