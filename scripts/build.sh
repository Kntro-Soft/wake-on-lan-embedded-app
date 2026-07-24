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

# Export the .env variables into the environment.
set -a
# shellcheck disable=SC1090
source "$ENV_FILE"
set +a

cd "$ROOT"
case "${1:-}" in
  upload)  pio run --target upload ;;
  monitor) pio run --target upload --target monitor ;;
  *)       pio run ;;
esac
