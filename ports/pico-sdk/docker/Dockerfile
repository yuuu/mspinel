# The Pico SDK with FreeRTOS and picolibc for the RP2350, a host build of
# the Spinel compiler, and rp2350sim, the emulator the tests run on.
# The Spinel tree comes in as the `spinel` build context (rake image
# exports the commit .spinel-version names):
#   docker build --build-context spinel=<tree> -f ports/pico-sdk/docker/Dockerfile .
ARG UBUNTU=ubuntu:24.04

# rp2350sim runs the unmodified firmware: both Cortex-M33 cores, the
# peripherals and the Pico 2 W's radio. Pinned, as it has no stable release
# line yet.
FROM golang:1.27 AS sim
ARG RP2350SIM_COMMIT=1587281e62e7fea244b7b2e253374d15c1f619c4
RUN git clone -q https://github.com/akhenakh/rp2350sim /src \
 && git -C /src checkout -q $RP2350SIM_COMMIT \
 && cd /src && CGO_ENABLED=0 GOWORK=off go build -trimpath -o /rp2350sim ./cmd/rp2350sim

FROM $UBUNTU AS base
RUN apt-get update \
 && apt-get install -y --no-install-recommends \
      ca-certificates curl git make cmake ninja-build ccache python3 pkg-config \
      gcc g++ libc6-dev libusb-1.0-0-dev \
      gcc-arm-none-eabi libnewlib-arm-none-eabi libstdc++-arm-none-eabi-newlib picolibc-arm-none-eabi \
      ruby ruby-dev clang-format-20 \
 && rm -rf /var/lib/apt/lists/* && gem install --no-document prism -v 1.9.0

FROM base AS sdk
ARG PICO_SDK_VERSION=2.3.1
ARG FREERTOS_COMMIT=c47de1b5fa835d94dca33d393ff0cd9a24fa4945
RUN git clone -q --depth 1 -b $PICO_SDK_VERSION https://github.com/raspberrypi/pico-sdk /opt/pico-sdk \
 && git -C /opt/pico-sdk submodule update -q --init --depth 1 lib/cyw43-driver lib/lwip lib/mbedtls lib/tinyusb \
 && git init -q /opt/FreeRTOS-Kernel && cd /opt/FreeRTOS-Kernel \
 && git fetch -q --depth 1 https://github.com/FreeRTOS/FreeRTOS-Kernel $FREERTOS_COMMIT && git checkout -q FETCH_HEAD \
 && git submodule update -q --init --depth 1 portable/ThirdParty/Community-Supported-Ports \
 && git clone -q --depth 1 -b $PICO_SDK_VERSION https://github.com/raspberrypi/picotool /tmp/picotool \
 && cmake -S /tmp/picotool -B /tmp/picotool/build -G Ninja -DCMAKE_BUILD_TYPE=Release \
      -DPICO_SDK_PATH=/opt/pico-sdk -DCMAKE_INSTALL_PREFIX=/opt/picotool \
 && cmake --build /tmp/picotool/build && cmake --install /tmp/picotool/build

# The checkout's build outputs, if any, are left out and rebuilt here;
# `make deps` fetches the vendored parsers. The firmware compiles Spinel's
# runtime with the Arm toolchain itself; lib/libspinel_rt.a is the host
# build of it, which `rake test:host` links its test programs with.
FROM base AS spinel-build
COPY --from=spinel . /opt/spinel
RUN cd /opt/spinel && rm -rf build bin spinel lib/*.a packages/*/build \
 && make deps \
 && make -j"$(nproc)" bin/spinel lib/spinel_rt_responds_generated.h lib/libspinel_rt.a \
 && bin/spinel --version

FROM base
COPY --from=sdk /opt/pico-sdk /opt/pico-sdk
COPY --from=sdk /opt/FreeRTOS-Kernel /opt/FreeRTOS-Kernel
COPY --from=sdk /opt/picotool /opt/picotool
COPY --from=spinel-build /opt/spinel /opt/spinel
COPY --from=sim /rp2350sim /usr/local/bin/rp2350sim
# the user the container runs as does not own these checkouts
RUN git config --system --add safe.directory '*'
ENV PICO_SDK_PATH=/opt/pico-sdk \
    FREERTOS_KERNEL_PATH=/opt/FreeRTOS-Kernel \
    SPINEL_DIR=/opt/spinel \
    PATH=/opt/spinel/bin:/opt/picotool/bin:$PATH
WORKDIR /project
