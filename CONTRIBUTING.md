# Contributing

Start with the [installation instructions](README.md) to create the Python 3.12 environment. You also need Git, Bash and a C++20 compiler such as GCC 13. Development checks require no device credentials.

## Source layout

- `firmware/monitor.h` parses power and input replies for the read-only build.
- `firmware/expanded.h` schedules queries, preflight checks and action confirmation.
- `firmware/benq_features.h` handles feature replies and service reports.
- `tools/controller.yaml.in` and `tools/generate.py` define the controller bindings and allowed commands. Edit these sources and run `python tools/generate.py`. Include both generated files in the same commit when changed.
- `tests/` uses simulated UART traffic. Add examples of echo-only, fragmented and rejected replies alongside successful cases.

Run the following before submitting changes.

```bash
python tools/check_project.py
tools/test.sh
tools/build.sh
```

The test script regenerates the controller files in place and compares them with HEAD. Commit intended generated changes before the final check. The build script compiles both targets using disposable credentials. Never flash or distribute those test binaries.

## Reporting support for another model

Include the exact model and firmware version, input and picture mode, converter type, baud rate and a redacted example reply. Mark each operation as read, write with independent readback, or simulated. A command echo does not confirm a change. Avoid changing power, calibration or service settings just to collect evidence.

Keep Wi-Fi credentials, API keys, firmware binaries, raw device identifiers and private Home Assistant configuration out of commits, screenshots and issues. Check the staged diff before committing. Contributions are licensed under the [MIT license](LICENSE).
