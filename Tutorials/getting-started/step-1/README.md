# Running Edge Connect 4 for the First Time - Step 1: Your First Xrt Node

The completed project for Step 1 of the Edge Connect "Running Edge Connect 4 for the First Time" tutorial. The
step-by-step guide is in the [Edge Connect documentation](https://docs.iotechsys.com/), under **Getting Started >
Tutorials > Running Edge Connect 4 for the First Time**.

An application with only Xrt's core components: a logger, the bus, two thread pools and a scheduler.

| Path | What it is |
|---|---|
| `deployment.pkl`, `PklProject` | PKL description the Xrt configuration is generated from |
| `deployment/config/` | Xrt configuration, generated from `deployment.pkl` when you run it (not committed) |
| `docker-compose.yml`, `xrt.env` | The Xrt container and its environment variables |

## Prerequisites

- Linux with Docker and the Docker Compose plugin
- An Edge Connect license file, copied to `license.json` in this directory
- The [PKL CLI](https://pkl-lang.org/main/current/pkl-cli/index.html), version 0.29 or later

## Run it

Follow the [Edge Connect documentation](https://docs.iotechsys.com/), under **Getting Started >
Tutorials > Running Edge Connect 4 for the First Time > Your First Xrt Node**.
