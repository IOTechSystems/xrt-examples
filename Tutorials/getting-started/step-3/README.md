# Running Edge Connect 4 for the First Time - Step 3: See the Data

The completed project for Step 3 of the Edge Connect "Running Edge Connect 4 for the First Time" tutorial. The
step-by-step guide is in the [Edge Connect documentation](https://docs.iotechsys.com/), under **Getting Started >
Tutorials > Running Edge Connect 4 for the First Time**.

Adds a schedule, an MQTT broker, the MQTT Bridge and Sparkplug node, and the Sparkplug Client web UI to see
the temperature sensor's data.

| Path | What it is |
|---|---|
| `deployment.pkl`, `PklProject` | PKL description the Xrt configuration is generated from |
| `deployment/virtual/profiles/` | Device profile for the temperature sensor |
| `deployment/config/`, `deployment/virtual/state/` | Xrt configuration, devices and schedules, generated from `deployment.pkl` when you run it (not committed) |
| `docker-compose.yml`, `xrt.env` | Xrt, the MQTT broker and the Sparkplug Client web UI, and Xrt's environment variables |
| `mosquitto/mosquitto.conf` | Broker configuration (anonymous access - tutorial only) |

## Prerequisites

- Linux with Docker and the Docker Compose plugin
- An Edge Connect license file, copied to `license.json` in this directory
- The [PKL CLI](https://pkl-lang.org/main/current/pkl-cli/index.html), version 0.29 or later

## Run it

Follow the [Edge Connect documentation](https://docs.iotechsys.com/), under **Getting Started >
Tutorials > Running Edge Connect 4 for the First Time > See the Data**.
