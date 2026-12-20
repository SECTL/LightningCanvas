@echo off
setlocal

rem Qt DLLs must be on PATH when launching a local build.
if not defined QT_DIR set "QT_DIR=C:\Qt\6.9.3\mingw_64"
set "PATH=%QT_DIR%\bin;%PATH%"

set "EXE=%~dp0..\build\bin\LightningCanvas.exe"
if not exist "%EXE%" (
    echo [run] LightningCanvas.exe not found. Run scripts\build.cmd first.
    exit /b 1
)

start "" "%EXE%"
