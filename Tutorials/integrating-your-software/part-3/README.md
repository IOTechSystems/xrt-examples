# Integrating Your Software with Edge Connect 4 - Part 3: Link Xrt as a Shared Library

The completed project for Part 3 of the Edge Connect tutorial "Integrating Your Software with Edge
Connect 4". The step-by-step guide is in the [Edge Connect documentation](https://docs.iotechsys.com/), under
**Tutorials > Integrating Your Software with Edge Connect 4**.

This folder contains the [Part 1](../part-1/README.md) project, plus the sensor monitor from
[Part 2](../part-2/README.md), built into an application that links Xrt as a shared library. The application runs
the Part 1 Xrt configuration (BACnet/IP Device Service, Sparkplug node and MQTT Bridge) and the sensor monitor in
the same process:

- the sensor monitor follows the temperature sensor and switches its alarm output on and off over the internal Xrt
  bus, without going through the MQTT broker
- the MQTT Bridge still publishes the temperature sensor's data on the broker, as in Part 1

| Path | What it is |
|---|---|
| `app/main.c`, `app/sensor_monitor.c`, `app/sensor_monitor.h` | The application. As in Part 2, plus an `AppId` option for the sensor monitor |
| `app/Dockerfile` | Builds the application on the Xrt image |
| `app/sensor_monitor.pkl` | PKL class for the sensor monitor component |
| `deployment.pkl` | The Part 1 application description, plus the sensor monitor |
| `app.env` | Environment variables for the application container |
| `deployment/bacnet_ip/` | The temperature sensor device profile |
| `deployment/config/`, `deployment/state/bacnet_ip/` | The configuration, generated from `deployment.pkl` when you run it (not committed) |

## Prerequisites

As for Part 1, and copy your Edge Connect license file to `license.json` in this directory.

Building the application also needs the XRT `-dev` package for the same release as the Xrt image, `iotech-xrt-4.0-dev`,
which contains the XRT C headers. The Dockerfile installs the version that matches the image from the IOTech package
repository.

## Run it

Follow the [Edge Connect documentation](https://docs.iotechsys.com/), under **Tutorials > Integrating Your Software
with Edge Connect 4 > Part 3**: build the application in **Build the Application**, then run it in **Run the Application**.
