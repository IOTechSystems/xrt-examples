# Integrating Your Software with Edge Connect 4 - Part 1: Install, Configure and Run Xrt

The completed project for Part 1 of the Edge Connect tutorial "Integrating Your Software with Edge
Connect 4". The step-by-step guide is in the [Edge Connect documentation](https://docs.iotechsys.com/), under **Tutorials > Integrating Your Software with Edge Connect 4**.

Xrt reads a simulated BACnet temperature sensor through the BACnet/IP Device Service, and publishes its
data on an MQTT broker as Sparkplug B.

| Path | What it is |
|---|---|
| `docker-compose.yml` | MQTT broker, BACnet Simulator and Sparkplug Client web UI. The simulator has a fixed address, `172.16.238.10` |
| `xrt.env` | Environment variables for the Xrt container |
| `mosquitto/mosquitto.conf` | Broker configuration (anonymous access - tutorial only) |
| `simulator/temperature-sensor.lua` | Simulator script: a temperature that rises and falls, a high limit and an alarm output |
| `PklProject`, `deployment.pkl` | PKL application description the Xrt configuration is generated from |
| `deployment/config/`, `deployment/state/bacnet_ip/` | Xrt configuration, generated from `deployment.pkl` when you run it (not committed) |
| `deployment/bacnet_ip/profiles/` | Device profile for the temperature sensor |

## Prerequisites

- Linux with Docker and the Docker Compose plugin
- An Edge Connect license file, copied to `license.json` in this directory
- The [PKL CLI](https://pkl-lang.org/main/current/pkl-cli/index.html), version 0.29 or later

## Run it

Follow the [Edge Connect documentation](https://docs.iotechsys.com/), under **Tutorials > Integrating Your Software
with Edge Connect 4 > Part 1**: generate the configuration in **Generate the Configuration**, then start the containers and
Xrt in **Run Xrt**.
