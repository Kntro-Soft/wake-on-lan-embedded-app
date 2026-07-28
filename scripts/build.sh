#!/usr/bin/env bash
# Loads the .env and builds (optionally uploads) the firmware with PlatformIO.
#
#   ./scripts/build.sh            # build only
#   ./scripts/build.sh upload     # build and upload to the ESP32
#   ./scripts/build.sh monitor    # upload and open the serial monitor
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
ENV_FILE="$ROOT/.env"

if [[ ! -f "$ENV_FILE" ]]; then
  echo "Error: no .env found. Copy .env.example to .env and fill in your values." >&2
  exit 1
fi

# PlatformIO Core is not always on PATH: the VS Code extension installs it under
# ~/.platformio/penv without exporting it. Resolve the executable before building.
if command -v pio >/dev/null 2>&1; then
  PIO="pio"
elif [[ -x "$HOME/.platformio/penv/bin/platformio" ]]; then
  PIO="$HOME/.platformio/penv/bin/platformio"
else
  echo "Error: PlatformIO Core not found. Install it from" \
       "https://docs.platformio.org/en/latest/core/installation/" \
       "or add 'pio' to your PATH." >&2
  exit 1
fi

# Export the .env variables into the environment.
set -a
# shellcheck disable=SC1090
source "$ENV_FILE"
set +a

cd "$ROOT"
case "${1:-}" in
  upload)  "$PIO" run --target upload ;;
  monitor) "$PIO" run --target upload --target monitor ;;
  *)       "$PIO" run ;;
esac
