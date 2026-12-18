# Running Edge Connect 4 for the First Time - Step 2: Add a Virtual Device

The completed project for Step 2 of the Edge Connect "Running Edge Connect 4 for the First Time" tutorial. The
step-by-step guide is in the [Edge Connect documentation](https://docs.iotechsys.com/), under **Getting Started >
Tutorials > Running Edge Connect 4 for the First Time**.

Adds the Virtual device service, and a `temperature-sensor` device whose `temperature` follows a sine wave.

| Path | What it is |
|---|---|
| `deployment.pkl`, `PklProject` | PKL description the Xrt configuration is generated from |
| `deployment/virtual/profiles/` | Device profile for the temperature sensor |
| `deployment/config/`, `deployment/virtual/state/` | Xrt configuration and devices, generated from `deployment.pkl` when you run it (not committed) |
| `docker-compose.yml`, `xrt.env` | The Xrt container and its environment variables |

## Prerequisites

- Linux with Docker and the Docker Compose plugin
- An Edge Connect license file, copied to `license.json` in this directory
- The [PKL CLI](https://pkl-lang.org/main/current/pkl-cli/index.html), version 0.29 or later

## Run it

Follow the [Edge Connect documentation](https://docs.iotechsys.com/), under **Getting Started >
Tutorials > Running Edge Connect 4 for the First Time > Add a Virtual Device**.
