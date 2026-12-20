@echo off
setlocal

rem Default Qt installation paths on the development machine.
rem Override QT_DIR or MINGW_DIR in the environment if needed.
if not defined QT_DIR set "QT_DIR=C:\Qt\6.9.3\mingw_64"
if not defined MINGW_DIR set "MINGW_DIR=C:\Qt\Tools\mingw1310_64"

if not exist "%QT_DIR%\bin\Qt6Core.dll" (
    echo [build] Qt not found at "%QT_DIR%". Set QT_DIR first.
    exit /b 1
)
if not exist "%MINGW_DIR%\bin\g++.exe" (
    echo [build] MinGW-w64 not found at "%MINGW_DIR%". Set MINGW_DIR first.
    exit /b 1
)
set "PATH=%MINGW_DIR%\bin;%QT_DIR%\bin;%PATH%"
for %%I in ("%~dp0..") do set "ROOT=%%~fI"
set "QT_DIR_CMAKE=%QT_DIR:\=/%"

cmake -S "%ROOT%" -B "%ROOT%\build" -G "MinGW Makefiles" ^
    -DCMAKE_BUILD_TYPE=Debug ^
    "-DCMAKE_PREFIX_PATH=%QT_DIR_CMAKE%" ^
    "-DCMAKE_CXX_COMPILER=%MINGW_DIR%\bin\g++.exe"
if errorlevel 1 exit /b 1

cmake --build "%ROOT%\build"
if errorlevel 1 exit /b 1

echo.
echo [build] Done: %ROOT%\build\bin\LightningCanvas.exe
