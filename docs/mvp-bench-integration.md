# MVP bench integration

## Build and wiring

We used the low-power, no-H-bridge build on an ATmega328PB. The integrated bench setup had two NTC channels, the three buttons, one TFT, the switched fan branch and K1 driving the TEC in the cooling polarity. [Build profiles and pin map](../thermopal_three_button/README.md)

![Bench wiring diagram showing separate 12 V and 3 V supplies with a common ground](../images/mvp/bench-wiring.svg)

- The E3631A **+25 V** channel is set to **12 V**. Its fused bus feeds the buck, the fan branch and the K1 coil through the two normally closed thermostats. The buck supplies the controller through Micro-USB. PC5 drives the fan MOSFET through a 1 kΩ gate resistor with a 47 kΩ pull-down. The diode across the fan has its cathode on the fan-positive node.
- The E3631A **+6 V** channel is set to **3.00 V** with a **1.00 A** current limit. Its positive lead goes to K1 pin 3. For cooling, K1 pin 4 goes to the TEC red lead and the TEC black lead goes to common ground. PB0 drives the relay MOSFET, and PC2 reads the junction of the 100 kΩ/33 kΩ divider on pin 4. The TEC load circuit uses separate power leads.
- Both supply returns share the circuit ground. The DMM uses DCV across the TEC, red on K1 pin 4 and black on the TEC return. Read actual TEC-branch current on the +6 V channel of the supply. The display on that channel can still show about 3 V with K1 open.

## November 23 recordings

### Test 1 · 20 °C setpoint cutoff

The recorded display shows the button operation, then `AT TARGET` near the setpoint. At about 29.6 s of the original recording, it shows **20.0 °C / BRIDGE FAULT**. At 31.8 s the DMM reads **331.47 mV** and the TEC supply reads **0.001 A**, supporting power removal. In this build the bridge fault at the setpoint is the deliberate stop condition. [Setpoint stop in firmware](../thermopal_three_button/main.c)

[Watch Test 1 · 0:17](../videos/mvp/cooling-and-cutoff.mp4). Original recording length is **32.9 s**. The wait from 17.7–27.3 s plays at 2×.

### Test 2 · Shutdown near the cold limit

With a 15 °C target, the plate display drops from **19.9 °C** at about 4.0 s to **17.9 °C** at 115.2 s of the original recording, a drop of 2.0 °C over about **1 min 51 s**. At about 11.9 s of the original recording, the DMM reads **2.6102 V** and the TEC supply reads **1.006 A**. At about 115.2 s the TFT shows **VIN FAULT**. At about 118 s the DMM reads **0.5895 V** and the TEC supply reads **0.001 A**. The run establishes shutdown near the configured 18 °C cold limit. The TFT gives VIN fault precedence over the plate-cold message when both are latched. With the documented divider and a nominal 5 V ADC reference, 0.5895 V at the switched node would be about 30 ADC counts. The bench build expects at most 25 counts after relay release, so the residual voltage could explain the VIN message. The original trigger would require a synchronized PC2/PB0 trace and a record of the latched fault bits. [VIN check](../thermopal_three_button/tec_driver.c) · [Cold-limit logic](../thermopal_three_button/safety_monitor.c) · [18 °C setting](../app_config.h) · [TFT fault priority](../thermopal_three_button/lcd.c)

[Watch Test 2 · 1:07](../videos/mvp/low-temperature-shutdown.mp4). Original recording length is **1 min 58.5 s**. The wait from 16.0–96.0 s plays at 2×. The final approach and TFT fault transition play at 1×.

Both videos show the original recording clock, playback speed and bench supply setpoints. Camera moves and room audio were omitted.

## Demo scope

We plan to present the same current-limited bench setup for the fixed-direction cooling demonstration. The tested functions cover parts of HRS-01 and SRS-03/04/05. These runs establish a net cooling trend at the plate, operation of the integrated display and controls, and observed TEC cutoff. They do not measure the fault-to-cutoff interval required by SRS-03. Hardware thermostat trip temperatures, automatic reversal, closed-loop hold and operation on the 80 W adapter are still open. The H-bridge remains the main integration risk. Its first bench check is with a dummy load in each direction before reconnecting the TEC.
