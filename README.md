# Final Project

**Team Number:** 4

**Team Name:** ThermoPal

| Team Member Name | Email Address |
| --- | --- |
| Yiran Zhu | yiranzhu@engineering.upenn.edu |
| Qianya Gao | qianyag@engineering.upenn.edu |
| Yuchen He | heyuchen@engineering.upenn.edu |

**GitHub Repository URL:** https://github.com/upenn-embedded/ese5190f26-final-project-t04

**Review materials** · [Sprint Review #1](https://github.com/upenn-embedded/ese5190f26-final-project-t04#sprint-review-1) · [Sprint Review #2](https://github.com/upenn-embedded/ese5190f26-final-project-t04#sprint-review-2) · [Test evidence and videos](https://github.com/upenn-embedded/ese5190f26-final-project-t04/blob/main/docs/README.md)

## Final Project Proposal

### 1. Abstract

ThermoPal is a temperature-controlled cup coaster with an animated desktop companion and Wi-Fi voice conversation. An ATmega328PB reads two sensors, controls a reversible thermoelectric module (TEC) and drives face and status displays. Reliable warming and holding come first, followed by below-ambient cooling. An ESP32-S3 audio board handles cloud voice interaction independently of thermal control.

### 2. Motivation

A drink can go cold during a long study session. We want to keep it warm and make the coaster enjoyable to have on a desk. We chose a reversible TEC to try heating and cooling with one actuator. Cup contact and waste heat may limit cooling, so we will test those first.

### 3. System Block Diagram

```mermaid
flowchart TD
    Buttons["MODE / SET / START-CANCEL"] -->|GPIO| MCU["ATmega328PB"]
    Sensors["Plate and fin NTCs"] -->|ADC| MCU
    MCU -->|SPI0| Display["TFT 1 face and status"]
    MCU -->|PC5| FanSwitch["Fan MOSFET"]
    FanSupply["Fused 12 V fan branch"] --> FanSwitch
    FanSwitch --> Fan["Heatsink fan"]
    MCU -->|"PWM and direction"| Bridge["Pololu 1451 H-bridge"]
    Protection["Fused 12 V and thermostat-controlled relay"] --> Bridge
    Bridge --> TEC["Reversible TEC"]
    MCU <-->|"Level-shifted UART"| Voice["ESP32-S3 voice board"]
```

Two NTC thermistors measure the plate and fin base through dividers and RC filters. The ATmega reads them through its ADC and drives the Pololu 1451 H-bridge with PWM. TFT 1 displays the animated face, mode, target, faults and PLATE temperature. PLATE refers to the thermal assembly. MODE selects the operating mode, SET selects a tested temperature preset, and START/CANCEL starts or cancels the selected operation. The OLED was dropped from the current design. See the [original proposal block diagram](https://github.com/upenn-embedded/ese5190f26-final-project-t04/blob/main/images/proposal/diagrams/system-block-diagram.png) for the earlier layout and detailed power paths.

#### Display, button, and fan pin assignments

| Signal | ATmega328PB GPIO |
| --- | --- |
| TFT 1 CS | PB2 |
| Fan MOSFET control | PC5 |
| TFT MOSI (SPI0) | PB3 |
| TFT SCK (SPI0) | PB5 |
| TFT D/C | PC3 |
| Button 1: MODE | PD2 |
| Button 2: SET | PD3 |
| Button 3: START/CANCEL | PC4 |

The current firmware uses TFT 1 on PB2 and commands the independent fan MOSFET on PC5. PC5 also serves as I²C0 SCL and must be dedicated to the fan in this configuration. TFT 1 uses four GPIOs excluding RESET, and the three active-low buttons use three more. The interface does not use PE0 or PB4. See [the firmware pin map](https://github.com/upenn-embedded/ese5190f26-final-project-t04/blob/main/pinmap.h).

A fused 12 V / 6.67 A adapter powers the bridge and fixed-polarity fan; regulators provide 5 V for logic and audio. Two 1000 uF / 25 V low-impedance capacitors buffer the fused input before the relay. Two normally closed thermostats can open the relay coil circuit independently of firmware. An existing IRLB8721 switches the coil, with a 1N5817 flyback diode, 1 kohm gate resistor and 47 kohm gate-source pull-down. The fan and logic use branches independent of the TEC relay. The fan can continue cooling the heatsink after the relay opens. High-current paths use rated terminals and 18 AWG wire, with USB isolated from external logic power.

The fan comes with the TEC assembly and ventilates its heatsink below the plate. During cooling, the sink releases both heat taken from the cup and the TEC's electrical losses. We plan to keep it initially; removal depends on limited-power fan-on/off tests showing adequate temperature margin.

We will implement bounded PI feedback in bare-metal register-level C, with hysteresis as a fallback if it meets the same targets. The states are OFF, HEAT, COOL and latched FAULT; COOL requires thermal validation. Drive stops before polarity reverses. A low-power step test will guide controller tuning. Small TFT updates fit the MCU's 2 KB SRAM and leave time for control.

Our three course topics are timers/PWM, interrupts and signal conditioning/filtering. Thermistors and buttons provide inputs, including analog sensing; the TEC and displays provide outputs. SPI0 covers the separate serial-peripheral requirement.

Voice interaction uses a Waveshare ESP32-S3 audio board with a microphone, speaker and Wi-Fi connection to cloud speech/LLM services. Hold MODE, wait for the listening cue, speak and release to finish; a voice hold must not also change mode. A level-shifted UART carries start/stop/cancel and status, with the debugger transmitter disconnected. Voice can read status and request expressions, but cannot change thermal settings or reset faults. The auxiliary firmware and supplier need approval.

### 4. Design Sketches

![Preliminary companion and thermal-pod concept](images/proposal/design-sketches/naiwa-product-concept.png)

The yellow frog-inspired character sits beside the thermal pod, keeping its face visible around the cup. The preliminary envelope is 290 x 190 x 185 mm, excluding cup and adapter. A 150 mm diameter, 3 mm aluminum plate sits above the roughly 78 mm thermal assembly. Perimeter supports carry cup weight around the TEC.

We plan to use a single-wall metal cup, about 79 mm wide x 85 mm high. MODE, SET, START/CANCEL and the status TFT stay on the pod; the face TFT sits behind a printed mask. The image sets the visual direction. Actual screen size requires closer eye/mouth spacing, and hands must stay below the hot plate. A face test print and fit mock-up will guide final contours, colors and audio placement. Lab FDM printing, supervised plate drilling/deburring and removable panels allow assembly and access.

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

The [project BOM](https://docs.google.com/spreadsheets/d/11kOpGOFjXiqWCVX3qactPIru6UwWZ-g0PfxNl2Kbuu0/edit#gid=253149064) lists the Adafruit 1335 TEC/heatsink/fan assembly, Pololu 1451 bridge, two NTCs, two 67L060 thermostats, relay, aluminum plate and single-wall cup. The current firmware uses one ST7735 TFT and three buttons. We will reuse the kit's MCU, face TFT, buttons and UART level shifter and request the other listed modules from course inventory.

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
| MVP, Wed Nov 25 (Friday lab schedule) | Demonstrate the core electronics and firmware. Casework may continue. | All present the working device, HRS/SRS evidence and remaining risks. [Course schedule](https://docs.google.com/spreadsheets/d/1kTMOhlJQoHWKX41Ov7w8-TAQ5sWrGZcvn7qWxHbrTjA/edit#gid=24671963&range=A48:F50) |
| Final demo, Dec 4 | Integrated prototype and documented validation; report due Dec 7. | All run regression and present. Reserve Nov 26-Dec 3 for fixes and combined thermal/voice tests. |

## Sprint Review #1

### Last week's progress

This sprint focused on the display and local controls using the course kit.

The TFT cycles through HEATING, HOLD and FAULT, showing the mode, target, fault text and an expression for each state. The temperatures (38, 55 and 75 C) are scripted test values. This test covers the state-dependent display content in SRS-04. [Display test code](https://github.com/upenn-embedded/ese5190f26-final-project-t04/blob/ae4a42a8543aa2614f347155770d50bcfafd8471/testLCD.c) · [Demo video](https://github.com/upenn-embedded/ese5190f26-final-project-t04/blob/main/videos/sprint-1/lcd-demo.mp4).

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

## Sprint Review #2

### Last week's progress

We brought up the two temperature inputs and the 12 V protection circuit separately. Splitting the work let us check the sensors and trace a relay fault without powering the TEC.

**Temperature sensing.** We warmed one NTC at a time on the USB-powered ATmega328PB. The plate channel (PC0/ADC0) fell from **511 to 443 counts** while the fin channel stayed near **520–521**. When we warmed the fin sensor (PC1/ADC1), it fell from **518 to 431 counts** while the plate channel stayed near **511–514** at the low point. A separate run reported room-temperature estimates near **24 °C**. These tests establish channel identity and response direction. Calibration against a reference thermometer and sampling-rate measurements are still open. [Wiring photo](https://github.com/upenn-embedded/ese5190f26-final-project-t04/blob/main/images/sprint-2/0941e4d94cbf6b86d986ec0cf88650e4.jpg) · [Raw ADC test code](https://github.com/upenn-embedded/ese5190f26-final-project-t04/blob/main/temperature_test_main.c) · [Startup](https://github.com/upenn-embedded/ese5190f26-final-project-t04/blob/main/images/sprint-2/f73bb9da270d9313a07c41b33f6cbc36.png) · [FIN warming](https://github.com/upenn-embedded/ese5190f26-final-project-t04/blob/main/images/sprint-2/231865377decaf727a4d8225b1023ff7.png) · [FIN peak](https://github.com/upenn-embedded/ese5190f26-final-project-t04/blob/main/images/sprint-2/31a9897f8ccf2d3fa465b165be8953c0.png) · [PLATE warming](https://github.com/upenn-embedded/ese5190f26-final-project-t04/blob/main/images/sprint-2/6fbb1b29763794f99c21bee7960ee6f9.png).

| PLATE sensor warmed | FIN sensor warmed |
| --- | --- |
| ![PLATE ADC drops from 511 to 443 counts](images/sprint-2/3438779105299540ca46ee5f2c60311f.png) | ![FIN ADC drops from 518 to 431 counts](images/sprint-2/cd709ee09126b348326aa1bd95fb502f.png) |

**Firmware.** We added temperature processing, periodic UART logging, and fault-latch logic to the main program. The safety-test firmware leaves TEC output disabled. We still need an integrated test to measure shutdown timing and confirm actual power removal.

In the student firmware, each temperature update feeds the safety check.

```c
/* Update temperature measurements */
temperature_update_50ms();

/* Evaluate safety conditions */
safety_update(current_mode);
```

[Original code in main.c](https://github.com/upenn-embedded/ese5190f26-final-project-t04/blob/8151ed8b44cd483cfb3f4a2eaacaa029492861c0/main.c#L269-L279) · [Firmware commit](https://github.com/upenn-embedded/ese5190f26-final-project-t04/commit/8151ed8b44cd483cfb3f4a2eaacaa029492861c0).

**Power and protection.** We assembled the fused supply, relay driver, buck converter and fan branch at Station 3. We measured **12.010 V** at the fused bus and about **5 V** from the unloaded buck. The relay coil read **9.220 V** at a 0 V command before reseating the MOSFET and **0.37 mV** afterward. The contacts then followed a **0 → 5 → 0 V** command (open → closed → open). Opening either thermostat path separately kept the unloaded contacts open when we reapplied the 5 V command. [Bench readings and troubleshooting](https://github.com/upenn-embedded/ese5190f26-final-project-t04/blob/main/docs/sprint-2-power-and-protection-evidence.md).

![Relay protection bench schematic with two normally closed thermostats, MOSFET driver and isolated contact measurement](images/sprint-2/power-and-protection/relay-bench-test.png)

*Relay bench test.* TH1 and TH2 are normally closed thermostats, and D1 is the flyback diode. The meter measured continuity across the isolated K1 contact without a load.

| Relay wiring at Station 3 | Fan branch before power-on |
| --- | --- |
| [![Relay bench wiring close-up](images/sprint-2/power-and-protection/relay-wiring-crop.jpg)](https://github.com/upenn-embedded/ese5190f26-final-project-t04/blob/main/images/sprint-2/power-and-protection/06-relay-wiring-closeup.jpg) | [![Fan branch before power-on](images/sprint-2/power-and-protection/fan-wiring-crop.jpg)](https://github.com/upenn-embedded/ese5190f26-final-project-t04/blob/main/images/sprint-2/power-and-protection/07-fan-wiring-before-test.jpg) |

**Fan trial.** The fan spun during the bench trial, as observed at the bench. The clip shows the fan and then the supply, which reached current limit at about **0.101 A** and **4–5 V**. Rated 12 V operation and fan-only running current still need a separate test.

![Fan trial preview showing the fan assembly followed by the bench power supply](images/sprint-2/power-and-protection/fan-trial-preview.gif)

[View the full fan trial video on GitHub](https://github.com/upenn-embedded/ese5190f26-final-project-t04/blob/main/images/sprint-2/power-and-protection/12-fan-spin-up-bench-trial.mp4).

| Fused bus · 12.010 V DC | Fan trial · supply in current limit |
| --- | --- |
| [![Fused-bus meter reading of 12.010 V](images/sprint-2/power-and-protection/fused-bus-display-crop.jpg)](https://github.com/upenn-embedded/ese5190f26-final-project-t04/blob/main/images/sprint-2/power-and-protection/02-fused-bus-12p010v.jpg) | [![Fan trial supply display in current limit at about 0.101 A](images/sprint-2/power-and-protection/fan-current-limit-display-crop.jpg)](https://github.com/upenn-embedded/ese5190f26-final-project-t04/blob/main/images/sprint-2/power-and-protection/05-fan-trial-supply-in-current-limit.jpg) |

**Voice power budget.** The Sprint 1 feedback asked for the voice board and speaker power calculations. As a sizing example, 3 W delivered to the speaker at an assumed 80% amplifier efficiency draws 3.75 W, or 0.75 A from a nominal 5 V rail. That amplifier load shares the 5 V branch with the ESP32-S3, Wi-Fi, microphones and LEDs. For supply sizing, we reserve the full buck capacity (5.25 V × 3 A = 15.75 W), including the amplifier. At 75% assumed buck efficiency this is 21 W, or 1.75 A from 12 V. Combined with the existing 40.95 W TEC allowance and 10 W for the other loads, the average budget is 71.95 W against the 80 W adapter. We will verify the speaker rating and measure the branch at idle, during Wi-Fi connect and during loud playback, then check the rail voltage with the TEC active. [Voice board documentation](https://docs.waveshare.com/ESP32-S3-AUDIO-Board) · [5 V buck specifications](https://www.adafruit.com/product/1385).

### Current state of project

The NTC input board and relay protection circuit are ready for the next round of bench integration. The H-bridge and an appropriate dummy load are needed for the next power test, and the controller remains on USB while we check the 5 V supply under load. Heating, cooling, and voice are still outside this tested setup.

| Requirement | Result this sprint | Remaining check |
| --- | --- | --- |
| SRS-01 · temperature sampling | Both ADC channels respond independently. | Verify 200 Hz sampling per channel, 20 Hz updates and timing variation under load. Check timing variation against 10% and calibrated readings against ±1 °C. |
| HRS-05 · independent thermal cutoffs | Either open thermostat path prevented the unloaded relay from closing. | Measure live cutoff and actual power removal under load. Verify the 55 °C software cutoff, each thermostat at 60 ± 5 °C, and post-trip peak below 75 °C. |

### Next week's plan

**Nov 20 · Sprint Review #2.** Bring the current hardware and measurements to the review. The README submission is due at 11:59 p.m. EST. Check the power-stage parts for the next bench session.

**Nov 21–24 · MVP preparation.** Prepare the power stage, USB-powered control board and sensor assembly in parallel. Combine the builds after the dummy-load cutoff and firmware safe states pass. Reserve Nov 24 for troubleshooting and rehearsal. The estimates below include about two hours per person for that block.

| Task | Lead | Estimate | Done when |
| --- | --- | --- | --- |
| Protected power and thermal bring-up | Yuchen He | 8–10 h | Confirm the H-bridge and rated dummy load. Record the fan at 12 V, loaded buck output and actual load cutoff through each thermostat path. When the voice board is available, log the audio branch voltage and current during playback. After the protection checks pass, run a dry, low-power warming and hold trial with the mounted fan and sensors. |
| Firmware integration and fault response | Qianya Gao | 8–10 h | One student build runs both NTC channels, all three buttons and both TFTs. Record reset to OFF, UI timing and fault response on the dummy load. Save the build ID and raw logs. Bring up the audio UART only if the module and firmware approval are in place. |
| Sensors, mechanical fit and demo evidence | Yiran Zhu | 6–8 h | Check both NTCs against a reference and confirm the assembled displays and controls. Fit the tray, heatsink and fan securely. Update the MVP block diagram and collect wiring photos and measurements for the demo. |

**Wed Nov 25 · MVP demo.** The Friday lab schedule runs on Wednesday. Present the system diagram, firmware, working device and measured HRS/SRS results in up to 10 minutes, with 5 minutes for questions. Show the working subsystems and explain any remaining integration risks. Add the MVP section to the README and submit its PDF to Gradescope. Include a slide link if slides are used.

## MVP Demo

We integrated the three-button controls, two temperature inputs, TFT and relay-switched TEC on one ATmega328PB. The two bench runs below used the fixed cooling polarity.

### Test 1 · 20 °C setpoint cutoff

The plate reached **20.0 °C**. The no-bridge firmware displayed `BRIDGE FAULT` and stopped the TEC. The TEC supply read **0.001 A** after shutdown.

[![Test 1 preview showing 20.0 °C at cutoff and 0.001 A after shutdown](images/mvp/cooling-and-cutoff-preview.jpg)](https://github.com/upenn-embedded/ese5190f26-final-project-t04/blob/main/videos/mvp/cooling-and-cutoff.mp4)

[Watch Test 1 · 0:17](https://github.com/upenn-embedded/ese5190f26-final-project-t04/blob/main/videos/mvp/cooling-and-cutoff.mp4) · [Download Test 1](https://github.com/upenn-embedded/ese5190f26-final-project-t04/raw/refs/heads/main/videos/mvp/cooling-and-cutoff.mp4)

### Test 2 · Shutdown near the cold limit

With a **15 °C** target, the plate cooled from **19.9 °C** to **17.9 °C** over about **1 min 51 s** of source footage. The TFT displayed `VIN FAULT` and the TEC supply read **0.001 A** after shutdown.

[![Test 2 preview showing 17.9 °C, VIN FAULT and 0.001 A after shutdown](images/mvp/low-temperature-shutdown-preview.jpg)](https://github.com/upenn-embedded/ese5190f26-final-project-t04/blob/main/videos/mvp/low-temperature-shutdown.mp4)

[Watch Test 2 · 1:07](https://github.com/upenn-embedded/ese5190f26-final-project-t04/blob/main/videos/mvp/low-temperature-shutdown.mp4) · [Download Test 2](https://github.com/upenn-embedded/ese5190f26-final-project-t04/raw/refs/heads/main/videos/mvp/low-temperature-shutdown.mp4)

### Demo setup

We will demonstrate fixed-direction cooling with the current-limited bench supply. The 12 V channel powers the controller, fan and K1 coil. A separate 3 V channel supplies the TEC through K1. This covers part of HRS-01 and demonstrates display, button and cutoff behavior relevant to SRS-03/04/05. Adapter operation, automatic direction reversal and closed-loop temperature hold remain to be verified.

[Test readings and original timestamps](https://github.com/upenn-embedded/ese5190f26-final-project-t04/blob/main/docs/mvp-bench-integration.md) · [Bench wiring diagram](https://github.com/upenn-embedded/ese5190f26-final-project-t04/blob/main/images/mvp/bench-wiring.svg)
