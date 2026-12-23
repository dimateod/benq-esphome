# Compatibility and troubleshooting

The prototype identified itself as W1800i, system 1.02, scaler 1.17. Tests used a 4 MB ESP32-C3 Super Mini and an HW-044 with the [measured pin map](hardware.md). A separate W1800 without the i suffix has not been tested.

| Function | Evidence and limits |
|---|---|
| Power and source polling | Verified on hardware, including source changes via remote and return to standby after manual shutdown. |
| Power on, HDMI 1 and HDMI 3 | Verified by independent serial readback. HDMI 1 uses the wire value `hdmi`. |
| Shutdown and HDMI 2 | Covered by simulated serial tests. Live operation remains unverified. |
| Lamp, firmware, installation and service readings | Read on hardware. Lamp hours are the projector's LTIM value. Temperature and fan values are raw. Error counters are historical. |
| Picture, audio and geometry | Read in Filmmaker mode on HDMI 3. Individual writes, other picture modes and ranges have not all been tested. |
| Menu and navigation | Menu Off was acknowledged by separate readback with the menu already closed. Navigation keys report transmission only. |
| Freeze, colour saturation and blanking | Freeze and saturation returned Unsupported item on the tested input. Blanking is intentionally omitted. |

## If something looks wrong

- **Wi-Fi works but Serial link is off.** Check common ground, TXD/RXD direction, straight-through contacts 2 and 3, and the projector baud setting. An echo such as `*pow=?#` is insufficient. A separate reply such as `*POW=ON#` establishes state.
- **Power is unknown after shutdown.** The projector can stop replying while cooling. The prototype spent about 88 seconds in the unknown state after manual shutdown. Leave mains power connected for cooling. Wait for confirmed OFF before restarting. The controller checks power transitions for up to 150 seconds.
- **Remote startup fails.** Verify the ESP32 stays powered in standby. Projector USB power may disappear when the lamp switches off.
- **Settings show unknown or Unconfirmed.** The projector blocked several picture and audio reads when the HDMI source went to sleep. Check Unavailable settings, restore a signal and press Read diagnostics. Allow about a minute. Switches can retain the previous value. The controller requires a valid setting read before writing it.
- **A press seems ignored.** Wait for the previous command to settle. The controller ignores overlapping actions and does not retry writes. Input confirmation has a 12-second deadline. Check the actual state before pressing again.

For another projector, confirm its serial pinout and protocol independently before connecting. Begin with the monitor and report the model, firmware, raw query and reply with private data removed.
