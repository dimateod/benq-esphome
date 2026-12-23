#!/usr/bin/env bash
# Compile in a disposable tree, with no access to the user's ESPHome secrets.
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cp firmware/*.h firmware/benq-w1800.yaml firmware/{monitor,expanded}.yaml "$tmp/"
python3 - "$tmp/secrets.yaml" <<'PY'
import base64, secrets, sys
from pathlib import Path
key = base64.b64encode(secrets.token_bytes(32)).decode()
Path(sys.argv[1]).write_text(f'wifi_ssid: test-network\nwifi_password: test-password\napi_key: "{key}"\n')
PY
for target in monitor expanded; do
  esphome compile "$tmp/$target.yaml"
done
