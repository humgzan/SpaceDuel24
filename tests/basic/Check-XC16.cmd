@echo off
rem AI-assisted build only. Uses the installed XC16 and MPLAB X device pack.
setlocal EnableExtensions DisableDelayedExpansion
cd /d "%~dp0" || exit /b 1
set "OUT=%TEMP%\XC16-check-%RANDOM%-%RANDOM%"
mkdir "%OUT%" || exit /b 1
set "CC=C:\Program Files\Microchip\xc16\v2.10\bin\xc16-gcc.exe"
set "DFP=C:\Program Files\Microchip\MPLABX\v6.35\packs\Microchip\PIC24F-GA-GB_DFP\1.11.479\xc16"
set "LOG=%OUT%\build.txt"
echo Building three PIC24 examples. No programming or flashing.
echo Output: "%OUT%"
call :build >"%LOG%" 2>&1
set "RC=%ERRORLEVEL%"
type "%LOG%"
echo Log: "%LOG%"
if /i not "%~1"=="--batch" pause
exit /b %RC%

:build
echo PIC24FJ64GA002 - %date% %time%
if not exist "%CC%" (echo Missing XC16 compiler & exit /b 2)
if not exist "%DFP%\support\PIC24F\gld\p24FJ64GA002.gld" (echo Missing device pack & exit /b 2)
echo Checking compiler startup before reading project files.
"%CC%" --version
if errorlevel 1 (echo FAIL compiler startup & exit /b 3)
cd /d "%~dp0..\.." || exit /b 4
if not exist "examples\audio\tone_check.c" (echo Missing examples & exit /b 4)
set "COMMON=code/board/board.c code/board/config_bits.c code/drivers/adc.c code/joystick/joystick.c"
set "FAILED=0"
call :target panel examples/display/panel_check.c code/drivers/spi.c code/display/st7796.c
call :target sticks examples/joystick/main.c
call :target tone examples/audio/tone_check.c code/audio/audio.c
if "%FAILED%"=="1" (echo At least one build failed. & exit /b 5)
echo PASS all three XC16 links
exit /b 0

:target
echo Building %1
"%CC%" -mcpu=24FJ64GA002 -omf=elf -mdfp="%DFP%" -O0 -Wall %COMMON% %2 %3 %4 -Wl,--script=p24FJ64GA002.gld,--report-mem -o "%OUT%\%1.elf"
if errorlevel 1 goto failed
if not exist "%OUT%\%1.elf" goto failed
for %%F in ("%OUT%\%1.elf") do if %%~zF EQU 0 goto failed
echo PASS XC16 link %1
exit /b 0
:failed
echo FAIL XC16 link %1
set "FAILED=1"
exit /b 1
