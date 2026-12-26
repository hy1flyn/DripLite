@echo off
rem Builds the DripLite client DLL and the Drip.exe injector.
rem Drip.exe embeds libdrip_lite.dll (gzip compressed) and extracts it to
rem %%TEMP%%\DripLite at run time, so only Drip.exe needs to ship.
setlocal
set "ROOT=%~dp0"
set "BUILD=%ROOT%build"

if not exist "%BUILD%\CMakeCache.txt" (
    cmake -S "%ROOT%" -B "%BUILD%" -G Ninja -DCMAKE_BUILD_TYPE=Release
    if errorlevel 1 exit /b 1
)

cmake --build "%BUILD%" --parallel 4
if errorlevel 1 exit /b 1

rem Remove stale outputs from before the rename.
if exist "%BUILD%\opendrip_injector.exe" del /q "%BUILD%\opendrip_injector.exe"
if exist "%BUILD%\driplite-3.3-cracked.exe" del /q "%BUILD%\driplite-3.3-cracked.exe"

echo.
echo Build finished.
echo   DLL:      "%BUILD%\libdrip_lite.dll"
echo   Injector: "%BUILD%\Drip.exe"  (DLL embedded)
pause
