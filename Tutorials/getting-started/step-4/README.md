# Running Edge Connect 4 for the First Time - Step 4: Read and Write

The completed project for Step 4 of the Edge Connect "Running Edge Connect 4 for the First Time" tutorial. The
step-by-step guide is in the [Edge Connect documentation](https://docs.iotechsys.com/), under **Getting Started >
Tutorials > Running Edge Connect 4 for the First Time**.

Adds a writable `high-limit` to the temperature sensor's device profile, to read and write from the Sparkplug
Client web UI.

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
Tutorials > Running Edge Connect 4 for the First Time > Read and Write**.
