# Final Project

**Team Number:** 4

**Team Name:** ThermoPal

| Team Member Name | Email Address |
| --- | --- |
| Yiran Zhu | yiranzhu@engineering.upenn.edu |
| Qianya Gao | qianyag@engineering.upenn.edu |
| Yuchen He | heyuchen@engineering.upenn.edu |

**GitHub Repository URL:** https://github.com/upenn-embedded/ese5190f26-final-project-t04

## Final Project Proposal

### 1. Abstract

ThermoPal is a temperature-controlled cup coaster with an animated desktop companion. An ATmega328PB reads two sensors, controls a reversible thermoelectric module (TEC) and drives face and status displays. Reliable warming and holding come first. Below-ambient cooling is our next goal; Wi-Fi voice conversation is optional.

### 2. Motivation

A drink can go cold during a long study session. We want to keep it warm and make the coaster enjoyable to have on a desk. We chose a reversible TEC to try heating and cooling with one actuator. Cup contact and waste heat may limit cooling, so we will test those first.

### 3. System Block Diagram

![ThermoPal components, interfaces and power branches](images/proposal/diagrams/system-block-diagram.png)

Two NTC thermistors measure the plate and fin base through dividers and RC filters. The ATmega reads them through its ADC and drives the Pololu 1451 H-bridge with PWM. The face TFT uses SPI and the status OLED uses I2C. MODE changes mode; SET selects a tested preset. The temperature readout says PLATE because we measure the thermal assembly, not the drink.

A fused 12 V supply powers the bridge and fixed-polarity fan; regulators provide 5 V for logic and optional audio. Two normally closed thermostats can open the relay coil circuit independently of firmware. Fan and logic stay powered after cutoff. High-current paths use rated terminals and 18 AWG wire, with USB isolated from external logic power.

The fan comes with the TEC assembly and ventilates its heatsink below the plate. During cooling, the sink releases both heat taken from the cup and the TEC's electrical losses. We plan to keep it initially; removal depends on limited-power fan-on/off tests showing adequate temperature margin.

We will implement bounded PI feedback in bare-metal register-level C, with hysteresis as a fallback if it meets the same targets. The states are OFF, HEAT, COOL and latched FAULT; COOL requires thermal validation. Drive stops before polarity reverses. Small TFT updates fit the MCU's 2 KB SRAM and leave time for control.

Our three course topics are timers/PWM, interrupts and signal conditioning/filtering. Thermistors and buttons provide inputs, including analog sensing; the TEC and displays provide outputs. SPI/I2C cover the separate serial-peripheral requirement.

Optional voice uses a Waveshare ESP32-S3 audio board with a microphone, speaker and Wi-Fi connection to cloud speech/LLM services. Hold MODE, wait for the listening cue, speak and release to finish; a voice hold must not also change mode. A level-shifted UART carries start/stop/cancel and status, with the debugger transmitter disconnected. Voice can read status and request expressions, but cannot change thermal settings or reset faults. The auxiliary firmware and supplier need approval.

### 4. Design Sketches

![Preliminary companion and thermal-pod concept](images/proposal/design-sketches/naiwa-product-concept.png)

The yellow frog-inspired character sits beside the thermal pod, keeping its face visible around the cup. The preliminary envelope is 290 x 190 x 185 mm, excluding cup and adapter. A 150 mm diameter, 3 mm aluminum plate sits above the roughly 78 mm thermal assembly. Perimeter supports carry cup weight around the TEC.

We plan to use a single-wall metal cup, about 79 mm wide x 85 mm high. MODE, SET and the status OLED stay on the pod; the face TFT sits behind a printed mask. The image sets the visual direction. Actual screen size requires closer eye/mouth spacing, and hands must stay below the hot plate. A face test print and fit mock-up will guide final contours, colors and audio placement. Lab FDM printing, supervised plate drilling/deburring and removable panels allow assembly and access.

### 5. Software Requirements Specification (SRS)

**5.1 Definitions**

ADC: analog-to-digital converter. PWM: pulse-width modulation. PI: proportional-integral feedback. FAULT: shutdown requiring deliberate restart.

**5.2 Functionality**

These are initial test targets. We will review changes with our Account Manager during sprints and report measurements in the final report.

| ID | Requirement and validation |
| --- | --- |
| SRS-01 | Sample both NTCs periodically; initial rates are 200 Hz per channel and 20 Hz control. Target timing variation <=10% and calibrated error <=1 C. Check against a reference thermometer and scope timing under display/serial load. |
| SRS-02 | Regulate a tested warm-plate preset. Initial target: 45 C +/-2 C for 30 min after settling, with <=3 C overshoot. Verify with an independent plate probe. Further presets need separate tests. |
| SRS-03 | Reset/watchdog recovery leaves TEC off. Detected sensor, temperature, driver or bridge-supply faults disable PWM/RUN within 100 ms and latch FAULT. Inject faults on dummy loads; measure detection-to-command delay and actual drive removal separately. |
| SRS-04 | Show PLATE temperature, mode, target and faults, with distinct expressions. Target status updates within 250 ms. Check visibility and control timing under display load. |
| SRS-05 | Respond within 200 ms of MODE release or a recognized SET press. Disable drive and clear control history before reversal; initially require >=1 s and both interfaces at 18-40 C. Holding SET for 2 s clears a resolved fault to OFF. Test transitions and interlocks. |
| SRS-06 | Operate for 30 min without a PC and report temperature, mode and duty at >=1 Hz over UART. Verify external-power operation and USB isolation. Debugging and optional audio use this UART alternatively. |
| SRS-07 | If approved and implemented, support push-to-talk without a PC. Release-before-ready cancels capture; timeouts handle lost messages or network/module failure. Test hold/release, fan noise and link loss while thermal control continues independently. |

### 6. Hardware Requirements Specification (HRS)

**6.1 Definitions**

TEC: thermoelectric module. NTC: temperature-dependent resistor. RH: relative humidity. The baseline trial is defined in Section 8.

**6.2 Functionality**

| ID | Requirement and validation |
| --- | --- |
| HRS-01 | Integrate >=2 inputs, including an analog input, >=2 outputs and an I2C/SPI peripheral. Demonstrate sensors, buttons, TEC and displays in one firmware image. |
| HRS-02 | Secondary cooling target: 150 g water from 25 to <=20 C within 20 min at 24-25 C ambient, and >=4 C below the passive-coaster baseline. Measure liquid temperature independently in repeated trials. If infeasible, agree a reduced scope; fan cooldown is not below-ambient refrigeration. |
| HRS-03 | Initial warming target: 150 g water from 25 to 35 C in 20 min. Holding target: with a lid, water starting at 45 C remains >40 C and >=3 C above baseline after 30 min. Repeat matched trials and report variability. |
| HRS-04 | Continuous input <=6.0 A on the 6.67 A supply. Measure startup/PWM current, voltage drop and terminal/driver temperatures, including optional audio. Keep high current off breadboards. |
| HRS-05 | Two 60 C +/-5 C thermostats can each independently interrupt the relay coil. Software stops at indicated 55 C on either interface; target post-trip peak <75 C against the TEC's 80 C ceiling. Test both cutoffs, mounting lag and actual power removal. |
| HRS-06 | Support 1 kg without tipping or permanent deformation. Accessible enclosure surfaces stay <45 C and PLA panels <40 C. Check proof load, hot spots and creep. |
| HRS-07 | Initially operate at 20-25 C ambient and RH <=50%, stopping drive at an indicated cold-interface temperature of 18 C. Inspect both polarities for condensation and check gradients; the guard does not guarantee moisture prevention. |
| HRS-08 | Provide a serviceable enclosure with clear airflow and liquid separation. Check actual parts, wire bends, cup removal, display visibility and cover access before final printing. |

Cooling 150 g water by 5 C requires 3.14 kJ. Including the cup, plate and heat gain, we estimate a 4.5-6.5 W average cold-side load. At 60 W electrical input, the heatsink would reject about 65-67 W. Cup-contact, airflow, sensor-lag and condensation tests, followed by full-DC/PWM trials, will check these estimates and set the usable drive range.

### 7. Bill of Materials (BOM)

The [project BOM](https://docs.google.com/spreadsheets/d/11kOpGOFjXiqWCVX3qactPIru6UwWZ-g0PfxNl2Kbuu0/edit#gid=253149064) lists the Adafruit 1335 TEC/heatsink/fan assembly, Pololu 1451 bridge, two NTCs, two 67L060 thermostats, relay, aluminum plate and single-wall cup. We will reuse the kit's MCU, face TFT and buttons and request the other listed modules from course inventory.

The estimate is $165.38 core or $184.36 with voice, excluding shipping and tax. A school adapter and cord would save $35.17, giving $149.19 with voice; both remain budgeted until allocated. A substitute must provide regulated 12 V, >=6.67 A and a matching 5.5 x 2.5 mm center-positive connection. Printing mass/colors can change after slicing. Purchases use the course form: DigiKey is approved, Amazon is for non-electronic items, and other vendors need staff approval.

### 8. Final Demo Goals

Visitors will try warming/holding, controls, temperature indication and expressions on one assembled device running one firmware image. Recorded thermal curves will show longer tests. Cooling and optional voice enter the demo after validation. The 60-minute showcase needs an outlet, ventilation and a stable desk, plus Wi-Fi for voice. Liquid trials use non-consumable water in a staff-approved contained area under supervision.

For the baseline, the same cup sits on an ordinary insulating coaster and cools naturally. Each baseline/ThermoPal pair uses 150 +/-1 g water at the same starting temperature, with matching lid, probe position and ambient conditions. We will reset the cup/device between runs, alternate order and aim for three pairs per tested mode.

An independent liquid probe will measure the drink; a surface probe will check the plate/fin. We will record reference accuracy and borrow lab thermometry, a current-limited supply, DMM, scope and logic analyzer where available. Tests also need a balance, RH meter and containment tray. Fault injection, reset, cutoff-lag, load and condensation tests will check the assembled device. Weak cooling or excessive enclosure heat will prompt contact/airflow changes or a smaller scope agreed with our Account Manager. Voice and cosmetic detail follow core integration.

### 9. Sprint Planning

Initial leads are Yuchen He (A), thermal/power/sensing; Qianya Gao (B), control/faults/serial; and Yiran Zhu (C), mechanics/displays/documentation. We will adjust roles; everyone writes firmware and reviews each other's work. We expect about eight hours per student per week. After Account Manager review, we aim for the Nov 1, 11:59 pm order batch; Nov 5, 11:59 pm is the final deadline.

| Milestone | Functionality achieved | Distribution of work |
| --- | --- | --- |
| Sprint #1, Nov 13 | Weeks 1-2: sensing, displays, dummy-load control and initial thermal tests. | A: parts/calibration. B: timers/feedback. C: controls and fit mock-up. Review cooling early. |
| Sprint #2, Nov 20 | Weeks 3-4: integrate retained modes and collect validation evidence. | A: power/cutoffs. B: faults/timing. C: enclosure and paired trials. |
| MVP, Nov 25 | One firmware image integrates the core electronics; casework may continue. | All demonstrate progress, evidence and repair priorities. Keep Nov 20 as the earlier internal readiness target. |
| Final demo, Dec 4 | Integrated prototype and documented validation; report due Dec 7. | All run regression and present. Reserve Nov 21-Dec 3 for fixes; add voice only after core work. |
