# BenQ W1800 bridge wiring

The ESP32-C3 receives commands over Wi-Fi. Its UART carries 3.3 V logic. The HW-044 converts that logic to the inverted, bipolar RS-232 signal the projector expects and converts replies back to logic levels. **Always keep the converter between the DB9 and the ESP32.** RS-232 can drive a pin below ground or above the GPIO supply.

## Parts

| Quantity | Component | Purpose |
|---|---|---|
| 1 | ESP32-C3 Super Mini, USB-C, 4 MB flash | Runs ESPHome. USB Serial/JTAG carries logs, leaving GPIO4 and GPIO3 for the projector. |
| 1 | HW-044, MAX3232-compatible, female DB9, 3.3 V capable | Provides the RS-232 driver, receiver and charge pump. The prototype chip marking was unreadable. Check replacement modules individually. |
| 1 | Four-position 2.54 mm male header | Solder into G, 3.3, 4 and 3 on the Super Mini. The HW-044 also needs male header pins. |
| 4 | Short female-to-female Dupont jumpers | Two supply connections and two data lines. Use the printed labels to identify each end. |
| 1 | USB-C data cable and always-on regulated 5 V USB supply | Use a computer for first flash. Keep the bridge powered while the projector sleeps so it can wake the projector. |
| 1 | W1800 family projector with male RS-232 port | The tested unit reports W1800i. A straight-through male-to-female DE-9 extension is optional for strain relief. |

Use an insulated support and provide strain relief. Keep the assembly clear of the projector exhaust. The DB9 supplies no power to this build. Standby power from the projector USB port has not been established.

## Wire the logic side

![Find the pins on each board](headers.svg)

Super Mini back and both sides of the HW-044. Orange marks the four Super Mini pads to use and the converter supply pin.

![Open the four-jumper wiring diagram](jumpers.svg)

Logical connections by signal.

Unplug USB and detach the DB9 before soldering, moving wires or measuring continuity. With the **back of the Super Mini facing you and USB-C up**, the left edge reads **5V, G, 3.3, 4, 3, 2, 1, 0** from top to bottom. Skip 5V. Fit the header straight, tack one end, check alignment, solder the other pins and inspect for bridges.

Hold the HW-044 with the DB9 at the top. On the tested board the **component side** reads **GND, TXD, RXD, VCC** from left to right. The **solder side** reads **VCC, RXD, TXD, GND**. A mirrored photograph can swap power and ground. Confirm GND against DB9 pin 5 before applying power.

| Super Mini | HW-044 | Function | U1 continuity point |
|---|---|---|---|
| G | GND | Common reference | 15 |
| 3.3 | VCC | Regulated supply to converter | 16 |
| GPIO4 (TX) | TXD | Command into converter | 11, T1IN |
| GPIO3 (RX) | RXD | Reply out of converter | 12, R1OUT |

On this HW-044 the labels describe the microcontroller's signals. **GPIO4 goes to TXD and GPIO3 goes to RXD.** Other boards may label pins from the converter's perspective. Use the signal direction and continuity checks to resolve differences. U1 numbering follows the 16-pin [MAX3232 reference pinout](https://www.ti.com/lit/ds/symlink/max3232.pdf), counted counterclockwise from the pin 1 mark when looking at the chip from above.

## Connect the RS-232 side

![Open the DB9 mating-face diagram](db9.svg)

Socket and pin numbering with the wide edge up.

Use the molded contact numbers. Front views of the mating connectors are mirror images. The converter and projector connect pin for pin, directly or through a straight-through extension. A null-modem cable would swap the two data lines.

| Female HW-044 contact | Male BenQ contact | Direction |
|---|---|---|
| 2, U1 leg 14 (T1OUT) | 2, RX | Converter to projector |
| 3, U1 leg 13 (R1IN) | 3, TX | Projector to converter |
| 5, U1 leg 15 | 5, GND | Shared signal reference |

Leave all other contacts unused. Set the BenQ serial menu to **9600 baud, 8 data bits, no parity, 1 stop bit, no flow control**. These match [expanded.yaml](../firmware/expanded.yaml).

## First power and acceptance checks

1. **Unpowered** — Check every jumper end to end. Check adjacent solder joints for shorts and verify there is no sustained continuity between VCC and GND. Disconnect the data jumpers for the initial supply test.
2. **USB power only** — Keep the projector disconnected. With the meter on DC volts, black probe on GND and red on VCC, expect about 3.3 V. Stop if polarity is reversed or voltage is near 5 V. The prototype measured 3.28 V with its red LED on. The LED alone cannot establish polarity or voltage.
3. **Data** — Unplug USB, fit both data wires and recheck continuity. In a separate bench test with the projector disconnected and a repeating 0x55 pattern, the prototype produced 3.36 V peak-to-peak on TXD and an inverted 12.40 V peak-to-peak on DB9 pin 2. Those are scope readings during transmission, not DC supply targets.
4. **Readback** — Install the [read-only firmware](../firmware/monitor.yaml) before connecting to the projector. Remove any loopback jumper. With equipment powered down, mate the connectors. Power up and wait for the monitor to poll automatically. Check Power and Serial link in ESPHome logs. A command echo alone proves nothing. Look for a separate `*POW=ON#` or `*POW=OFF#` response.
5. **Normal operation** — Install the expanded firmware after the read check. Confirm the source follows the physical remote. During cooling the serial link may temporarily disappear. Wait for a confirmed OFF response before requesting startup. The prototype spent about 88 seconds in the unknown state after manual shutdown.

If the board is online but serial replies are absent, check the baud menu, common ground, contact numbers and whether the extension crosses pins 2 and 3. If only remote wake fails, check whether ESP32 uptime resets at projector shutdown.
