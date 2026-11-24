@echo off
setlocal
if not "%~2"=="" goto usage
if /i "%~1"=="bench-no-bridge" (
    set "profile=bench-no-bridge"
    set "bench=1"
) else if /i "%~1"=="product-hbridge" (
    set "profile=product-hbridge"
    set "bench=0"
) else (
    goto usage
)

set "source=%~dp0"
set "output=%source%thermopal-%profile%"
if not defined THERMOPAL_XC8 set "THERMOPAL_XC8=C:\Program Files\Microchip\xc8\v3.10"
if not defined THERMOPAL_DFP set "THERMOPAL_DFP=C:\Program Files\Microchip\MPLABX\v6.20\packs\Microchip\ATmega_DFP\3.1.264\xc8"
if not exist "%THERMOPAL_XC8%\bin\xc8-cc.exe" (
    echo Set THERMOPAL_XC8 to your XC8 installation directory.
    exit /b 2
)
if not exist "%THERMOPAL_DFP%\avr" (
    echo Set THERMOPAL_DFP to the ATmega device pack's xc8 directory.
    exit /b 2
)

"%THERMOPAL_XC8%\bin\xc8-cc.exe" -mcpu=ATmega328PB "-mdfp=%THERMOPAL_DFP%" -std=c99 ^
    -DF_CPU=16000000UL -DTHERMOPAL_POWER_STAGE=1 -DTHERMOPAL_BENCH_NO_BRIDGE=%bench% -O2 -Wall -Wextra -Wno-unused-parameter ^
    -o "%output%.elf" "%source%main.c" "%source%buttons.c" "%source%settings.c" ^
    "%source%state_machine.c" "%source%temp_control.c" "%source%tec_driver.c" ^
    "%source%safety_monitor.c" "%source%lcd.c" "%source%..\temperature.c" ^
    "%source%..\safety.c" "%source%..\timebase.c" "%source%..\uart.c" -lm
if errorlevel 1 exit /b 1

"%THERMOPAL_XC8%\avr\bin\avr-objcopy.exe" -O ihex -R .eeprom "%output%.elf" "%output%.hex"
if errorlevel 1 exit /b 1
"%THERMOPAL_XC8%\avr\bin\avr-size.exe" "%output%.elf"
if errorlevel 1 exit /b 1
echo "%output%.hex"
exit /b 0

:usage
echo Usage: %~nx0 ^<bench-no-bridge^|product-hbridge^>
exit /b 2
