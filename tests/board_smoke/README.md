# ThermoPal NTC board smoke test

The standalone [test program](main.c) reads the plate and fin thermistors on ADC0 and ADC1 and reports each channel's change from its startup baseline. The program includes its UART transmitter. It checks raw ADC response and channel independence. Temperature accuracy and supply regulation require separate measurements.

## Wiring

| Sensor | MCU input | Board header |
| --- | --- | --- |
| PLATE | PC0 / ADC0 | J203-1 |
| FIN | PC1 / ADC1 | J203-2 |

For each channel, connect a 10 kΩ resistor from 5 V to the divider node and the NTC from that node to ground. Connect the divider node to the ADC input through 1 kΩ, with 1 µF from the ADC input to ground. The channels share 5 V and ground and use separate divider nodes. Disconnect USB before changing the wiring and check for a short between 5 V and ground before reconnecting. This setup only needs USB power and the two NTC inputs.

## Run the test

1. In MPLAB X, select ATmega328PB and XC8. Use the default 16 MHz board clock and optimization level `-O1` or higher. Build and flash the standalone [main.c](main.c) as the sole entry point.
2. Open the mEDBG Virtual COM Port at 9600 baud, 8N1, with DTR enabled. Reset the board and leave both thermistors still for at least two seconds to collect the startup baselines.
3. Keep the two thermistors apart and observe both readings for about 30 seconds. Warm the PLATE thermistor by hand for about 30 seconds. Its ADC count should fall while FIN stays near its baseline. Let PLATE recover and repeat for FIN.
4. Save the serial output. Readings near 0 or 1023 raise `CHECK_LOW` or `CHECK_HIGH`. If both channels change sharply together, disconnect USB and check that the divider nodes are separate and both have working ground connections.

Example output

```text
=== PART 1: NTC TEST ===
Baseline: PLATE=627 FIN=620
PLATE=627 base=627 delta=+0 | FIN=620 base=620 delta=+0
PLATE=590 base=627 delta=-37 | FIN=619 base=620 delta=-1
```

The sample counts illustrate the output format. Each `delta` is the current count minus that channel's startup `base`.

[Microchip ATmega328PB Xplained Mini user guide](https://ww1.microchip.com/downloads/aemDocuments/documents/MCU08/ProductDocuments/UserGuides/ATmega328PB-Xplained-Mini-UG-DS50002660B.pdf)
