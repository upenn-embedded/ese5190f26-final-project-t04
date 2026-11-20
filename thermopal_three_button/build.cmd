@echo off
setlocal
set "mode=usb-test"
set "power=0"
set "tests=0"
if "%~1"=="" goto configure
if /i "%~1"=="power-stage" goto enable_power
if /i "%~1"=="logic-test" goto enable_tests
if /i "%~1"=="power-test" goto enable_power_tests
echo Usage: %~nx0 [power-stage^|logic-test^|power-test]
exit /b 2

:enable_power_tests
set "power=1"

:enable_tests
set "mode=%~1"
set "tests=1"
goto configure

:enable_power
set "mode=power-stage"
set "power=1"

:configure
set "source=%~dp0"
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
set "output=%source%build\%mode%"
if not exist "%output%" mkdir "%output%"
pushd "%output%" || exit /b 1
if "%tests%"=="1" goto run_tests
"%THERMOPAL_XC8%\bin\xc8-cc.exe" -mcpu=ATmega328PB "-mdfp=%THERMOPAL_DFP%" -std=c99 ^
    -DF_CPU=16000000UL -DTHERMOPAL_POWER_STAGE=%power% -O2 -Wall -Wextra -Wno-unused-parameter ^
    -o thermopal.elf "%source%main.c" "%source%buttons.c" "%source%settings.c" ^
    "%source%state_machine.c" "%source%temp_control.c" "%source%tec_driver.c" ^
    "%source%safety_monitor.c" "%source%lcd.c" "%source%..\temperature.c" ^
    "%source%..\safety.c" "%source%..\timebase.c" "%source%..\uart.c" -lm
if errorlevel 1 goto failed
"%THERMOPAL_XC8%\avr\bin\avr-objcopy.exe" -O ihex -R .eeprom thermopal.elf thermopal.hex
if errorlevel 1 goto failed
"%THERMOPAL_XC8%\avr\bin\avr-size.exe" thermopal.elf
if errorlevel 1 goto failed
echo %output%\thermopal.hex
popd
exit /b 0

:run_tests
"%THERMOPAL_XC8%\bin\xc8-cc.exe" -mcpu=ATmega328PB "-mdfp=%THERMOPAL_DFP%" -std=c99 ^
    -DF_CPU=16000000UL -DTHERMOPAL_POWER_STAGE=%power% -O1 -g -Wall -Wextra ^
    -o logic-test.elf "%source%tests\logic_test.c" "%source%buttons.c" "%source%settings.c" ^
    "%source%state_machine.c" "%source%temp_control.c" "%source%tec_driver.c" ^
    "%source%safety_monitor.c" "%source%..\safety.c"
if errorlevel 1 goto failed
"%THERMOPAL_XC8%\avr\bin\avr-objcopy.exe" -O binary -R .eeprom logic-test.elf logic-test.bin
if errorlevel 1 goto failed
"%THERMOPAL_XC8%\avr\bin\avr-gdb.exe" --batch logic-test.elf -x "%source%tests\verify.gdb"
if errorlevel 1 goto failed
popd
exit /b 0

:failed
popd
exit /b 1
