@echo off
setlocal EnableExtensions
set "ROOT=%~dp0"
set "PORT=%~1"
if "%PORT%"=="" set "PORT=8080"

if not exist "%ROOT%web\prime.wasm" (
    echo [run] WASM not built yet; building...
    call "%ROOT%build.bat" wasm || exit /b 1
)

set "NODE="
where node >nul 2>&1 && set "NODE=node"
if not defined NODE for /f "delims=" %%i in ('dir /b /s "%ROOT%emsdk\node\*\bin\node.exe" 2^>nul') do set "NODE=%%i"
if not defined NODE (
    echo [run] ERROR: Node.js not found on PATH and no emsdk-bundled Node under "%ROOT%emsdk\node".
    echo         Install Node.js, or build the WASM target once so emsdk is present.
    exit /b 1
)

start "" /b cmd /c "ping -n 2 127.0.0.1 >nul & start http://localhost:%PORT%/"

echo [run] Serving the demo at http://localhost:%PORT%  (Ctrl+C to stop)
"%NODE%" "%ROOT%serve.js" %PORT%
exit /b %ERRORLEVEL%
