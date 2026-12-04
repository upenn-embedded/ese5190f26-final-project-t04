# Final Project

**Team Number:** 4

**Team Name:** ThermoPal

| Team Member Name | Email Address |
| --- | --- |
| Yiran Zhu | yiranzhu@engineering.upenn.edu |
| Qianya Gao | qianyag@engineering.upenn.edu |
| Yuchen He | heyuchen@engineering.upenn.edu |

**GitHub Repository URL:** https://github.com/upenn-embedded/ese5190f26-final-project-t04

[Final demo](#final-product-demo) · [Hardware and photos](#assembled-hardware) · [Test results](#srs-validation) · [Wiring and firmware](thermopal_three_button/README.md) · [Proposal and reviews](#final-project-proposal) · [Report PDF](https://upenn-embedded.github.io/ese5190f26-final-project-t04/README.pdf)

## Final Report

ThermoPal is a cup coaster that can heat or cool its aluminum plate. Select a mode and temperature with the buttons. The screen shows the plate temperature, the heatsink temperature, and whether the system is running or has reached its target. Tap the sensor beside the display to change Naiwa's expression while the coaster keeps running.

### Final Product Demo

<video width="720" style="max-width:100%;height:auto" controls preload="metadata" poster="images/final/front.jpg" src="videos/final/thermopal-final-demo.mp4" aria-label="ThermoPal heating, cooling, and touch demonstration">
  <track kind="subtitles" src="videos/final/demo-notes-en.vtt" srclang="en" label="English demo notes" default>
</video>

[Play the full demo (2:28)](https://upenn-embedded.github.io/ese5190f26-final-project-t04/videos/final/thermopal-final-demo.mp4) · [Touch reaction at 0:38](https://upenn-embedded.github.io/ese5190f26-final-project-t04/videos/final/thermopal-final-demo.mp4#t=38) · [Cooling target at 1:46](https://upenn-embedded.github.io/ese5190f26-final-project-t04/videos/final/thermopal-final-demo.mp4#t=106) · [Heating target at 2:24](https://upenn-embedded.github.io/ese5190f26-final-project-t04/videos/final/thermopal-final-demo.mp4#t=144)

### Assembled Hardware

![Front view showing the plate, buttons, TFT and touch sensor](images/final/front.jpg)

![Top view with the lid open, showing the electronics and wiring](images/final/interior-top.jpg)

| Electronics side | Plate side | Rear view |
| --- | --- | --- |
| ![Electronics side](images/final/electronics-side.jpg) | ![Plate side and vent slots](images/final/plate-side.jpg) | ![Rear view with a cup on the plate](images/final/rear-with-cup.jpg) |

We built the enclosure from laser-cut plywood. The slots beside the plate give the heatsink and fan an air path. Open the lid to reach the controller and connectors.

#### System Architecture

![System block diagram showing signal flow above and power distribution below](images/final/system-architecture.png)

- **Sensing and control.** Two 10 kΩ NTC dividers feed `PC0` (plate) and `PC1` (fin). Each channel is sampled at 200 Hz and filtered with a 1/8-weight exponential average. The firmware computes resistance as `Rpull-up × ADC / (1023 − ADC)` and converts it to temperature using a 3950 K Beta model. The controller uses the plate reading to decide when to drive the TEC. It uses the fin reading for temperature protection and to decide when the fan can stop. Timer2 supplies a 1 ms time base for the 50 ms control loop. The controller stops at the setpoint and resumes when the plate drifts by 0.5 °C in the direction that requires correction. [Temperature control and settings](thermopal_three_button/README.md#controls)
- **TEC and fan.** INA/INB set TEC polarity. Timer1 drives `PB1` at 10 kHz (16 MHz ÷ 1,600). We started at 20% PWM during bring-up and raised the final limit to **80%** for faster cooling. During a run, the firmware ramps duty up by one percentage point every 50 ms. The fused 12 V input supplies the bridge through K1 and powers the fan on a separate branch. Two normally closed thermostats can open the relay coil circuit. On Cancel, the firmware turns off PWM and releases K1 immediately. It allows up to 2 s for the switched rail at `PC2` to discharge before latching a VIN fault. The fan can continue until rail-off is verified and the fin is at or below 40 °C. [H-bridge and protection](thermopal_three_button/README.md#power-and-fault-handling)
- **Display and touch.** The controller writes to a 160 × 128 ST7735 over SPI. A full RGB565 frame needs 40,960 bytes, so the 2 KB MCU draws changed regions from Flash assets a row at a time. The `PB4` touch signal is debounced for 20 ms, and the reaction code distinguishes a tap, repeated taps, and a hold. [Display, touch patterns, and artwork credit](thermopal_three_button/README.md#display)

[Parts list](#7-bill-of-materials-bom) · [Board pin map](thermopal_three_button/README.md#wiring) · [Build instructions](thermopal_three_button/README.md#build-and-program) · [Code by module](thermopal_three_button/README.md#source-and-evidence)

#### Design Calculations

- **Cooling load.** Cooling 150 g of water by 5 °C takes about 3.14 kJ (`0.15 kg × 4,186 J/(kg·°C) × 5 °C`), or 2.61 W over 20 min. The proposal budgeted about 6.5 W of cold-side cooling after allowing for the cup, plate, and heat leaking back in. The heatsink must also reject the TEC's electrical input. [Original thermal estimate](#6-hardware-requirements-specification-hrs)
- **Power.** The adapter rating is 12 V × 6.67 A ≈ 80 W. If the TEC draws 5 A during the on portion of the PWM cycle, at 80% duty it would average about 48 W (`12 V × 5 A × 0.80`). The 5 A value is a sizing assumption. [Adapter datasheet](https://www.meanwell.com/Upload/PDF/Adaptor_EN.pdf#page=4) · [TEC assembly](https://www.adafruit.com/product/1335)

### SRS Validation

| Requirement checked | Test and result |
| --- | --- |
| **SRS-01 · Independent temperature inputs** | Warming the plate probe changed its ADC reading from **511 to 443** while the fin stayed at **520–521**. Warming the fin probe changed its reading from **518 to 431** while the plate stayed at **511–514**. Both probes responded independently. The configured rates are 200 Hz per channel and 20 Hz for control. Calibration and timing jitter need separate measurements. [Bench results](#sprint-review-2) · [Rate settings](app_config.h) |
| **SRS-02 · Reach a heating setpoint** | At the **25 °C** demo setpoint, the plate read **20.4 °C** at 2:04, **25.0 °C** at 2:24, and **25.5 °C** at 2:26. The proposal's **45 °C, 30-minute** hold remains a separate test. [Heating run at 2:04](https://upenn-embedded.github.io/ese5190f26-final-project-t04/videos/final/thermopal-final-demo.mp4#t=124) |
| **SRS-04 · Live status and touch reactions** | In cooling mode, the TFT displayed plate and fin temperatures, setpoint and operating status. Three poses are visible around **0:39, 0:42 and 0:44** while the displayed plate temperature changed from **25.3 to 24.8 °C**. The periodic display interval is set to **100 ms**. End-to-end delay against the **250 ms** target was outside this test. [Touch on the running device at 0:39](https://upenn-embedded.github.io/ese5190f26-final-project-t04/videos/final/thermopal-final-demo.mp4#t=39) · [Fault display on the bench](videos/mvp/low-temperature-shutdown.mp4) |
| **SRS-05 · Button response within 200 ms** | The standalone button test measured **20–23 ms** from the first sampled release to the test-state update, within the **200 ms** target. The final demo shows preset selection, Start, and Cancel before changing modes. [Timing captures](#sprint-review-1) · [Mode change at 1:50](https://upenn-embedded.github.io/ese5190f26-final-project-t04/videos/final/thermopal-final-demo.mp4#t=110) |

### HRS Validation

![Time-stamped frames showing the plate reaching the cooling and heating setpoints](images/final/thermal-demo-readings.jpg)

| Requirement checked | Test and result |
| --- | --- |
| **HRS-01 · Integrated I/O** | Met the I/O requirement in one build. We used **3 input types** (buttons, touch and analog temperature sensing), **2 output functions** (display and bidirectional TEC), and an **SPI** display. [Demo](#final-product-demo) · [Wiring](thermopal_three_button/README.md#wiring) |
| **HRS-02/03 · Cooling and heating** | We read the plate temperature from the final TFT recording. It cooled from **25.4 to 20.0 °C** and heated from **20.4 to 25.0 °C**. The original **150 g water** targets require a liquid probe and a passive-coaster comparison. [Cooling run at 0:37](https://upenn-embedded.github.io/ese5190f26-final-project-t04/videos/final/thermopal-final-demo.mp4#t=37) · [Heating run at 2:04](https://upenn-embedded.github.io/ese5190f26-final-project-t04/videos/final/thermopal-final-demo.mp4#t=124) |
| **HRS-04 · Power branches** | Separate bench tests measured **5.0883 V** at the loaded logic buck, **0.241 A** for the fan branch, and **11.925 V** at K1 with a **200 Ω** load. The measured logic and relay voltages were near their nominal **5 V** and **12 V**. The **6 A** system limit requires a total-current test with the TEC attached. [Meter readings](docs/mvp-bench-integration.md#supporting-bench-checks) |
| **HRS-05 · Independent relay cutoffs** | Opening either thermostat path kept the unloaded relay contacts open (**2 of 2** paths). The firmware threshold is **55 °C**. This verifies the interruption paths at the bench. The installed trip temperatures still need a separate test. [Cutoff test](docs/sprint-2-power-and-protection-evidence.md#results) |

### Conclusion

The biggest debugging lesson came from pressing Cancel. The relay command had already turned off. On the scope, the bridge supply voltage took longer to fall. That explained the VIN fault we saw while stopping. We kept the immediate PWM cutoff and gave the voltage check time to settle.

We ended up with one TEC for both directions and one screen for temperatures and the character. The touch sensor still worked during a cooling run. If we built it again, we would add test points for bridge voltage and TEC current before closing the case. Our next test would compare water temperatures with the same cup and starting conditions on ThermoPal and on a passive coaster.

---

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

[![Original dimensioned packaging study with top, front and right-side views](images/proposal/design-sketches/packaging-study.png)](images/proposal/design-sketches/packaging-study.png)

*Original proposal layout and preliminary dimensions in millimeters. The drawing shows the two-display, two-button concept at that stage.*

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

## Sprint Review #1

### Last week's progress

The TFT prototype showed HEATING, HOLD and FAULT with scripted temperatures of 38, 55 and 75 °C. This covers the display content in SRS-04. [Test code](https://github.com/upenn-embedded/ese5190f26-final-project-t04/blob/ae4a42a8543aa2614f347155770d50bcfafd8471/testLCD.c) · [Demo video](https://github.com/upenn-embedded/ese5190f26-final-project-t04/blob/main/videos/sprint-1/lcd-demo.mp4)

![HEATING, HOLD and FAULT on the TFT using simulated temperatures](images/sprint-1/display-states.png)

We measured from the first sampled release to the test-state update using a 1 ms Timer1 tick and 20 ms debounce. All recorded responses were within the 200 ms SRS-05 target. [Button test code](https://github.com/upenn-embedded/ese5190f26-final-project-t04/blob/a7461d412de17e57ad81ec718f699ebe1985e59c/button_test.c)

| Button 1: 20-21 ms | Button 2: 20-23 ms | Button 3: 20 ms shown |
| --- | --- | --- |
| ![Button 1 UART release-response log](images/sprint-1/buttons/Button1.png) | ![Button 2 UART release-response log](images/sprint-1/buttons/Button2.png) | ![Button 3 UART release-response log](images/sprint-1/buttons/Button3.png) |

After the presentation, we defined the passive baseline as the same cup on an insulating coaster and grouped reused parts in the BOM. Updated power estimates set an initial 50% TEC duty ceiling and added a separate 5 V voice rail. [Sprint 1 power plan](https://github.com/upenn-embedded/ese5190f26-final-project-t04/blob/cb5be3d7f6210b8deef5ed38e3b6796e1748dd5b/images/proposal/diagrams/system-block-diagram.png)

### Current state of project

The TFT and buttons work in separate kit tests. Parts delivery moved sensor and power integration to Sprint 2. The updated BOM totals USD 173.08 with voice. The adapter loan or additional USD 23.08, audio supplier and auxiliary firmware approval are pending.

### Next week's plan

| Task | Lead (Proposal roles) | Estimate | Done when |
| --- | --- | --- | --- |
| Time TFT updates with the MCU timer and check the pin map. | C | 2 h | Timer-based UART logs record repeated display-update durations against 250 ms. PD7 is freed for the planned driver diagnostic input before integration. |
| Merge buttons and display; test MODE/SET and fault logic. | B | 4 h | One program handles the controls during display updates, with response-time records and long-press/reversal tests using simulated sensor values. |
| Collect parts and bring up ADC temperature sensing. | A | 4 h | Parts and missing items are recorded; readings are checked with known resistances, then against a reference probe when NTCs are available. |
| Check the power path after the driver/protection parts arrive. | A, B | 4 h each | Dummy-load tests verify polarity, PWM and cutoffs. If these pass, record rail voltage/current and plate/fin temperatures during a short, low-duty TEC trial. |
| Resolve the voice approach and start a fit mock-up. | C | 3 h | Staff's decision is recorded. If approved and available, the audio board gets a power/mic/speaker check; a mock-up checks component clearances. |

If thermal parts are still delayed, we will use lab parts for ADC and dummy-load PWM tests. Closed-loop thermal trials depend on passing the sensing and power-path checks.

## Sprint Review #2

### Last week's progress

We tested the two thermistor inputs and the 12 V protection circuit before connecting the TEC.

**Temperature sensing.** Warming the PLATE thermistor dropped PC0 from **511 to 443 counts** while FIN stayed near **520–521**. Warming FIN dropped PC1 from **518 to 431** while PLATE stayed near **511–514**. A separate run indicated about **24 °C** at room temperature. [Wiring photo](https://github.com/upenn-embedded/ese5190f26-final-project-t04/blob/main/images/sprint-2/0941e4d94cbf6b86d986ec0cf88650e4.jpg) · [Divider wiring](tests/board_smoke/README.md#wiring) · [Raw ADC test code](https://github.com/upenn-embedded/ese5190f26-final-project-t04/blob/3074a2e3e12c0ae66c1fd4f017cd95316f15725a/temperature_test_main.c) · [Additional UART captures](docs/README.md#sprint-2-uart-captures)

| PLATE sensor warmed | FIN sensor warmed |
| --- | --- |
| ![PLATE ADC drops from 511 to 443 counts](images/sprint-2/3438779105299540ca46ee5f2c60311f.png) | ![FIN ADC drops from 518 to 431 counts](images/sprint-2/cd709ee09126b348326aa1bd95fb502f.png) |

**Firmware.** We added NTC processing, periodic UART logs and fault latching. The standalone safety test keeps TEC drive disabled. [Safety and TEC test programs](https://github.com/upenn-embedded/ese5190f26-final-project-t04/commit/638df58dabce14701b3ea735722055635ad13456)

```c
/* Update temperature measurements */
temperature_update_50ms();

/* Evaluate safety conditions */
safety_update(current_mode);
```

[Original code in main.c](https://github.com/upenn-embedded/ese5190f26-final-project-t04/blob/8151ed8b44cd483cfb3f4a2eaacaa029492861c0/main.c#L269-L279)

**Power and protection.** At Station 3, we measured **12.010 V** at the fused bus and about **5 V** at the unloaded buck. Reseating the MOSFET reduced the relay-coil reading at a 0 V command from **9.220 V** to **0.37 mV**. A **0 → 5 → 0 V** command then opened, closed and reopened the contacts. Opening either thermostat path kept the unloaded contacts open. [Bench notes](docs/sprint-2-power-and-protection-evidence.md)

![Relay protection bench schematic with two normally closed thermostats, MOSFET driver and isolated contact measurement](images/sprint-2/power-and-protection/relay-bench-test.png)

*Relay bench test.* TH1 and TH2 are normally closed thermostats, and D1 is the flyback diode. The meter measured continuity across the isolated K1 contact without a load.

| Relay wiring at Station 3 | Fan branch before power-on |
| --- | --- |
| [![Relay bench wiring close-up](images/sprint-2/power-and-protection/relay-wiring-crop.jpg)](https://github.com/upenn-embedded/ese5190f26-final-project-t04/blob/main/images/sprint-2/power-and-protection/06-relay-wiring-closeup.jpg) | [![Fan branch before power-on](images/sprint-2/power-and-protection/fan-wiring-crop.jpg)](https://github.com/upenn-embedded/ese5190f26-final-project-t04/blob/main/images/sprint-2/power-and-protection/07-fan-wiring-before-test.jpg) |

**Fan trial.** The fan spun at **4–5 V** with the supply in current limit at about **0.101 A**. [Bench video](https://github.com/upenn-embedded/ese5190f26-final-project-t04/blob/main/images/sprint-2/power-and-protection/12-fan-spin-up-bench-trial.mp4)

![Fan trial preview showing the fan assembly followed by the bench power supply](images/sprint-2/power-and-protection/fan-trial-preview.gif)

| Fused bus · 12.010 V DC | Fan trial · supply in current limit |
| --- | --- |
| [![Fused-bus meter reading of 12.010 V](images/sprint-2/power-and-protection/fused-bus-display-crop.jpg)](https://github.com/upenn-embedded/ese5190f26-final-project-t04/blob/main/images/sprint-2/power-and-protection/02-fused-bus-12p010v.jpg) | [![Fan trial supply display in current limit at about 0.101 A](images/sprint-2/power-and-protection/fan-current-limit-display-crop.jpg)](https://github.com/upenn-embedded/ese5190f26-final-project-t04/blob/main/images/sprint-2/power-and-protection/05-fan-trial-supply-in-current-limit.jpg) |

**Voice power budget.** In response to Sprint 1 feedback, we estimated **3.75 W** for the amplifier to deliver 3 W at 80% efficiency. Reserving the full 5.25 V / 3 A buck at 75% efficiency gives **21 W** from the 12 V input. Adding **40.95 W** for the TEC and **10 W** for other loads gives **71.95 W** against the 80 W adapter. We will measure the audio rail at idle, Wi-Fi connection and playback. [Audio board](https://docs.waveshare.com/ESP32-S3-AUDIO-Board) · [Buck](https://www.adafruit.com/product/1385)

### Current state of project

The NTC inputs and relay protection are ready for integration. The controller still runs from USB. The next checks are loaded buck regulation and the H-bridge on a dummy load.

| Requirement | Result this sprint | Remaining check |
| --- | --- | --- |
| SRS-01 · temperature sampling | Both ADC channels respond independently. | Measure timing variation under load against 10% and check calibration against ±1 °C. |
| HRS-05 · independent thermal cutoffs | Either open thermostat path prevented the unloaded relay from closing. | Measure live cutoff and actual power removal under load. Verify the 55 °C software cutoff, each thermostat at 60 ± 5 °C, and post-trip peak below 75 °C. |

### Next week's plan

**Nov 20 · Sprint Review #2.** Review the hardware, measurements and parts needed for integration.

**Nov 21–24 · MVP preparation.** Prepare the power stage, USB-powered control board and sensor assembly in parallel. Combine the builds after the dummy-load cutoff and firmware safe states pass. Reserve Nov 24 for troubleshooting and rehearsal. The estimates below include about two hours per person for that block.

| Task | Lead (Proposal roles) | Estimate | Done when |
| --- | --- | --- | --- |
| Protected power and thermal bring-up | A | 8–10 h | Confirm the H-bridge and rated dummy load. Record the fan at 12 V, loaded buck output and actual load cutoff through each thermostat path. When the voice board is available, log the audio branch voltage and current during playback. After the protection checks pass, run a dry, low-power warming and hold trial with the mounted fan and sensors. |
| Firmware integration and fault response | B | 8–10 h | One student build runs both NTC channels, all three buttons and both TFTs. Record reset to OFF, UI timing and fault response on the dummy load. Save the build ID and raw logs. Bring up the audio UART only if the module and firmware approval are in place. |
| Sensors, mechanical fit and demo evidence | C | 6–8 h | Check both NTCs against a reference and confirm the assembled displays and controls. Fit the tray, heatsink and fan securely. Update the MVP block diagram and collect wiring photos and measurements for the demo. |

**Wed Nov 25 · MVP demo.** Bring the integrated bench setup and HRS/SRS evidence. [Demo and results](#mvp-demo)

## MVP Demo

### Demo setup

One ATmega328PB Xplained Mini integrates the buttons, thermistors, SPI TFT, fan and TEC relay. The E3631A supplies **12 V** to the buck, fan and K1 coil, and **3.00 V at a 1.00 A limit** to the fixed-polarity TEC branch. [Bench schematic](images/mvp/bench-wiring.svg) · [Test notes](docs/mvp-bench-integration.md) · [Build and pin map](thermopal_three_button/README.md)

![MVP system block diagram showing the inputs, ATmega328PB and the three outputs](images/mvp/system-block-diagram.png)

![Integrated TFT during cooling, with live readings on the left and Naiwa on the right](images/mvp/tft-cooling-running.jpg)

### Design changes since the proposal

- **Display and pins.** We combined the proposed face and status displays on one SPI TFT. That freed PC5, previously reserved for the second TFT’s chip select, for the fan MOSFET. PC4 handles START/CANCEL. [Display change](https://github.com/upenn-embedded/ese5190f26-final-project-t04/commit/1ec7a4f87093e31e44161745a0c78aed3c792805) · [MVP pin map](thermopal_three_button/README.md)
- **Controls and enclosure.** In standby, MODE and SET change the mode or target and trigger a short Naiwa animation. We will check enclosure fit and button placement around the single screen and consider more interactions through the same buttons. [Animation logic](https://github.com/upenn-embedded/ese5190f26-final-project-t04/blob/8aa5a0142d64640012aab817e5e31e4649cab250/thermopal_three_button/lcd.c#L239-L268) · [Proposal sketches](#4-design-sketches)

### Integrated firmware

The main loop schedules thermistor sampling at **5 ms** and temperature updates at **50 ms**. On START, the firmware checks the sensors and confirms K1 is off before starting the fan and closing K1. The display driver redraws changed regions. [Integrated application](https://github.com/upenn-embedded/ese5190f26-final-project-t04/commit/ace7a0a9c789936e521b9a55bf5fe17e09fc1af4) · [ADC and safety code](https://github.com/upenn-embedded/ese5190f26-final-project-t04/commit/8151ed8b44cd483cfb3f4a2eaacaa029492861c0) · [Main loop](https://github.com/upenn-embedded/ese5190f26-final-project-t04/blob/8aa5a0142d64640012aab817e5e31e4649cab250/thermopal_three_button/main.c#L259-L315) · [TFT refresh](https://github.com/upenn-embedded/ese5190f26-final-project-t04/blob/8aa5a0142d64640012aab817e5e31e4649cab250/thermopal_three_button/lcd.c#L324-L352)

The SPI driver writes a byte directly to the AVR register and waits for the transfer to complete.

```c
static void spi_write(uint8_t value)
{
    SPDR0 = value;
    while (!(SPSR0 & _BV(SPIF))) {
    }
    (void)SPDR0;
}
```

[Source](https://github.com/upenn-embedded/ese5190f26-final-project-t04/blob/8aa5a0142d64640012aab817e5e31e4649cab250/thermopal_three_button/lcd.c#L81-L87)

Both modes reach the target when the signed temperature error is zero or negative.

```c
const int16_t error = settings->mode == MODE_HEATING ?
    settings->target_centi - plate_centi : plate_centi - settings->target_centi;
control->target_reached = error <= 0;
```

[Source](https://github.com/upenn-embedded/ese5190f26-final-project-t04/blob/8aa5a0142d64640012aab817e5e31e4649cab250/thermopal_three_button/temp_control.c#L5-L16)

### Demonstration and recorded results

The integrated bench demonstrates one wired TEC polarity at a time. Heating and cooling share the button controls, temperature readings, display and relay cutoff. On this bench, changing direction requires swapping the TEC leads with the supply outputs off.

The recorded cooling run reached **20.0 °C**. At the setpoint the bench firmware opened K1 and showed `BRIDGE FAULT`. The TEC supply then read **0.001 A**. [Setpoint stop in firmware](https://github.com/upenn-embedded/ese5190f26-final-project-t04/blob/8aa5a0142d64640012aab817e5e31e4649cab250/thermopal_three_button/main.c#L57-L73)

[![Recorded 20 °C run showing the TFT and post-stop current](images/mvp/cooling-and-cutoff-preview.jpg)](https://github.com/upenn-embedded/ese5190f26-final-project-t04/blob/main/videos/mvp/cooling-and-cutoff.mp4)

[Watch the 20 °C run · 0:17](https://github.com/upenn-embedded/ese5190f26-final-project-t04/blob/main/videos/mvp/cooling-and-cutoff.mp4) · [Download](https://github.com/upenn-embedded/ese5190f26-final-project-t04/raw/refs/heads/main/videos/mvp/cooling-and-cutoff.mp4)

### Requirement checks

**Demonstrated on the MVP bench**

- **HRS-01 · integrated I/O.** The integrated cooling run exercises both analog inputs, the button controls, SPI TFT and relay-switched TEC on one controller. [Bench schematic](images/mvp/bench-wiring.svg) · [Pin map](thermopal_three_button/README.md)

**Partially verified**

- **SRS-01 · temperature sensing.** Sprint 2 verified independent ADC response. Sampling jitter under load and ±1 °C calibration remain open. [Sprint 2 evidence](#sprint-review-2)
- **SRS-04/05 · display and controls.** Sprint 1 showed scripted display states and **20–23 ms** standalone button release response. MVP adds live readings and fault text. Display latency, integrated button timing, fault reset and reversal remain open. The current MODE action uses a debounced press. The proposal specified release. [Sprint 1 evidence](#sprint-review-1) · [Integrated button code](https://github.com/upenn-embedded/ese5190f26-final-project-t04/blob/8aa5a0142d64640012aab817e5e31e4649cab250/thermopal_three_button/buttons.c#L19-L30)
- **HRS-04/05/07 and SRS-03 · power and protection.** Separate bench checks measured **0.241 A** for the fan, **5.0883 V** from the loaded logic buck and **11.925 V** at K1 into **200 Ω**. Opening either thermostat path kept the unloaded contact open. The cooling runs show power removal. Adapter startup and PWM current, thermostat trip temperatures, the 100 ms fault-response limit and condensation remain open. [Instrument readings](images/mvp/branch-power-readings.jpg) · [Relay schematic and bench tests](docs/sprint-2-power-and-protection-evidence.md)

**Open system validation**

- **HRS-02/03 and SRS-02 · drink temperature and hold.** Separate low-power tests with manual polarity reversal moved the plate **22.9 → 22.7 °C** in cooling and **22.2 → 23.5 °C** in heating. Water trials, automatic reversal and the 30-minute hold remain open. [Manual polarity tests](docs/mvp-bench-integration.md#supporting-bench-checks)
- **HRS-06/08 and SRS-06/07.** Enclosure and load testing, the 30-minute standalone UART trial and validation of the proposed optional voice feature remain open.

**Additional shutdown test.** With a **15 °C** target, the plate cooled from **19.9 °C** to **17.9 °C** over **1 min 51 s** of source footage. The TFT displayed `VIN FAULT` and the TEC supply channel read **0.001 A** after shutdown. The order of the cold and VIN fault flags remains open. [Video · 1:07](https://github.com/upenn-embedded/ese5190f26-final-project-t04/blob/main/videos/mvp/low-temperature-shutdown.mp4) · [Original timestamps and readings](docs/mvp-bench-integration.md#test-2--shutdown-near-the-cold-limit)

### Remaining work and review question

The next integration risk is running the TEC from the H-bridge and 12 V adapter. We will check both polarities, PWM and OFF on a 200 Ω dummy load, then measure the 12 V rail and TEC current with the actual load before testing hold.

We will ask the teaching team how much bidirectional testing is expected before the H-bridge arrives.
