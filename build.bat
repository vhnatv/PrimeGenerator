@echo off
rem    build.bat [all|wasm|wasm-debug|solution|test|clean]   (default: all)
setlocal EnableExtensions
set "ROOT=%~dp0"
set "ROOTNS=%ROOT:~0,-1%"
set "VSDIR="

set "CMD=%~1"
if "%CMD%"=="" set "CMD=all"

if /i "%CMD%"=="clean" goto :clean
if /i not "%CMD%"=="all" if /i not "%CMD%"=="wasm" if /i not "%CMD%"=="wasm-debug" if /i not "%CMD%"=="solution" if /i not "%CMD%"=="test" (
    echo [build] Unknown command "%CMD%".
    echo Usage: build.bat [all^|wasm^|wasm-debug^|solution^|test^|clean]
    exit /b 2
)

call :find_cmake || exit /b 1

if /i "%CMD%"=="all"        goto :all
if /i "%CMD%"=="wasm"       goto :wasm
if /i "%CMD%"=="wasm-debug" goto :wasm_debug
if /i "%CMD%"=="solution"   goto :solution
if /i "%CMD%"=="test"       goto :test

rem ---------------------------------------------------------------------------
:all
call :wasm     || exit /b 1
call :solution || exit /b 1
call :test     || exit /b 1
echo.
echo [build] DONE: web\prime.js + web\prime.wasm built, build-vs\PrimeGenerator.sln generated, native tests passed.
exit /b 0

rem ---------------------------------------------------------------------------
:wasm
echo.
echo [build] === WASM build (optimized) ===
call :wasm_build "%ROOT%build" ""
exit /b %ERRORLEVEL%

:wasm_debug
echo.
echo [build] === WASM build (debug / DWARF) ===
call :wasm_build "%ROOT%build-debug" "-DPRIME_WASM_DEBUG=ON"
exit /b %ERRORLEVEL%

:wasm_build
if not exist "%ROOT%emsdk\emsdk_env.bat" (
    echo [build] ERROR: Emscripten SDK not found at "%ROOT%emsdk".
    echo         Install it, e.g.:
    echo             git clone https://github.com/emscripten-core/emsdk.git
    echo             emsdk\emsdk install latest ^&^& emsdk\emsdk activate latest
    exit /b 1
)
call :ensure_ninja || exit /b 1

call "%ROOT%emsdk\emsdk_env.bat" >nul 2>&1

if exist "%ROOT%web\prime.js"   del /q "%ROOT%web\prime.js"
if exist "%ROOT%web\prime.wasm" del /q "%ROOT%web\prime.wasm"

echo [build] Configuring (emcmake + Ninja)...
call emcmake cmake -G Ninja -B "%~1" -S "%ROOTNS%" %~2 || exit /b 1
echo [build] Building...
cmake --build "%~1" || exit /b 1
echo [build] WASM artifacts: "%ROOT%web\prime.js", "%ROOT%web\prime.wasm"
exit /b 0

:solution
echo.
echo [build] === Visual Studio solution ===
cmake -G "Visual Studio 17 2022" -A x64 -B "%ROOT%build-vs" -S "%ROOTNS%" || exit /b 1
echo [build] Solution generated: "%ROOT%build-vs\PrimeGenerator.sln"
exit /b 0

:test
echo.
echo [build] === Native tests ===
if not exist "%ROOT%build-vs\PrimeGenerator.sln" (
    call :solution || exit /b 1
)
cmake --build "%ROOT%build-vs" --config Release || exit /b 1
ctest --test-dir "%ROOT%build-vs" -C Release --output-on-failure || exit /b 1
exit /b 0

:clean
echo [build] Removing build directories and generated WASM artifacts...
for %%D in (build build-debug build-vs build-native build-node) do (
    if exist "%ROOT%%%D" rmdir /s /q "%ROOT%%%D"
)
if exist "%ROOT%web\prime.js"   del /q "%ROOT%web\prime.js"
if exist "%ROOT%web\prime.wasm" del /q "%ROOT%web\prime.wasm"
if exist "%ROOT%web\prime.worker.js" del /q "%ROOT%web\prime.worker.js"
echo [build] Clean complete.
exit /b 0


rem Locate the VS 2022 install path
:find_vs
if defined VSDIR exit /b 0
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" exit /b 0
for /f "usebackq tokens=*" %%i in (`"%VSWHERE%" -latest -products * -property installationPath`) do set "VSDIR=%%i"
exit /b 0

:find_cmake
where cmake >nul 2>&1 && exit /b 0
call :find_vs
if defined VSDIR if exist "%VSDIR%\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe" (
    set "PATH=%VSDIR%\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin;%PATH%"
    echo [build] Using CMake from Visual Studio 2022.
    exit /b 0
)
echo [build] ERROR: CMake not found on PATH or in Visual Studio 2022.
echo         Install the "C++ CMake tools for Windows" component via the Visual
echo         Studio Installer, or install a standalone CMake.
exit /b 1

:ensure_ninja
where ninja >nul 2>&1 && exit /b 0
if exist "%ROOT%.tools\ninja.exe" (
    set "PATH=%ROOT%.tools;%PATH%"
    exit /b 0
)
call :find_vs
if defined VSDIR if exist "%VSDIR%\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe" (
    set "PATH=%VSDIR%\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja;%PATH%"
    echo [build] Using Ninja from Visual Studio 2022.
    exit /b 0
)
echo [build] Ninja not found; downloading to "%ROOT%.tools"...
if not exist "%ROOT%.tools" mkdir "%ROOT%.tools"
powershell -NoProfile -ExecutionPolicy Bypass -Command ^
    "$ErrorActionPreference='Stop';" ^
    "$u='https://github.com/ninja-build/ninja/releases/download/v1.12.1/ninja-win.zip';" ^
    "$z=Join-Path '%ROOT%.tools' 'ninja.zip';" ^
    "Invoke-WebRequest -Uri $u -OutFile $z;" ^
    "Expand-Archive -Path $z -DestinationPath '%ROOT%.tools' -Force;" ^
    "Remove-Item $z"
if errorlevel 1 (
    echo [build] ERROR: failed to download Ninja. Install Ninja and put it on PATH.
    exit /b 1
)
set "PATH=%ROOT%.tools;%PATH%"
exit /b 0
