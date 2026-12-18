# Builds the sensor monitor application against XRT linked as a library. The
# image is the Xrt Debian image plus the application, compiled against the
# headers from the matching XRT and IOT -dev packages.
ARG XRT_IMAGE=iotechsys/xrt:4.0

FROM ${XRT_IMAGE} AS builder

# The package of the Xrt release in the image: pass --build-arg XRT_PACKAGE=... if it is not iotech-xrt-4.0
ARG XRT_PACKAGE=iotech-xrt-4.0
ARG IOTECH_APT_REPO=https://iotech.jfrog.io/iotech/debian-release
ARG IOTECH_APT_KEY=https://iotech.jfrog.io/artifactory/api/gpg/key/public

# Compiler, and the XRT and IOT headers. The -dev packages must match the
# XRT and IOT versions already installed in the image.
RUN apt-get update \
  && apt-get install -y --no-install-recommends gcc libc6-dev curl gnupg lsb-release ca-certificates \
  && curl -fsSL "${IOTECH_APT_KEY}" | gpg --dearmor -o /usr/share/keyrings/iotech.gpg \
  && echo "deb [signed-by=/usr/share/keyrings/iotech.gpg] ${IOTECH_APT_REPO} $(lsb_release -cs) main" > /etc/apt/sources.list.d/iotech.list \
  && apt-get update \
  && apt-get install -y --no-install-recommends \
       "${XRT_PACKAGE}-dev=$(dpkg-query -W -f '${Version}' ${XRT_PACKAGE})" \
       "iotech-iot-1.7-dev=$(dpkg-query -W -f '${Version}' iotech-iot-1.7)"

WORKDIR /build
COPY main.c sensor_monitor.c sensor_monitor.h ./
RUN gcc main.c sensor_monitor.c \
      -I${XRT}/include -L${XRT}/lib \
      -I${IOT}/include -L${IOT}/lib \
      -Wl,-rpath-link,${XRT}/lib:${IOT}/lib \
      -lxrt-sparkplug-app -lxrt -liot \
      -o sensor_monitor

FROM ${XRT_IMAGE}

WORKDIR /app
COPY --from=builder /build/sensor_monitor .
# Default location of the BIRTH cache
RUN mkdir -p /app/state

ENTRYPOINT ["./sensor_monitor"]
CMD ["/app/deployment/config"]
