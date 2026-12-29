# Press-On v2

The stress ball also reads heart rate and skin temperature, on an ESP32 and later without the cable.
It is an experiment, not a medical device. Skin temperature is not body temperature.

## Parts

- ESP32 with Bluetooth (original, S3 or C3; the S2 has none)
- MAX30102 or MAX30101 breakout (heart rate)
- TMP117 breakout (skin temperature)
- The flex sensor and resistor from v1, breadboard, jumper wires

## Wiring

Everything runs on **3V3**, not 5V.

| Part | Original ESP32 | S3 | C3 |
| --- | --- | --- | --- |
| SDA of both breakouts | 21 | 8 | 8 |
| SCL of both breakouts | 22 | 9 | 9 |
| Flex sensor and resistor midpoint | 34 | 4 | 3 |

Flex sensor: 3V3, sensor, midpoint, resistor, GND.
These are the usual defaults; check your board's pinout.

## Run

1. Arduino IDE, install "esp32 by Espressif" in the Boards Manager. No other libraries.
2. Open `press_on_v2/press_on_v2.ino`, pick your board and port, upload.
3. Tools > Serial Plotter, 115200.
4. Rest a fingertip on the heart sensor, lightly and still. The number appears after about 8 seconds.

## Plan

| Step | What | Done when |
| --- | --- | --- |
| 1 | Three sensors on a breadboard, over USB | Your pulse shows in the plotter, temperature and squeeze move |
| 2 | Accuracy: compare with a chest strap or finger oximeter, sitting, talking, squeezing | A table of error in each case |
| 3 | Where the pulse sensor goes (ball, other hand, wrist, ear) | One place picked, with the numbers that show why |
| 4 | Send over Bluetooth to a web page | A phone or laptop shows the three readings live, no cable |
| 5 | Battery, haptics, own PCB | Runs an hour unplugged on your board |
| 6 | Printed shell, 5 units | Five built, problems found while building written down |
