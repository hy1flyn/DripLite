@echo off
rem Builds the DripLite client DLL and the Drip.exe injector.
rem Drip.exe embeds libdrip_lite.dll (gzip compressed) and extracts it to
rem %TEMP%\DripLite at run time, so only Drip.exe needs to ship.
setlocal
set "ROOT=%~dp0"
if "%ROOT:~-1%"=="\" set "ROOT=%ROOT:~0,-1%"
set "BUILD=%ROOT%\build"

if not exist "%BUILD%\CMakeCache.txt" (
    cmake -S "%ROOT%" -B "%BUILD%" -G Ninja -DCMAKE_BUILD_TYPE=Release ^
        -DCMAKE_C_COMPILER=gcc -DCMAKE_CXX_COMPILER=g++ -DCMAKE_RC_COMPILER=windres
    if errorlevel 1 exit /b 1
)

rem A running Drip.exe (injector or WebUI server) locks the output file.
taskkill /F /IM Drip.exe >nul 2>&1
if exist "%BUILD%\opendrip_injector.exe" del /q "%BUILD%\opendrip_injector.exe"
if exist "%BUILD%\driplite-3.3-cracked.exe" del /q "%BUILD%\driplite-3.3-cracked.exe"

cmake --build "%BUILD%" --parallel 4
if errorlevel 1 exit /b 1

echo.
echo Build finished.
echo   DLL:      "%BUILD%\libdrip_lite.dll"
echo   Injector: "%BUILD%\Drip.exe"  (DLL embedded)
pause
