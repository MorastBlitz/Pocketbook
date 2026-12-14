# Build image for PocketBook (B288, FW 6.x) apps.
# The SDK itself lives in the docker volume "pbsdk" mounted at /opt (see build.sh).
FROM --platform=linux/amd64 ubuntu:22.04
RUN apt-get update && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
      7zip make cmake file python3 perl ca-certificates git && rm -rf /var/lib/apt/lists/*
ENV PATH=/opt/SDK-B288/usr/bin:$PATH
ENV LD_LIBRARY_PATH=/opt/SDK-B288/usr/lib
WORKDIR /src
