# benq-esphome

![Home Assistant exchanges commands and status over Wi-Fi with an ESP32-C3 running ESPHome, connected by UART to a MAX3232 and by RS-232 to the BenQ W1800i.](docs/overview.svg)

Control a BenQ projector from Home Assistant over local Wi-Fi. An ESP32-C3 talks to the projector through an RS-232 converter and reports what the projector actually says, including changes made with the physical remote.

**Tested on a W1800i running system firmware 1.02.** The project targets the W1800 family. Other models may use different serial commands, connector assignments or ranges. This is an independent project with no BenQ affiliation.

[Wiring guide](docs/hardware.md) · [Compatibility and troubleshooting](docs/compatibility.md) · [Optional Home Assistant reminder](home-assistant/README.md) · [Contributing](CONTRIBUTING.md)

## Choose a firmware

| Build | What it does |
|---|---|
| [Monitor](firmware/monitor.yaml) | Queries power and input automatically. Exposes serial link, uptime and Wi-Fi strength. Sends no setting changes. Start here. |
| [Controller](firmware/expanded.yaml) | Adds power buttons, HDMI selection, audio, image controls, a virtual remote and diagnostics. Includes the monitor functions. |

Both builds use the same device name and encrypted ESPHome API. Install one at a time. Home Assistant is optional for checking the serial connection.

## Assemble the bridge

Use a 4 MB ESP32-C3 Super Mini, a 3.3 V-compatible HW-044 MAX3232 converter with a female DB9, four jumpers and an always-on USB supply. A USB data cable is required for the first flash.

**Disconnect power before wiring. Never connect RS-232 signals directly to GPIO.** This diagram shows the tested board's signal names. Verify power polarity and actual header order in the [illustrated assembly guide](docs/hardware.md) before applying power.

![ESP32 to HW-044 jumper map](docs/jumpers.svg)

## First installation

1. Download or clone the repository. In its root directory, create a Python 3.12 environment. The commands below use Bash. Allow time for ESPHome to download its compiler on the first run.

   ```bash
   python3.12 -m venv .venv
   source .venv/bin/activate
   python -m pip install -r requirements.txt
   cp -n firmware/secrets.example.yaml firmware/secrets.yaml
   python -c 'import base64,secrets; print(base64.b64encode(secrets.token_bytes(32)).decode())'
   ```

2. Enter your Wi-Fi credentials and the printed API key in `firmware/secrets.yaml`. Keep it private. When updating an existing bridge, retain its key. To change the hostname or friendly name, edit [the common configuration](firmware/benq-w1800.yaml) before installing.
3. Leave DB9 disconnected. Plug the ESP32 into your computer. List serial ports and supply the board's port at the prompt.

   ```bash
   python -m serial.tools.list_ports
   read -r -p "USB serial port: " SERIAL
   esphome run firmware/monitor.yaml --device "$SERIAL"
   ```

4. Once the device joins Wi-Fi, stop log streaming with Ctrl+C. Set the projector to **9600 baud, 8N1**. Shut down normally and let cooling finish. Unplug the bridge before mating the DB9. Restore USB power and watch the logs.

   ```bash
   esphome logs firmware/monitor.yaml --device benq-w1800.local
   ```

5. Check that **Serial link** is on and **Power** agrees with the projector. While on, change input with the physical remote and wait for **Source** to follow. If discovery fails, substitute the bridge's IP address. Stay on the monitor build until readback works.
6. For control, stop streaming logs and install the full build over Wi-Fi.

   ```bash
   esphome run firmware/expanded.yaml --device benq-w1800.local
   ```

7. In Home Assistant, add the ESPHome integration using the bridge address and the same API key. Check **Command status** after each press. To return to monitoring only, repeat the wireless install with `firmware/monitor.yaml`.

## Development

The controller YAML and command table are checked in. No generator step is required to install. Run `tools/test.sh` for host checks and `tools/build.sh` for disposable builds of both configurations. See [Contributing](CONTRIBUTING.md) for prerequisites.

[MIT license](LICENSE) · [Release notes](CHANGELOG.md)
