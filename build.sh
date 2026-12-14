#!/bin/sh
# Run a command inside the PocketBook build container (SDK in docker volume "pbsdk").
# Usage: ./build.sh <command...>   (cwd inside container = project root at /src)
exec docker run --rm --platform linux/amd64 -v pbsdk:/opt \
  -v "$(cd "$(dirname "$0")" && pwd):/src" -w /src pbdev sh -c "$*"
