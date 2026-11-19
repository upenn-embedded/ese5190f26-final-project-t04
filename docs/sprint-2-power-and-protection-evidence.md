# Sprint 2 Power and Protection Bench Tests

ThermoPal T04 · Station 3 · November 18, 2026

## Setup

- [Station 3 overview](../images/sprint-2/power-and-protection/01-bench-setup-output-off.jpg) shows the instruments, breadboard and wiring with supply output off.
- [Relay wiring close-up](../images/sprint-2/power-and-protection/06-relay-wiring-closeup.jpg) and [fan branch before power-on](../images/sprint-2/power-and-protection/07-fan-wiring-before-test.jpg) show the physical setup at two stages of the bench work.
- [Unloaded relay test schematic](../images/sprint-2/power-and-protection/08-relay-bench-schematic.png) shows the two thermostat switches in series with the coil, the MOSFET driver and the meter on the isolated contacts. The [breadboard wiring guide](../images/sprint-2/power-and-protection/09-breadboard-wiring-guide.png) shows sample hole locations and the intended fused-bus branches for the relay, buck and fan. The diagrams document the test configuration and planned routing. The photos document the physical build.

## Results

- **Fused supply and buck.** We measured **12.010 V DC** between the fused bus and ground. The standalone buck read about **5 V** with no load, as recorded in the bench notes. Loaded regulation remains open. [Fused-bus reading](../images/sprint-2/power-and-protection/02-fused-bus-12p010v.jpg)
- **Relay troubleshooting.** We initially measured **9.220 V** across the coil with a 0 V command. With the MOSFET removed, its body diode read **0.5275 V** forward and **OL** in reverse. After reseating the MOSFET, the coil read **0.37 mV** at 0 V, and the contacts opened, closed and opened as we stepped the command through 0, 5 and 0 V. The cause of the initial reading remains unconfirmed. [Initial reading](../images/sprint-2/power-and-protection/03-relay-coil-at-0v-before-reseat.jpg) · [Forward diode reading](../images/sprint-2/power-and-protection/10-mosfet-body-diode-forward.jpg) · [Reverse diode reading](../images/sprint-2/power-and-protection/11-mosfet-body-diode-reverse.jpg) · [Coil reading after reseating](../images/sprint-2/power-and-protection/04-relay-coil-at-0v-after-reseat.jpg)
- **Thermostat path checks.** We opened each path in turn with supply output off. In each case the contacts stayed open when we reapplied the 5 V command. The bench notes record the outcome. Only the meter was connected to the contacts. Thermal trip points, post-trip peak temperature and power removal under load are still to be measured.
- **Fan trial.** The fan spun during the trial, as observed at the bench. The 4.2-second clip starts at the fan and pans to the supply. The supply channel reads about **0.101 A** in current limit and **4–5 V**. The next test will measure the isolated fan's running current at 12 V. [Fan trial video](../images/sprint-2/power-and-protection/12-fan-spin-up-bench-trial.mp4) · [Supply display](../images/sprint-2/power-and-protection/05-fan-trial-supply-in-current-limit.jpg)
