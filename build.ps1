
$ErrorActionPreference = "Stop"

if (-not (Get-Command emcmake -ErrorAction SilentlyContinue)) {
    Write-Error "emcmake not found. Activate the Emscripten SDK (emsdk_env.ps1) first."
}

$build = Join-Path $PSScriptRoot "build"
emcmake cmake -B $build -S $PSScriptRoot -DCMAKE_BUILD_TYPE=Release
if ($LASTEXITCODE -ne 0) { Write-Error "configure failed" }

cmake --build $build
if ($LASTEXITCODE -ne 0) { Write-Error "build failed" }

Write-Host "`nBuilt web/prime.js + web/prime.wasm. Run: node serve.js  then open http://localhost:8080"
