# The release images: a development image (an SDK plus Spinel, built from
# ports/<sdk>/docker/Dockerfile) with mspinel itself at /opt/mspinel. A
# project (a main.rb, and a spin.toml, tasks/ and other files beside it) is
# mounted at /project and built against it by the mspinel gem (cli/), as a
# user who cannot write to /opt/mspinel. One target for each SDK, as the
# two together would be 20 GB (rake release:image):
#   docker build --build-arg BASE=<development image> --target pico-sdk -f docker/release.Dockerfile .
# What is copied is listed in release.Dockerfile.dockerignore.
ARG BASE=mspinel-pico-sdk:2.3.1

FROM ${BASE} AS common
ARG VERSION=unreleased
LABEL org.opencontainers.image.title="mspinel" \
      org.opencontainers.image.description="Ruby on microcontrollers, compiled ahead of time by Spinel" \
      org.opencontainers.image.source="https://github.com/yuuu/mspinel" \
      org.opencontainers.image.licenses="MIT" \
      org.opencontainers.image.version="${VERSION}"
COPY LICENSE THIRD_PARTY.md /opt/mspinel/
COPY core /opt/mspinel/core
COPY boards /opt/mspinel/boards
COPY packages /opt/mspinel/packages
COPY examples /opt/mspinel/examples
RUN echo "${VERSION}" > /opt/mspinel/VERSION && chmod -R a+rX /opt/mspinel
WORKDIR /project

FROM common AS pico-sdk
COPY ports/pico-sdk /opt/mspinel/ports/pico-sdk

FROM common AS esp-idf
COPY ports/esp-idf /opt/mspinel/ports/esp-idf
# The component manager would write dependencies.lock beside
# CMakeLists.txt; nothing here comes from its registry.
ENV IDF_COMPONENT_MANAGER=0
# ESP-IDF reads this submodule's version with git on every configure, which
# git refuses ("dubious ownership") to the user running the build
RUN git config --system --add safe.directory /opt/esp/idf/components/openthread/openthread
# ESP-IDF's entrypoint, without the activation's report on every command
# (shown only when the activation fails)
RUN printf '%s\n' '#!/usr/bin/env bash' \
      '. "$IDF_PATH/export.sh" >/tmp/idf-export.log 2>&1 || { cat /tmp/idf-export.log >&2; exit 1; }' \
      'exec "$@"' \
      > /opt/mspinel/entrypoint.sh \
 && chmod 755 /opt/mspinel/entrypoint.sh
ENTRYPOINT ["/opt/mspinel/entrypoint.sh"]
