# MVP bench integration

## Build and wiring

We used the low-power, no-H-bridge build on the Lab 4 ATmega328PB Xplained Mini. The integrated bench setup had two NTC channels, the three buttons, one TFT, the switched fan branch and K1 driving the TEC in the cooling polarity. [Build profiles and pin map](../thermopal_three_button/README.md) · [System block diagram](../images/mvp/system-block-diagram.png)

![Bench wiring diagram showing separate 12 V and 3 V supplies with a common ground](../images/mvp/bench-wiring.svg)

- The E3631A **+25 V** channel is set to **12 V**. Its fused bus feeds the buck, the fan branch and the K1 coil through the two normally closed thermostats. The buck supplies the controller through Micro-USB. PC5 drives the fan MOSFET through a 1 kΩ gate resistor with a 47 kΩ pull-down. The diode across the fan has its cathode on the fan-positive node.
- The E3631A **+6 V** channel is set to **3.00 V** with a **1.00 A** current limit. Its positive lead goes to K1 pin 3. For cooling, K1 pin 4 goes to the TEC red lead and the TEC black lead goes to common ground. PB0 drives the relay MOSFET, and PC2 reads the junction of the 100 kΩ/33 kΩ divider on pin 4. The TEC load circuit uses separate power leads.
- Both supply returns share the circuit ground. The DMM uses DCV across the TEC, red on K1 pin 4 and black on the TEC return. Read actual TEC-branch current on the +6 V channel of the supply. The display on that channel can still show about 3 V with K1 open.

The [temperature board test](../tests/board_smoke/README.md) documents both NTC dividers, and the [sensor board photo](../images/sprint-2/0941e4d94cbf6b86d986ec0cf88650e4.jpg) shows the original two-channel wiring. The [firmware pin map](../thermopal_three_button/README.md) covers the three buttons and single SPI TFT in the integrated build.

## November 23 recordings

### Test 1 · 20 °C setpoint cutoff

The recorded display shows the button operation, then `AT TARGET` near the setpoint. At about 29.6 s of the original recording, it shows **20.0 °C / BRIDGE FAULT**. At 31.8 s the DMM reads **331.47 mV** and the TEC supply reads **0.001 A**, supporting power removal. In this build the bridge fault at the setpoint is the deliberate stop condition. [Setpoint stop in firmware](../thermopal_three_button/main.c)

[Watch Test 1 · 0:17](../videos/mvp/cooling-and-cutoff.mp4). Original recording length is **32.9 s**. The wait from 17.7–27.3 s plays at 2×. In the edit, look for the cutoff at about **0:15** and the meter at **0:16**.

### Test 2 · Shutdown near the cold limit

With a 15 °C target, the plate display drops from **19.9 °C** at about 4.0 s to **17.9 °C** at 115.2 s of the original recording, a drop of 2.0 °C over about **1 min 51 s**. At about 11.9 s of the original recording, the DMM reads **2.6102 V** and the TEC supply reads **1.006 A**. At about 115.2 s the TFT shows **VIN FAULT**. At about 118 s the DMM reads **0.5895 V** and the TEC supply reads **0.001 A**. The TFT prioritizes VIN over PLATE COLD when both flags are set. The measured 0.5895 V would give about 30 ADC counts at PC2 with the 100 kΩ/33 kΩ divider and a nominal 5 V reference, above the off threshold of 25. A synchronized PC2/PB0 trace and the fault bits would establish the trigger order. [VIN check](../thermopal_three_button/tec_driver.c) · [Cold-limit logic](../thermopal_three_button/safety_monitor.c) · [18 °C setting](../app_config.h) · [TFT fault priority](../thermopal_three_button/lcd.c)

[Watch Test 2 · 1:07](../videos/mvp/low-temperature-shutdown.mp4). Original recording length is **1 min 58.5 s**. The wait from 16.0–96.0 s plays at 2×. The final approach and TFT fault transition play at 1×. In the edit, the meter shows the active load at **0:05**, the TFT shows the fault at **1:05**, and the meter shows the load off at **1:06**.

Both videos show the original recording clock, playback speed and bench supply setpoints. Camera moves and room audio were omitted.

## Supporting bench checks

- **Fan, buck and relay.** In separate 12 V bench checks, the fan-only branch measured **11.782 V** and the supply read **0.241 A**. With the ATmega powered through the buck and Micro-USB, the DMM read **5.0883 V** on the logic supply. With the fan running and the buck unloaded, K1 delivered **11.925 V** to the 200 Ω dummy load. The 12 V source then read **12.02 V / 0.335 A** for the whole setup. [Relay schematic and wiring photos](sprint-2-power-and-protection-evidence.md)
- **Manual TEC polarity.** We changed polarity between two low-power runs and used a separate ATmega with the plate thermistor as the readout. The plate went from **22.9 to 22.7 °C** in the cooling direction and from **22.2 to 23.5 °C** in the heating direction. The TFT mode and status belong to the readout board. The samples show the plate temperature changing in opposite directions under two different starting conditions.

![Bench instruments showing separate buck, fan and relay checks](../images/mvp/branch-power-readings.jpg)

![Plate readings at the start and end of each manual polarity run](../images/mvp/manual-tec-polarity.jpg)

## Demo scope

The integrated run verifies cooling and TEC cutoff at 20 °C. For heating, swap the TEC leads with both supply outputs off, select HEATING and rehearse START and CANCEL while watching the plate reading and TEC current. The remaining power-stage checks cover shutdown latency, thermostat heat trips, the 80 W adapter and automatic reversal and hold.
