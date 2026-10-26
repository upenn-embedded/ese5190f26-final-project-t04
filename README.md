# Final Project

**Team Number:** 4

**Team Name:** B0_0T

| Team Member Name | Email Address |
| --- | --- |
| Yiran Zhu | yiranzhu@engineering.upenn.edu |
| Qianya Gao | qianyag@engineering.upenn.edu |
| Yuchen He | heyuchen@engineering.upenn.edu |

**GitHub Repository URL:** https://github.com/upenn-embedded/ese5190f26-final-project-t04

## Final Project Proposal

### 1. Abstract

ThermoPal is a temperature-controlled cup coaster with an expressive desktop-companion enclosure. An ATmega328PB reads two analog temperature sensors and controls a reversible thermoelectric module, while two small displays show an animated face and operating information. We will prioritize dependable warming and holding, then test whether the same hardware shortens the wait for a hot drink to cool. Below-ambient cooling is a later stretch test. The project combines analog signal conditioning, timer-driven feedback and interrupt-based interaction in one working device. An optional Wi-Fi voice companion will let a user speak to the device and hear short replies without a connected computer. This extension follows successful thermal integration and requires approval of the auxiliary module and software.

### 2. Motivation

A drink often goes cold while we study, and a simple warmer gives little indication of what is happening at the cup. We want a device that keeps a small drink warm, makes its operating state easy to understand and feels at home on a study desk. An animated face provides personality; the separate temperature display keeps the practical information visible.

The engineering challenge is getting heat through a real cup bottom while controlling temperature, rejecting waste heat and keeping liquid away from electronics. We will use a selected single-wall metal cup and regulate the plate. Drink temperature will be measured separately during testing, so the display will explicitly say PLATE.

#### Choice of thermal architecture

| Approach | What it offers | Main tradeoff | Decision |
| --- | --- | --- | --- |
| Reversible TEC with assembled sink and fan | Heating and assisted drink cooldown from one actuator | High power demand, heat rejection and uncertain cup contact | Selected for the first prototype |
| TEC heating with fan-assisted cooldown | Reuses the same hardware if cooling proves weak | Can shorten cooldown only toward ambient; benefit needs testing | First fallback |
| Separate heater or custom cup jacket | Efficient heating or better thermal contact | Another actuator or more fabrication and integration | Reserve for a necessary redesign |

The assembled TEC preserves the cooling idea without a custom thermal stack, but its nominal rating cannot predict heat transfer through a removable cup. We will test cup-bottom flatness, contact and liquid response before finalizing the shell. If cooling is ineffective or unsafe, we will keep qualified warming and evaluate fan-assisted cooldown. If the fan adds little benefit, we will omit that mode. Our core delivery is an integrated warming/holding device with local controls, temperature indication, simple expressions and verified fault shutdown. Useful hot-drink cooldown remains the next priority; voice interaction and cosmetic detail follow successful thermal integration. We will bring measured limitations to our Account Manager during sprints and agree any revised requirements before final validation.

### 3. System Block Diagram

![Subsystems, communication interfaces and power domains](images/proposal/diagrams/system-block-diagram.png)

A fused 12 V, 6.67 A supply feeds three core branches: the fixed-polarity fan, a 5 V logic buck and a normally open relay supplying the Pololu 1451 H-bridge. The bridge reverses the TEC only; the fan always retains its original polarity. Two NC thermostats, mounted on opposite thermal interfaces, interrupt the relay coil independently of the MCU. Fan and logic remain powered after a thermal cutoff. The optional voice branch has its own protected 5 V regulator; the main diagram also shows its UART level shifter, shared MODE/TALK control and Wi-Fi connection to cloud speech and LLM services.

Two 10 kohm, B3950 NTCs feed ADC channels through student-built dividers and RC filters. MODE and SET buttons provide local input. An issued Adafruit 358 color TFT uses SPI for the face, while one Adafruit 326 I2C OLED shows temperature and mode. UART through the board's USB debugger carries development logs. The optional voice module would use a level-shifted UART connection instead, with the debugger transmitter disconnected to avoid two transmitters driving one input. High-current wiring returns directly to the power distribution point, away from sensor returns. A documented source selector separates external 5 V from USB power; 12 V never connects to MCU VIN.

#### Analog inputs and hardware cutoff

![NTC conditioning, protected power branches, thermal cutoff and driver feedback](images/proposal/diagrams/circuit-plan.png)

Each NTC input uses a 10 kohm reference and a 1 kohm / 1 uF ADC filter, giving an approximate 26.5 Hz cutoff near 25 C. A 100 kohm / 33 kohm divider monitors switched bridge supply voltage, producing about 2.98 V for a 12 V supply; ADC settling will be checked after channel changes.

#### Control and course concepts

We will begin with safe power-step experiments to estimate thermal gain, delay and settling time. The initial design uses a simple PI controller with bounded output and anti-windup, preventing accumulated error from causing a large overshoot after saturation or a mode change. If measured response favors simpler hysteresis control, we will retain it provided the agreed regulation criteria are met. Heating and cooling will have separate tuning if needed. A calibrated external probe will distinguish controller error from sensor error.

| Topic | How we will apply it | What we will measure |
| --- | --- | --- |
| Timers and PWM | Hardware PWM and a periodic control schedule | PWM frequency, control jitter, settling and overshoot |
| Interrupts | ADC acquisition, button events and UART reception with short handlers | Response latency under display updates and serial traffic |
| Filtering and signal conditioning | Ratiometric NTC divider, analog RC and digital low-pass filter | Raw versus filtered noise, calibration error and added delay |

SPI and I2C displays satisfy the serial-peripheral requirement separately from these three topics. The NTCs and buttons provide multiple inputs, including analog inputs; the TEC and displays provide distinct outputs. We will write the MCU firmware ourselves in bare-metal, register-level C, without AI-generated firmware. Each team member will understand the firmware architecture and implementation.

OFF, HEAT and latched FAULT organize core operation, with COOL enabled only after qualification; READY is an indication within an active mode. A short MODE press selects available modes on release, and SET selects among qualified presets; one warm preset is sufficient for the initial implementation. A blocked reversal shows WAIT while drive stays off. COOL regulates a qualified plate setpoint; the liquid endpoint used in testing is not measured by the product. The user selects when to return to holding mode. Holding SET for two seconds clears a fault only after its cause is removed and returns to OFF; it does not restart heating. The controller will switch off before reversal, clear accumulated control error and require a deliberate restart after faults. Pull-downs keep drive off during reset. A watchdog, serviced only after normal control work completes, will recover a stalled main loop to OFF. Bridge-supply voltage feedback and driver diagnostics help detect a cutoff or driver failure.

A full color frame needs 40,960 bytes, exceeding the MCU's 2 KB SRAM. We will draw simple eyes and mouth into the TFT controller using small transfers and one shared 128-byte scratch buffer. Initial settings are about 5-8 Hz for expressions and 20 Hz for control. We will adjust these rates and the scratch-buffer size to measured timing and SRAM margin, keeping display work bounded and subordinate to control.

#### Companion interaction

The face will use simple eye and mouth changes to distinguish idle, warming, ready and fault, plus cooling if retained. Animation detail can be reduced without losing state indication. Printed green eye rims surround the central display apertures; a yellow mask conceals the rectangular TFT. The status screen will always show PLATE temperature, mode and target. MODE and SET work without a computer.

As an optional extension, ThermoPal will support push-to-talk conversation over Wi-Fi without a connected computer. Hold MODE for about one second, wait for the listening indication, speak while holding, then release to end recording and hear the reply. Short presses still select modes on release; a long press never also changes mode. Releasing before the module is ready cancels the pending turn, so delayed connection cannot start recording after release. While connecting or replying, further long presses are ignored until a fresh press after idle. Voice states use a separate status line while PLATE temperature, thermal mode and faults remain visible.

The MCU sends distinct START, STOP and CANCEL requests with a turn identifier; the audio module acknowledges its actual state and rejects stale requests. Each turn needs a maximum recording duration and a lost-link timeout. Module reset, link loss or a thermal fault cancels capture; no new turn starts automatically. Audio stays on the ESP32, with only short control/status messages crossing the UART. Replies may request predefined facial expressions or read plate status, never change temperature or clear faults. We will add voice after core validation, subject to instructor approval of the auxiliary firmware and supplier.
![Optional voice power and communication connections](images/proposal/diagrams/voice-interface.png)

The proposed audio module is the Waveshare ESP32-S3-AUDIO-Board-EN (SKU 32185), with an integrated microphone and speaker. The existing MODE button stays wired to the ATmega; the approved audio firmware must implement the START/STOP/CANCEL protocol. This is an adaptation task, not a stock UART feature. The initial pin plan uses GPIO9 as audio RX and GPIO8 as TX on the exposed header, with the audio board's LCD interface disabled and unconnected; the supplied board revision must match before wiring. Two additional WAGO connectors extend the 12 V and ground distribution. A separate Adafruit 1385 regulator supplies 5 V from the fused 12 V rail through an RXEF110 PTC. An Adafruit 1875 level shifter connects its 3.3 V UART to the ATmega's 5 V UART. Use short point-to-point UART wiring without data-line pull-ups or pull-downs; disable MCU internal pulls. The audio board's 3.3 V rail supplies the shifter A side and OE, while MCU 5 V supplies B. Local state and fault indications take priority. The debugger transmitter is disconnected when this link is in use. Audio power is isolated from USB power during programming. The complete device, including audio, must meet the 6 A continuous input limit; startup and Wi-Fi peaks will also be checked against the supply rating. Voice validation will cover fan noise, release during connection, missing STOP messages, response latency and network loss. Connection and timeout handling must not block temperature sampling or control.

### 4. Design Sketches

![Milky Frog-inspired companion embracing a coordinated thermal pod](images/proposal/design-sketches/naiwa-product-concept.png)

The appearance concept pairs a seated yellow Milky Frog-inspired character with a cream thermal pod. Brown feet, green eye rims and a matching cream belly tie the two shells together. A concealed chassis and wiring path make them one serviceable device; colors and cosmetic contours remain adjustable. The two controls remain on the thermal pod: MODE, with a smaller HOLD: TALK label when voice is fitted, and SET. The character has a smooth exterior with no exposed control button.

**Preliminary appearance concept.** The appearance rendering and three-view layout use the same two-button arrangement; TALK shares the MODE key. The rendered cup and facial features are illustrative. In the prototype, both hands attach to the cool pod wall at least 18 mm below the disc underside; the far hand will sit lower than shown in the rendering. The existing TFT also requires closer pupil spacing than the rendering shows. The layout below defines the preliminary component dimensions and space allocations.

![Dimensioned component and cup allocations](images/proposal/design-sketches/packaging-study.png)

The working envelope is about 290 x 190 x 185 mm, excluding cup and external adapter. The 170 mm pod contains the 94 x 94 x 78 mm thermal-core allowance beneath a 150 mm diameter, 3 mm aluminum disc. This readily sourced plate leaves about 35 mm around the selected cup on each side; it favors simple perimeter supports over minimum size. A smaller plate is a later refinement only if compatible stock and the load path are verified. Nominal plate height is 111 mm: 12 mm feet, 3 mm floor, 15 mm intake, 78 mm core and 3 mm disc. Four perimeter posts carry cup load around the TEC; support height will be shimmed without loading its ceramic.

The selected cup's seller dimensions are approximately 79 mm wide x 85 mm high; the 110 mm diameter x 110 mm high dashed outline is a larger clearance reserve, not that cup's actual size. The corresponding cup rim is about 196 mm above the desk. The offset face remains visible beside it. Cup-bottom flatness, handle sweep and liquid response require actual-part checks; geometric clearance does not establish thermal compatibility with other cups.

The three views use the same scale and show the core thermal device, including the character's electronics space. In the right-side view, dashed lines show the pod and cup behind the character. The optional voice assembly is not yet placed inside this layout. The dry compartment inside the character reserves 55 W x 25 D x 95 H mm for a vertical MCU installation and 70 W x 25 D x 55 H mm for the bridge/relay layer, with separate power-distribution and connector space. The face TFT board is 56 x 34 x 6.5 mm; the status OLED board is 29.2 x 26.7 x 6.2 mm. The OLED, two buttons and inlet remain accessible. A full-size mock-up will verify board headers, wire bends, cover access and the curved shells before final CAD. The assembly check will also establish the thermostat clamps, plate retention, mating fasteners and terminal insulation; thermal compound alone does not retain parts. The current screw line will be revised to match the verified joint stack before ordering.

The optional audio assembly needs an initial 65 x 65 x 55 mm space allowance, based on its approximately 58 mm diameter and 49 mm assembled height. TALK reuses the existing MODE switch, so no additional switch or body-mounted actuator is required. Board orientation and microphone/speaker openings will be settled in the fit mock-up. The core layout shown above excludes this optional assembly; the enclosure can grow locally if needed, while keeping the same character and thermal pod concept.

The mask keeps printed green eye rims outside the screen, while pupils, eyelids and mouth use its approximately 35 x 28 mm active area. A removable mask and PCB cradle locate the TFT without pressing its glass. A small face coupon will establish opening sizes, alignment, viewing angle, color matching and clip retention before the full shell is printed. If the coupon gives a poor viewing result, we will revise the mask or consider two face panels after checking space, MCU pins and cost; the current BOM retains one face TFT and one status OLED.

The thermal pod retains a clear intake/exhaust path and liquid separation from electronics. Arms stay below the metal disc and do not cover exhaust slots. Cosmetic face and access panels will use releasable clips where practical; cup support and thermal retention remain independent. No LED strip is included in the current BOM. HEAT/COOL and faults remain readable on the status display.

Fabrication uses lab FDM printing, staff-supervised disc drilling/deburring and ordinary soldering. PETG is proposed near the thermal bay; PLA is limited to cool cosmetic surfaces. About 0.5 kg total filament is a resource estimate including trials and reprints. Final colors, material split and mass follow lab stock, thermal tests and slicing. The 170 mm pod and separate character shell fit the 250 x 210 mm bed individually; larger chassis pieces can be split. Cosmetic detail will be simplified if it delays reliable operation.

### 5. Software Requirements Specification (SRS)

**5.1 Definitions, Abbreviations**

MCU: microcontroller. ADC: analog-to-digital converter. PWM: pulse-width modulation. PI: proportional-integral feedback. I2C: two-wire serial bus. SPI: synchronous serial peripheral interface. UART: asynchronous serial link. SRAM: working memory. FAULT: a latched shutdown requiring deliberate restart.

**5.2 Functionality**

“Shall” identifies required functionality and safety behavior; “should” identifies a performance goal. Numerical performance goals below are starting points for characterization, not measured results. We will retain testable acceptance criteria: any change to a target, tolerance or supported mode will be reviewed with our Account Manager during sprints, recorded with its rationale and set before final validation. A missed target will be reported, not silently redefined.

| ID | Description |
| --- | --- |
| SRS-01 | The firmware shall acquire both NTCs and schedule filtered feedback periodically. Initial settings are 200 Hz per channel and 20 Hz control; interval variation should stay <=10%, and calibrated error should be <=1 C across the retained operating range. **Validation:** Compare reference temperatures, raw/filtered noise, lag and timing under display/UART load. |
| SRS-02 | The firmware shall regulate at least one qualified warm-plate setpoint using bounded feedback. Initial performance goal: it should hold 45 C +/-2 C for 30 min after settling, with <=3 C overshoot. **Validation:** Log an independent plate reference, settling and cup-placement disturbance against the agreed target and band. Additional presets, including 50 C, require separate qualification. |
| SRS-03 | Reset and watchdog recovery shall leave TEC off. Detected sensor open/short, overtemperature, driver fault or unexpected bridge-supply loss shall disable PWM/RUN within 100 ms and latch FAULT. **Validation:** Inject electrical faults on dummy loads before thermal tests. Measure detection-to-command delay and actual drive removal separately. Test a stalled main loop. |
| SRS-04 | The displays shall show PLATE temperature, mode, target and faults, with distinguishable expressions for the retained states. Status updates should occur within 250 ms; animation count and rate may be reduced to preserve control timing. **Validation:** Inspect all states with cup installed. Check bounded SPI/I2C transfers, shared buffer and stack/SRAM margin. |
| SRS-05 | Short MODE presses shall respond within 200 ms of release; SET shall respond within 200 ms of a recognized press. The optional TALK long press shall not also change modes. If cooling is retained, reversal shall first disable drive, clear any accumulated control error and wait for qualified interface temperatures. The initial interlock is >=1 s with both interfaces at 18-40 C; tests may require a longer pause or narrower range. **Validation:** Exercise controls during regulation and qualify the pause, temperature range and polarity sequence. |
| SRS-06 | Local operation shall run 30 min without a PC. UART shall report both temperatures, mode and commanded duty at >=1 Hz, to the debugger during core testing or to the audio module when fitted; these share the same UART and are not simultaneous connections. **Validation:** Disconnect/reconnect USB; verify external-5 V selection, isolation from USB power and continuous local control. |
| SRS-07 | If approved and implemented, button-triggered voice conversation shall work without a connected computer after Wi-Fi setup. The auxiliary module shall request only predefined expressions and read-only status; it shall not issue thermal-control or fault-reset commands. **Validation:** Check one recording per long press, release-to-stop, cancellation before ready, timeout after a lost STOP, and no mode change when voice is unavailable. Test spoken replies with the fan running, a status question, malformed serial messages and network/module loss. Record response latency and failures; verify local control and fault indication remain independent. |

### 6. Hardware Requirements Specification (HRS)

**6.1 Definitions, Abbreviations**

TEC: thermoelectric module. NTC: negative-temperature-coefficient thermistor. RC: resistor-capacitor filter. NC/NO: normally closed/open contact. RH: relative humidity. PETG and PLA: FDM printing plastics. Thermal limits refer to measured interfaces; PLATE is not a direct liquid-temperature measurement.

**6.2 Functionality**

| ID | Description |
| --- | --- |
| HRS-01 | Integrate >=2 inputs, an analog ADC input, >=2 outputs and an I2C/SPI peripheral in one device. **Validation:** Demonstrate NTCs, buttons, TEC, SPI face and I2C status operating together under one ATmega firmware image. |
| HRS-02 | Assisted cooldown should shorten the time for a hot drink to reach a selected test temperature. Initial benchmark: 150 g water from 60 to 45 C at 24-25 C ambient, with a goal of >=20% less time than the same cup cooling naturally on an insulating coaster. These are test conditions, not a guaranteed drinking temperature or validated product rating. **Validation:** Compare natural cooling, fan-only and TEC-plus-fan runs with an independent immersed probe. Retain TEC cooling only if it improves on fan-only beyond trial variability and measurement uncertainty. If not, qualify useful fan cooldown or revise the scope with the Account Manager. Below-ambient cooling is a stretch test. |
| HRS-03 | The device shall provide a measurable warming/holding benefit over an unpowered control using the selected cup. Initial goals: it should warm 150 g water from 25 to 35 C in 20 min and, with a lid, hold water starting at 45 C above 40 C and >=3 C above control after 30 min. **Validation:** Repeat matched trials, measure liquid separately and verify the benefit exceeds measurement uncertainty. Review supported volume, duration and targets after characterization. |
| HRS-04 | Continuous input shall stay <=6.0 A on the 6.67 A supply. TEC paths shall use rated terminals and 18 AWG wire. **Validation:** Measure startup/DC/PWM current, voltage drop and connector/driver temperatures. Keep high current off breadboards. |
| HRS-05 | Either thermostat shall independently open the relay coil circuit. Software shall stop at indicated 55 C on either interface; post-trip peak shall remain <75 C. **Validation:** Test both cutoffs separately, then measure mounting lag and actual drive removal against the TEC's 80 C ceiling. |
| HRS-06 | Support 1 kg without tipping or permanent deformation. Accessible enclosure surfaces shall stay <45 C and PLA panels <40 C. **Validation:** Proof-load and test button-force stability. Map temperatures and check support creep during each retained thermal mode. |
| HRS-07 | Keep liquid out of electronics within an initial 20-25 C, RH <=50% operating envelope. Stop drive at an indicated cold-interface temperature of 18 C. **Validation:** Measure RH and cold-surface gradients. Inspect both polarities and drip paths for 30 min; stop testing if moisture appears. |
| HRS-08 | Integrate thermal hardware, controls and expressive displays in a serviceable desktop enclosure. Final dimensions and styling shall follow fit, wiring and airflow tests. **Validation:** Check actual parts, cup removal, visibility, airflow, connector retention and cover access before final printing. |

#### Thermal feasibility and operating limits

The useful cooling question is how much sooner a hot drink reaches a chosen temperature. Cooling 150 g water from 60 to 45 C removes about 9.4 kJ; an assumed 50 g steel cup adds about 0.38 kJ. Water alone requires average removal of about 16 W over 10 min or 10.5 W over 15 min. These examples are energy balances, not promised completion times or TEC cooling ratings. Natural convection, evaporation and the initially cool aluminum plate also remove heat, so a colder plate alone does not establish a useful active-cooling benefit.

The fan-only comparison determines whether powered TEC cooling is worth its additional heat and energy. For illustration, pumping 10-20 W while drawing 60 W electrically would require rejection of about 70-80 W; a 55 C fin-base limit at 25 C ambient would then require effective sink-to-air resistance of about 0.43-0.38 K/W. Neither this sink performance nor the actual pumped heat is established by the catalog. Record time saved and input energy under matched conditions before selecting the cooling implementation.

Hot-drink acceptance also needs qualification: the 55 C software stop and nominal 60 C thermostats remain unchanged. Begin with an ambient-temperature plate and the 60 C water test condition only in an attended characterization setup; abort if either interface reaches a limit. The initial 18-40 C reversal window can delay active cooldown, and any wider entry window needs separate sensor-lag, gradient and cutoff tests before it is enabled. We do not currently claim support for freshly boiled drinks or immediate active cooling from arbitrary hot-cup temperatures. If the limits prevent useful cooldown, the thermal interface and safety design need review; raising a threshold to meet the target is not an acceptable shortcut.

We will test full-DC cooling on a current-limited bench supply before evaluating 15-20 kHz PWM. High PWM frequency does not make TEC current smooth, so we will compare stability, input energy and noise rather than assume efficient cooling from the driver's motor rating. The 6 A limit applies to the complete device and does not replace checks of instantaneous branch current. The audio regulator's 3 A output rating is not an available system allowance: qualify peak volume and Wi-Fi transmission with the TEC running. Reduce TEC duty or audio volume if necessary; a fuse/PTC is not a precision current regulator.

Sensors and thermostats must contact the metal close to the TEC interfaces; a reading at the disc rim alone cannot bound the TEC temperature. We will measure interface-to-sensor gradients and mounting lag during qualification. The NTC's catalog thermal time constant is up to 15 s. Electrical fault response, sensor response and thermostat trip lag are separate measurements. The 100 ms software target starts after a fault is detected; it is not a 100 ms overtemperature guarantee. Mechanical thermostats provide an independent cutoff but reset automatically, so the prototype remains attended. Software will latch a detected cutoff and require manual restart.

Heating reverses the TEC and can make the lower fins cold. Condensation checks therefore apply in both modes. At 25 C and 50% RH the dew point is about 14 C; the 18 C guard is a starting margin that must survive measured sensor error and local gradients. Moisture inspection is manual. Humidity is checked manually; spill exposure is outside the initial qualification.

### 7. Bill of Materials (BOM)

The [project BOM](https://docs.google.com/spreadsheets/d/11kOpGOFjXiqWCVX3qactPIru6UwWZ-g0PfxNl2Kbuu0/edit#gid=253149064) is the single maintained procurement list. It gives exact parts to order, quantities, spares and supplier links in the course template. Lab printing is an estimated resource request; final filament mass and colors will be updated after slicing.

The Adafruit 1335 supplies a matched TEC, heatsink and fan. The Pololu 1451 provides reversible drive with 5 V logic compatibility. A MEAN WELL GST90A12-P1M 12 V / 6.67 A adapter provides more headroom than a 5 A supply shared with the fan and logic. Two Adafruit 372 NTCs measure the plate and fin base; two 67L060 thermostats and a normally open relay provide independent thermal cutoff. The aluminum disc spreads heat and carries the selected single-wall cup.

The core parts total **$165.38**; including optional voice hardware and its wiring gives **$184.36**, excluding shipping and tax. Optional voice items appear at the end of the same BOM. The MCU, face TFT and buttons reuse kit parts. Temperature sensors, the status OLED, logic supply, audio regulator and level shifter are requested from course inventory. Reusing a suitable Detkin 12 V adapter and cord would reduce listed purchases by $35.17, to **$149.19 including voice**. Detkin staff will confirm the replacement model, 12 V / >=6.67 A rating, 5.5 x 2.5 mm center-positive plug and matching mains cord. Both prices remain in the budget until suitable equipment is allocated. The voice module requires approval for its supplier and auxiliary firmware. Small spares and assembly materials are included; cloud-service usage is separate from hardware procurement.

### 8. Final Demo Goals

We will demonstrate one assembled ThermoPal with all core functions running in one ATmega firmware image, centered on closed-loop warming/holding, local controls, readable plate temperature and state-dependent expressions. The visitor interaction will use the modes and presets qualified during sprints. We will operate throughout the assigned 60-minute showcase, with a short repeatable walkthrough and recorded thermal curves so each visitor can assess longer tests. Fault shutdown will be supported by measured test records and, where safe and practical, a controlled live demonstration on a dummy load. These records supplement the working device.

Faster hot-drink cooldown is our next demonstration goal if testing establishes a useful, safe effect. TEC cooling must justify its benefit over fan-only; below-ambient chilling is not a core demo promise. Otherwise, we will show the agreed fan-cooldown or warming-only scope and explain the measured limitation. Standalone voice conversation is an optional extension, subject to course approval, budget and successful integration. The final enclosure may simplify the concept styling but must integrate and protect the working hardware.

The demo needs a stable desk, outlet and ventilation. A laptop will present test records; the optional voice demonstration also needs Wi-Fi. A containment tray, fixed probe support and heat-resistant test surface will be used for liquid trials. Liquid tests require a staff-approved contained area under the dry-lab policy. Test water is non-consumable, operation is attended and the enclosure contains only low-voltage DC wiring.

#### Experiments and engineering results

The test setup uses shared instruments where possible. These resources are separate from the parts installed in ThermoPal; any additional purchases will be included in the same BOM.

| Test resource | Use and sourcing plan |
| --- | --- |
| Independent contact thermometer; immersion and surface probes | Verify water, plate and fin temperatures. Detkin lists a Keysight 34461A with RTD/thermistor capability; we will request compatible probes or arrange a suitable standalone thermometer. Probe availability is not established by the instrument listing. |
| Balance and ambient temperature/RH meter | Check water mass and condensation conditions. Arrange lab or team-owned instruments and check specifications before trials; a course sensor module alone is not a complete measuring instrument. |
| Current-limited DC supply and DMM | Bring-up, voltage/current and wiring checks. Use Detkin's listed E36441A and 34461A, or equivalent instruments with suitable leads and ratings. |
| Oscilloscope and logic analyzer | Measure PWM, control timing, bus activity and fault shutdown using shared lab equipment. |
| Containment tray, heat-resistant surface and probe fixture | Conduct liquid trials in a staff-approved area. The printed lid/fixture is included in the filament allowance; arrange the tray and test surface before testing. |
| Caliper, soldering and supervised drilling/deburring tools | Check actual fit, assemble wiring and finish the plate using approved lab workspaces. |

Reference uncertainty and mounting error will be included when assessing the 1 C sensor-accuracy goal. A household probe thermometer may support liquid trends if its specifications and immersion limits are suitable. Manual timestamped readings are sufficient for slow liquid trials; fast fault tests require scope captures.

We will first bring up sensing, reset behavior and relay/bridge control on dummy loads. Mounted-probe calibration and fixed-duty thermal steps will establish useful temperature accuracy and response time. We will measure overshoot, steady-state error and disturbance recovery for the chosen controller. If time permits after core validation, a matched PI/on-off comparison will quantify whether PI adds useful improvement.

Thermal trials will use 150 +/-1 g water, a probe fixed at middle depth, identical lid/contact and recorded ambient/RH. Unstirred measurements represent normal use; a stirred diagnostic trial can investigate stratification if results warrant it. Cooldown comparisons use the same open-cup condition, initial cup/water temperatures and selected 45 C liquid endpoint, with the device reset to ambient before each run. Compare natural cooling on an insulating coaster, fan-only operation and TEC-plus-fan operation; calculate time reduction relative to natural cooling and the incremental TEC benefit over fan-only. We will record plate, fin and water temperatures, input voltage/current and commanded duty. Repeated powered/unpowered trials will establish the warming/holding benefit. For cooldown, repeat the three configurations and alternate run order. We aim for three pairs for warming and three runs per cooldown configuration; reports will state the actual trial count and variability. Each comparison uses the same cup in separate runs, reset to the same starting temperatures. If one configuration cannot safely reach the endpoint, report that outcome rather than assign it a completion time.

Required checks cover sensor open/short, reset, watchdog recovery and both independent thermal cutoffs, followed by retained-mode hot-spot, condensation and support tests. Serial/display stress tests will verify that communication cannot stall thermal control. We will retain logs and relevant scope captures for at least three SRS and three HRS validations, including limitations and failed targets. Detailed energy comparisons and additional fault cases follow these core checks.

#### Main risks

| Risk | Early test | Response |
| --- | --- | --- |
| Weak cooling or excessive heat rejection | Time saved versus natural and fan-only cooling, interface temperature and input energy | Improve contact/airflow, then choose TEC cooling, measured fan cooldown or warming only. |
| Condensation or delayed cutoff | Both polarities, surface gradients and trip-lag tests | Restrict temperature/environment limits; disable a mode if safe margins cannot be maintained. |
| Parts delays or unavailable stock | Check procurement during Week 1 | Develop sensing, displays and dummy-load control in parallel; aim to review cooling after the first two working test sessions once hardware is available; revise the decision date with the Account Manager if delivery slips. |
| Integration or print rework | Working subsystem review each week and full-size fit mock-up | Keep modular panels and a working local system; defer voice interaction and cosmetic detail. |

### 9. Sprint Planning

We plan approximately eight hours per person per week, or 96 person-hours over four weeks. Our initial leads are Yuchen He (A) for thermal/power work and analog acquisition, Qianya Gao (B) for timers, feedback, fault handling and serial integration, and Yiran Zhu (C) for mechanics, displays/buttons and documentation. The work distribution below reflects these initial roles; we will adjust responsibilities as the design and workload develop. Each member will write firmware, contribute to integration and testing, and cross-review the implementation. We will meet the Account Manager before Nov 6 and order before Nov 16. Each sprint will include evidence for at least one hardware and one software requirement. We target electronic integration by Nov 20; the current course schedule lists the MVP demo on Nov 25, while the manual lists Nov 20. We will keep the earlier readiness target and confirm the assigned slot with the teaching team.

| Milestone | Functionality Achieved | Distribution of Work |
| --- | --- | --- |
| Sprint #1 review Nov 13 | Weeks 1-2, Oct 26-Nov 8: sensing, displays and logs; safe dummy-load control; initial heating; early cooling feasibility review, targeted by Nov 6 if hardware is available. | A: procurement, calibration and thermal steps. B: timer/PWM, feedback and safe states. C: displays/buttons, fit mock-up and structural tray. Record sensor accuracy and power limits. |
| Sprint #2 review Nov 20 | Weeks 3-4, Nov 9-20: integrate retained modes, test the mechanical mock-up and collect initial validation results. | A: power, liquid response and cutoff lag. B: watchdog, fault injection and timing stress. C: shell, paired trials and plots. Cross-check regulation and support tests. |
| MVP Demo Nov 25 | One ATmega firmware image runs the agreed core electronics, thermal control, displays and buttons. Casework may still be in progress. | All demonstrate basic integration and available validation evidence. A: thermal evidence. B: control/fault behavior. C: mechanical/UI integration and repair plan. |
| Final Demo Dec 4 | Complete the agreed integrated prototype and documented validation. Nov 21-Dec 3 is reserved for fixes, enclosure completion and regression; voice interaction only if core work is complete. | All run regression, present the project and explain their contributions. Final report due Dec 7. |
