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

ThermoPal is a temperature-controlled cup coaster with an animated desktop companion and Wi-Fi voice conversation. An ATmega328PB reads two sensors, controls a reversible thermoelectric module (TEC) and drives face and status displays. Reliable warming and holding come first, followed by below-ambient cooling. An ESP32-S3 audio board handles cloud voice interaction independently of thermal control.

### 2. Motivation

A drink can go cold during a long study session. We want to keep it warm and make the coaster enjoyable to have on a desk. We chose a reversible TEC to try heating and cooling with one actuator. Cup contact and waste heat may limit cooling, so we will test those first.

### 3. System Block Diagram

![ThermoPal components, interfaces and power branches](images/proposal/diagrams/system-block-diagram.png)

Two NTC thermistors measure the plate and fin base through dividers and RC filters. The ATmega reads them through its ADC and drives the Pololu 1451 H-bridge with PWM. The face TFT uses SPI and the status OLED uses I2C. MODE changes mode; SET selects a tested preset. The temperature readout says PLATE because we measure the thermal assembly, not the drink.

A fused 12 V / 6.67 A adapter powers the bridge and fixed-polarity fan; regulators provide 5 V for logic and audio. Two 1000 uF / 25 V low-impedance capacitors buffer the fused input before the relay. Two normally closed thermostats can open the relay coil circuit independently of firmware. An existing IRLB8721 switches the coil, with a 1N5817 flyback diode, 1 kohm gate resistor and 47 kohm gate-source pull-down. Fan and logic stay powered after cutoff. High-current paths use rated terminals and 18 AWG wire, with USB isolated from external logic power.

The fan comes with the TEC assembly and ventilates its heatsink below the plate. During cooling, the sink releases both heat taken from the cup and the TEC's electrical losses. We plan to keep it initially; removal depends on limited-power fan-on/off tests showing adequate temperature margin.

We will implement bounded PI feedback in bare-metal register-level C, with hysteresis as a fallback if it meets the same targets. The states are OFF, HEAT, COOL and latched FAULT; COOL requires thermal validation. Drive stops before polarity reverses. A low-power step test will guide controller tuning. Small TFT updates fit the MCU's 2 KB SRAM and leave time for control.

Our three course topics are timers/PWM, interrupts and signal conditioning/filtering. Thermistors and buttons provide inputs, including analog sensing; the TEC and displays provide outputs. SPI/I2C cover the separate serial-peripheral requirement.

Voice interaction uses a Waveshare ESP32-S3 audio board with a microphone, speaker and Wi-Fi connection to cloud speech/LLM services. Hold MODE, wait for the listening cue, speak and release to finish; a voice hold must not also change mode. A level-shifted UART carries start/stop/cancel and status, with the debugger transmitter disconnected. Voice can read status and request expressions, but cannot change thermal settings or reset faults. The auxiliary firmware and supplier need approval.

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
| SRS-01 | Sample both NTCs periodically; initial rates are 200 Hz per channel and 20 Hz control. Target timing variation <=10% and calibrated error <=1 C. Check against a reference thermometer and record sampling/control timestamps under display/serial load. |
| SRS-02 | Regulate a tested warm-plate preset. Initial target: 45 C +/-2 C for 30 min after settling, with <=3 C overshoot. Verify with an independent plate probe. Further presets need separate tests. |
| SRS-03 | Reset/watchdog recovery leaves TEC off. Detected sensor, temperature, driver or bridge-supply faults disable PWM/RUN within 100 ms and latch FAULT. Inject faults on dummy loads; measure detection-to-command delay and actual drive removal separately. |
| SRS-04 | Show PLATE temperature, mode, target and faults, with distinct expressions. Target status updates within 250 ms. Check visibility and control timing under display load. |
| SRS-05 | Respond within 200 ms of MODE release or a recognized SET press. Disable drive and clear control history before reversal; initially require >=1 s and both interfaces at 18-40 C. Holding SET for 2 s clears a resolved fault to OFF. Test transitions and interlocks. |
| SRS-06 | Operate for 30 min without a PC and report temperature, mode and duty at >=1 Hz over UART. Verify external-power operation and USB isolation. Debugging and audio use this UART alternatively. |
| SRS-07 | Support push-to-talk over Wi-Fi without a PC. Release-before-ready cancels capture; timeouts handle lost messages or network/module failure. Test hold/release, fan noise and link loss while thermal control continues independently. |

### 6. Hardware Requirements Specification (HRS)

**6.1 Definitions**

TEC: thermoelectric module. NTC: temperature-dependent resistor. RH: relative humidity. The baseline trial is defined in Section 8.

**6.2 Functionality**

| ID | Requirement and validation |
| --- | --- |
| HRS-01 | Integrate >=2 inputs, including an analog input, >=2 outputs and an I2C/SPI peripheral. Demonstrate sensors, buttons, TEC and displays in one firmware image. |
| HRS-02 | Secondary cooling target: 150 g water from 25 to <=20 C within 20 min at 24-25 C ambient, and >=4 C below the passive-coaster baseline. Measure liquid temperature independently in repeated trials. If infeasible, agree a reduced scope; fan cooldown is not below-ambient refrigeration. |
| HRS-03 | Initial warming target: 150 g water from 25 to 35 C in 20 min. Holding target: with a lid, water starting at 45 C remains >40 C and >=3 C above baseline after 30 min. Repeat matched trials and report variability. |
| HRS-04 | Use the 80 W adapter with a 72 W average operating allocation and continuous audio power. Start 10 kHz TEC PWM at zero and ramp to at most 50% in either mode. Verify average input <=6 A, 12 V rail within 11.4-12.6 V and both 5 V rails within 4.75-5.25 V after startup, including playback. Measure ripple, TEC on-current and terminal/driver temperatures. Keep high current off breadboards. |
| HRS-05 | Two 60 C +/-5 C thermostats can each independently interrupt the relay coil. Software stops at indicated 55 C on either interface; target post-trip peak <75 C against the TEC's 80 C ceiling. Test both cutoffs, mounting lag and actual power removal. |
| HRS-06 | Support 1 kg without tipping or permanent deformation. Accessible enclosure surfaces stay <45 C and PLA panels <40 C. Check proof load, hot spots and creep. |
| HRS-07 | Initially operate at 20-25 C ambient and RH <=50%, stopping drive at an indicated cold-interface temperature of 18 C. Inspect both polarities for condensation and check gradients; the guard does not guarantee moisture prevention. |
| HRS-08 | Provide a serviceable enclosure with clear airflow and liquid separation. Check actual parts, wire bends, cup removal, display visibility and cover access before final printing. |

Cooling 150 g water by 5 C in 20 min requires 2.61 W average heat removal. Including the cup, plate and an assumed 3 W heat gain gives about 6.5 W. A preliminary constant-property TEC model at 50% PWM predicts about 8 W cold-side pumping with an 18 C cold junction and 50 C hot junction. This supports an initial trial, not a guaranteed cooling rate; cup contact and actual sink temperature must be measured.

We size the supply for one TEC mode plus continuous voice. The audio branch receives 21 W input allocation: 5.25 V x 3 A / 75% assumed conversion efficiency. This reserves regulator capacity, not measured voice consumption. Fan, logic, relay and power-path losses receive another 10 W. Using 12.6 V and a conservative 6.5 A on-pulse sizing allowance gives 12.6 x 6.5 x 50% + 21 + 10 = 71.95 W average. An 80 W adapter leaves about 8 W capacity. This is a procurement allowance, not a demonstrated minimum supply requirement. Check that actual TEC on-current stays within its 6 A rating; PWM limits average power, not pulse current. Input capacitors buffer pulses, with startup and ripple checked by scope. Locate the RXEF250 audio-input PTC below 40 C ambient, where its hold rating is 2.03 A.

### 7. Bill of Materials (BOM)

The [project BOM](https://docs.google.com/spreadsheets/d/11kOpGOFjXiqWCVX3qactPIru6UwWZ-g0PfxNl2Kbuu0/edit#gid=253149064) lists the Adafruit 1335 TEC/heatsink/fan assembly, Pololu 1451 bridge, two NTCs, two 67L060 thermostats, relay, aluminum plate and single-wall cup. We will reuse the kit's MCU, face TFT, buttons and UART level shifter and request the other listed modules from course inventory.

Estimated procurement is USD 173.08 for the complete system, including voice, excluding shipping and tax. It includes a MEAN WELL GST90A12-P1M 12 V / 6.67 A adapter, matching 5.5 x 2.5 mm center-positive jack and grounded C13 cord. Basic resistors, filter capacitors, tape and screws are listed as lab supplies; the relay MOSFET and diode come from our kits. A loaned compatible adapter and cord would save USD 35.17; both remain budgeted. Printing mass/colors can change after slicing. Purchases use the course form: DigiKey is approved, Amazon is for non-electronic items, and other vendors need staff approval.

### 8. Final Demo Goals

Visitors will try warming/holding, controls, temperature indication and expressions on one assembled device running one firmware image. Recorded thermal curves will show longer tests. Visitors will also try push-to-talk voice interaction. Thermal curves and voice/link-loss tests will support the demonstration. The 60-minute showcase needs an outlet, ventilation and a stable desk, plus Wi-Fi for voice. Liquid trials use non-consumable water in a staff-approved contained area under supervision.

For the baseline, the same cup sits on an ordinary insulating coaster and cools naturally. Each baseline/ThermoPal pair uses 150 +/-1 g water at the same starting temperature, with matching lid, probe position and ambient conditions. We will reset the cup/device between runs, alternate order and aim for three pairs per tested mode.

An independent liquid probe will measure the drink; a surface probe will check the plate/fin. We will record reference accuracy and use lab thermometry, a current-limited supply and DMM. MCU timestamps and UART logs will provide routine firmware timing measurements; an oscilloscope will check supply ripple and actual drive removal. A logic analyzer is optional for bus debugging. Tests also need a balance, RH meter and containment tray. Fault injection, reset, cutoff-lag, load and condensation tests will check the assembled device. Weak cooling or excessive enclosure heat will prompt contact/airflow changes or a smaller scope agreed with our Account Manager. Voice integration runs alongside thermal development; cosmetic detail follows system integration.

### 9. Sprint Planning

Initial leads are Yuchen He (A), thermal/power/sensing; Qianya Gao (B), control/faults/serial; and Yiran Zhu (C), mechanics/displays/documentation. We will adjust roles; everyone writes firmware and reviews each other's work. We expect about eight hours per student per week. After Account Manager review, we aim for the Nov 1, 11:59 pm order batch; Nov 5, 11:59 pm is the final deadline.

| Milestone | Functionality achieved | Distribution of work |
| --- | --- | --- |
| Sprint #1, Nov 13 | Weeks 1-2: sensing, displays, dummy-load control, initial thermal tests and voice-board bring-up. | A: parts/calibration. B: timers/feedback. C: controls, fit mock-up and audio/Wi-Fi checks. Review cooling early. |
| Sprint #2, Nov 20 | Weeks 3-4: integrate thermal and voice functions and collect validation evidence. | A: power/cutoffs. B: faults/timing/UART. C: enclosure, voice tests and paired trials. |
| MVP, Nov 25 | ATmega firmware integrates thermal control and displays; the UART voice link works. Casework may continue. | All demonstrate progress, evidence and repair priorities. Keep Nov 20 as the earlier internal readiness target. |
| Final demo, Dec 4 | Integrated prototype and documented validation; report due Dec 7. | All run regression and present. Reserve Nov 21-Dec 3 for fixes and combined thermal/voice tests. |

## Sprint Review #1

### Last week's progress

This sprint focused on the display and local controls using the course kit.

The TFT cycles through HEATING, HOLD and FAULT, showing the mode, target, fault text and an expression for each state. The temperatures (38, 55 and 75 C) are scripted test values. This test covers the state-dependent display content in SRS-04. [Display test code](https://github.com/upenn-embedded/ese5190f26-final-project-t04/blob/ae4a42a8543aa2614f347155770d50bcfafd8471/testLCD.c) · [Demo video](https://github.com/upenn-embedded/ese5190f26-final-project-t04/blob/ae4a42a8543aa2614f347155770d50bcfafd8471/c24caee51553ca6d6b24de07fd69d510.mp4).

![HEATING, HOLD and FAULT on the TFT using simulated temperatures](images/sprint-1/display-states.png)

We tested three buttons with a 20 ms debounce interval and Timer1 configured for a 1 ms tick. The firmware measures from the first sampled release to the test-state update, before printing over UART. `MODE` is the test program's log label. The recorded results are:

| Button 1: 20-21 ms | Button 2: 20-23 ms | Button 3: 20 ms shown |
| --- | --- | --- |
| ![Button 1 UART release-response log](images/sprint-1/buttons/Button1.png) | ![Button 2 UART release-response log](images/sprint-1/buttons/Button2.png) | ![Button 3 UART release-response log](images/sprint-1/buttons/Button3.png) |

These firmware-reported release responses are below the 200 ms target in SRS-05. [Button test code](https://github.com/upenn-embedded/ese5190f26-final-project-t04/blob/a7461d412de17e57ad81ec718f699ebe1985e59c/button_test.c).

We also revised the proposal after the presentation: we shortened the text, explained the heatsink fan's role and defined the passive baseline as the same cup on an ordinary coaster. The BOM now groups duplicate items and identifies kit/lab reuse. Updated cooling-load and power estimates led to an initial 50% TEC duty limit and a separate 5 V voice supply branch.

### Current state of project

The kit board, TFT and buttons are working in separate test programs. Hardware requirements verification is pending while we wait for the parts needed to assemble the thermal power stage and test heating, cooling and hardware cutoffs. The BOM totals USD 173.08 including voice. We are awaiting a decision on our request for USD 23.08 in additional funding or a compatible loaned adapter. Audio supplier and auxiliary firmware approval also remain open.

Our proposal schedule put sensor, power-stage, thermal and voice bring-up in Sprint #1, leaving little buffer for parts delivery. Since the core ordered hardware is not yet available for testing, we moved that work to the next sprint. This week we used the kit to establish the display and input modules; next we will merge them and add sensing and protected power.

### Next week's plan

| Task | Lead | Estimate | Done when |
| --- | --- | --- | --- |
| Time TFT updates with the MCU timer and check the pin map. | Yiran Zhu | 2 h | Timer-based UART logs record repeated display-update durations against 250 ms. PD7 is freed for the planned driver diagnostic input before integration. |
| Merge buttons and display; test MODE/SET and fault logic. | Qianya Gao | 4 h | One program handles the controls during display updates, with response-time records and long-press/reversal tests using simulated sensor values. |
| Collect parts and bring up ADC temperature sensing. | Yuchen He | 4 h | Parts and missing items are recorded; readings are checked with known resistances, then against a reference probe when NTCs are available. |
| Check the power path after the driver/protection parts arrive. | Yuchen He, Qianya Gao | 4 h each | Dummy-load tests verify polarity, PWM and cutoffs. If these pass, record rail voltage/current and plate/fin temperatures during a short, low-duty TEC trial. |
| Resolve the voice approach and start a fit mock-up. | Yiran Zhu | 3 h | Staff's decision is recorded. If approved and available, the audio board gets a power/mic/speaker check; a mock-up checks component clearances. |

If thermal parts are still delayed, we will use lab parts for ADC and dummy-load PWM tests. Closed-loop thermal trials depend on passing the sensing and power-path checks.

## Sprint Review #2 — NTC bring-up (in progress)

### Work completed as of November 18, 2026

We wired two NTC divider/filter circuits to the ATmega328PB Xplained Mini: PLATE on PC0/ADC0 and FIN on PC1/ADC1. Both were tested over the board's USB virtual COM port; the temperature-test startup screen reports control disabled. The standalone Part 1 test reports each channel's ADC reading, startup baseline and change from baseline. These tests check whether the two sensor paths respond independently; they do not yet calibrate temperature or exercise the TEC controller.

![Breadboarded NTC divider and filter circuits connected to the ATmega328PB Xplained Mini](images/sprint-2/0941e4d94cbf6b86d986ec0cf88650e4.jpg)

The raw ADC captures show the intended response when only one thermistor bead is warmed at a time. In the PLATE trial, PLATE fell from its baseline of 511 to 443 (`delta=-68`) while FIN stayed near its baseline of 518 (`delta=+2` to `+3`). In the FIN trial, FIN fell from 518 to 431 (`delta=-87`) while PLATE stayed near 511–514. The opposite channel staying nearly steady in these captures is evidence that the two inputs can respond independently in this setup. The screenshots are selected excerpts, not a continuous log or a repeatability study.

| PLATE bead warmed; FIN nearly steady | FIN bead warmed; PLATE nearly steady |
| --- | --- |
| ![PLATE ADC drops from its 511 baseline toward 443 while FIN stays near 520](images/sprint-2/3438779105299540ca46ee5f2c60311f.png) | ![FIN ADC drops from its 518 baseline toward 431 while PLATE stays near 511 to 514](images/sprint-2/cd709ee09126b348326aa1bd95fb502f.png) |

A separate NTC test display also reported estimated plate and fin temperatures alongside ADC0/ADC1 and `STATUS=OK`. The first capture shows a stable room-temperature readout around PLATE 24.34 °C / FIN 24.08 °C. Later captures show FIN rising from about 23.73 °C to 31.56 °C while PLATE remained near 23.99 °C, then PLATE rising to about 32.22 °C as FIN cooled. These are firmware-reported values. We have not compared them with an independent thermometer, so the screenshots demonstrate response direction and channel identity, not ±1 °C accuracy. The startup banner says `SAMPLING: 200 Hz`, but the rate has not yet been verified with timestamps or an instrument.

| Startup and steady readings | Initial FIN response |
| --- | --- |
| ![NTC test startup banner and stable ADC and reported temperature readings](images/sprint-2/f73bb9da270d9313a07c41b33f6cbc36.png) | ![NTC test startup with FIN ADC decreasing as its reported temperature rises](images/sprint-2/231865377decaf727a4d8225b1023ff7.png) |

| Continued FIN warming and start of PLATE response | Continued PLATE warming |
| --- | --- |
| ![FIN reported temperature reaches about 31.56 C before PLATE starts rising](images/sprint-2/31a9897f8ccf2d3fa465b165be8953c0.png) | ![PLATE reported temperature reaches about 32.22 C as FIN cools](images/sprint-2/6fbb1b29763794f99c21bee7960ee6f9.png) |

### Requirement status and next checks

| Requirement | Evidence so far | Remaining verification |
| --- | --- | --- |
| SRS-01 — two NTC inputs | Both ADC channels produced plausible readings and showed separate warming responses in the captures above. | Use known resistances and an independent temperature probe for calibration; save raw logs and measure sampling/control timing under display and UART load. |
| HRS-01 — integrated inputs, outputs and serial peripheral | The two analog inputs and USB serial reporting work in this isolated sensor test. | Demonstrate sensors, buttons, TEC drive, TFT and OLED together in one firmware image. |

The next integration step is to bring these sensor readings into the student-written main firmware with buttons and both displays, then verify the protected 12 V path on a dummy load before a TEC trial. Sensor readings alone do not establish warm-plate regulation, cooling performance, fault shutdown or hardware cutoff operation. We will record the power conditions, firmware commit, reference measurements and any failed trials when those tests run.
