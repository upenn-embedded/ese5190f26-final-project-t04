# Sprint 2 Power and Protection Bench Tests

Yuchen He · Station 3 · November 18, 2026

## Measurements

- **Fused 12 V supply.** We measured **12.010 V DC** between the fused supply and GND. The setup photo shows the instruments and relay wiring with the supply output off. [Supply reading](../images/sprint-2/power-and-protection/02-fused-bus-12p010v.jpg) · [Bench setup](../images/sprint-2/power-and-protection/01-bench-setup-output-off.jpg)
- **Relay troubleshooting.** At a 0 V control command, we initially measured **9.220 V** across the coil. After reseating the MOSFET, the same check read **0.37 mV**. The relay then opened, closed, and opened as we stepped the control input through 0, 5, and 0 V. The reseat restored operation during this test. [Before reseating](../images/sprint-2/power-and-protection/03-relay-coil-at-0v-before-reseat.jpg) · [After reseating](../images/sprint-2/power-and-protection/04-relay-coil-at-0v-after-reseat.jpg)
- **First fan trial.** The supply reached current limit at about **0.101 A** and **4–5 V**. This was the supply channel reading during the trial. We will retest the fan on its own at 12 V and record its running current. [Current-limit reading](../images/sprint-2/power-and-protection/05-fan-trial-supply-in-current-limit.jpg)

## Bench observations

- **HRS-05 electrical subtest.** With a 5 V control command, the relay stayed open when either thermostat was removed in separate trials. Power was off during each change. The contact meter was the only load on the relay contacts. We recorded the result in the bench notes. Loaded cutoff, thermal trip points, and post-trip peak temperature are still to be measured.
- **5 V buck.** The standalone converter output read about 5 V at no load, as recorded in the bench notes. We still need to check regulation with the operating load.
