# ThermoPal firmware

The ATmega328PB Xplained Mini runs the three buttons, two NTC inputs, ST7735 TFT, fan and TEC power stage at 16 MHz. On power-up it shows HEATING / OFF with no target selected.

## Build and program

In MPLAB X, use an ATmega328PB project with this directory's [main.c](main.c) as the sole entry point. Include the other firmware modules here and the root `temperature.c`, `safety.c`, `timebase.c` and `uart.c`. Use XC8 at 16 MHz and select **Make and Program Device**.

- **Bench, 3 V without an H-bridge.** Set `THERMOPAL_BENCH_NO_BRIDGE=1` and keep `THERMOPAL_POWER_STAGE=1`. K1 switches the TEC directly. Match the physical TEC polarity to the selected mode. At the setpoint the firmware releases K1 and displays `BRIDGE FAULT`.
- **Product, 12 V with an H-bridge.** The default profile keeps `THERMOPAL_BENCH_NO_BRIDGE=0` and `THERMOPAL_POWER_STAGE=1`. K1 supplies the bridge, which uses DIAG feedback and PWM to drive the TEC. Verify polarity and power removal on a current-limited dummy load before attaching the TEC.

On Windows, run either command from the repository root to build a HEX file without programming the board.

```bat
.\thermopal_three_button\build.cmd bench-no-bridge
.\thermopal_three_button\build.cmd product-hbridge
```

The output is `thermopal-bench-no-bridge.hex` or `thermopal-product-hbridge.hex` in this directory. To use a different XC8 or device pack location, set `THERMOPAL_XC8` and `THERMOPAL_DFP`. Each profile's switched-supply thresholds are defined in [board.h](board.h).

## Controls

| State | MODE | SET | START/CANCEL |
| --- | --- | --- | --- |
| OFF | Toggle heating or cooling and clear the target | Select the next target | Start once a target is set and the checks pass |
| RUNNING | Ignored | Ignored | Stop and return to OFF with the target retained |
| FAULT | Acknowledge the fault and return to OFF. START rechecks the conditions. | Press again and hold for 2 s to request recovery. The recovery checks must pass. | Show STOP/CANCEL while retaining the fault and its detail |

Buttons debounce for 20 ms. When multiple inputs settle together in OFF, the firmware prioritizes MODE, then SET, then START. A fresh START is required after cancel or fault recovery.

The first SET rounds the current plate temperature up to the nearest 5 °C in HEATING or down in COOLING. If it is already on a 5 °C step, that step is used. Later presses advance by 5 °C in the selected direction and wrap to the first target at 50 °C or 0 °C. A setting or start requires valid readings and a plate temperature in the 0–50 °C range.

The controller updates every 50 ms. The bridge profile stops PWM at the setpoint and resumes drive when the plate drifts by 0.5 °C in the direction that calls for more heating or cooling. The bench profile opens K1 when the target is reached. `AT TARGET` on the display indicates a reading within 0.5 °C of the target. The 0 °C cold cutoff still applies when a lower target is selected; a cold fault can be reset after the affected interface warms above 2 °C.

## Display

The 160 × 128 landscape TFT shows plate temperature, target, fin temperature, mode, status and faults. Naiwa occupies a 64 × 80 region. The character blinks in standby, responds to mode or target changes, and shows distinct animations for heating, cooling, target and fault states.

Nine 32 × 40 poses plus three RGB565 palettes occupy 5,856 bytes in flash. The driver scales one row at a time and redraws changed regions. The ThermoPal storyboard adapts artwork from `HanYang544/naiwa` at revision `e5ff4428adaca1cfbdf90f26004951de290faa6e`. To regenerate the sprites from the [storyboard](assets/naiwa-storyboard.png), run [make_naiwa_sprites.py](make_naiwa_sprites.py) with Python 3 and Pillow.

## Wiring

| Signal | ATmega328PB pins | Board headers |
| --- | --- | --- |
| MODE and SET | PD2, PD3 | J201-3, J201-4 |
| START/CANCEL | PC4 | J200-9 |
| Plate NTC, fin NTC and VIN_SW | PC0, PC1, PC2 | J203-1, J203-2, J203-3 |
| TFT chip select | PB2 | J200-3 |
| TFT MOSI and SCK | PB3, PB5 | J200-4, J200-6 |
| TFT data/command | PC3 | J203-4 |
| TFT RESET and LITE | Board RESET and module backlight supply | J204-5 for RESET. Follow module wiring for LITE. |
| Fan MOSFET command | PC5 | J200-10 |
| Relay RUN and TEC PWM | PB0, PB1 | J200-1, J200-2 |
| INA and INB | PD4, PD5 | J201-5, J201-6 |
| DIAGA and DIAGB | PD6, PD7 | J201-7, J201-8 |
| UART RX and TX | PD0, PD1 | J201-1, J201-2 |

The normally open buttons connect their GPIO to ground and use internal pull-ups. The TFT uses write-only SPI0. Reserve PB4 for ISP MISO and PC5 for the fan in this configuration. Display offsets and color order are configured in [board.h](board.h).

## Power and fault handling

- START checks the sensor readings, reversal conditions and that VIN_SW is off. It starts the fan before energizing K1. The bridge profile verifies VIN_SW and both DIAG inputs before enabling PWM. Timer1 generates 10 kHz PWM. The default ramp ceiling and configuration cap are 80%. Verify the on-pulse current separately.
- CANCEL clears PWM and direction outputs, releases K1, and displays `STATUS: STOP/CANCEL` with `WAIT VIN` until VIN_SW confirms power is off, then `TEC OFF`. The bridge profile allows up to 2 s for the switched rail to decay; the no-bridge bench allows 300 ms. Only a rail still above the off threshold after that interval latches `VIN FAULT`. If a fault occurs after cancellation or CANCEL is pressed in FAULT, the status remains STOP/CANCEL while the detail line shows the fault reason. Two normally closed thermostats can interrupt the relay coil independently. The fan runs from a separate protected 12 V branch. After a stop, a running fan stays on until VIN_SW is confirmed off and a valid fin reading is at or below 40 °C.
- Reversal requires at least 1 s off and valid plate and fin readings, with no separate temperature range restriction. This check also applies after reset when the previous direction is unknown. For a bridge VIN or DIAG fault, long-press SET requests a relay check with PWM and both direction outputs held low.
- Check the PC2 divider and AVCC against the selected supply before configuring VIN thresholds. Verify the bridge's direction mapping on a dummy load. [Pololu driver documentation](https://www.pololu.com/product/1451)

## Source and evidence

- [Application scheduler](main.c), [buttons](buttons.c), [target selection](settings.c) and [state machine](state_machine.c)
- [Temperature control](temp_control.c), [safety monitor](safety_monitor.c), [power-stage driver](tec_driver.c) and [TFT driver](lcd.c)
- [MVP wiring and measured results](../docs/mvp-bench-integration.md) and [standalone NTC test](../tests/board_smoke/README.md)

UART logs at 9600 baud, 8N2, once per second. Temperatures are in hundredths of a degree Celsius. The valid bits are bit 0 for PLATE and bit 1 for FIN. Mode 0 is HEATING and 1 is COOLING. State 0 is OFF, 1 is RUNNING and 2 is FAULT. Fault bits are defined in [safety.h](../safety.h) and [safety_monitor.h](safety_monitor.h).

```text
T,plate,fin,valid,mode,state,target_or_minus1,duty,root_fault,extra_fault,vin_adc
```
