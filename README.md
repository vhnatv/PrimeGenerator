# WASM Prime Generator

A small, production-minded service that finds all prime numbers **below a given limit**.

## Design

| Concern | Approach |
|---|---|
| Algorithm | Segmented Sieve of Eratosthenes — bounded memory, smooth progress |
| Async | `std::jthread` worker (real off-main-thread work, not just a JS Worker) |
| Progress | `std::atomic<int>` updated per segment; polled from JS on animation frames |
| No exceptions | Built with `-fno-exceptions`; failures reported via `bool` / `Status` |
| Cancellation | `request_stop` |
| Thread safety | Results published with release/acquire ordering on the status atomic |

### Exposed surface (PascalCase C++ exports)

`PrimeGenerator`: `Start(limit)`, `Cancel()`, `GetProgress()`, `GetStatus()`,
`IsRunning()`, `GetCount()`, `GetPrimes()` · enum `PrimeStatus`
{`Idle`,`Running`,`Done`,`Cancelled`}.

The JS wrapper [`web/prime-service.js`](web/prime-service.js) adapts these to a
camelCase API: `PrimeService.create()`, `start(limit, {onProgress})` (returns a
Promise), `cancel()`, `progress()`, `status()`, `count()`, `getPrimes()`, `dispose()`.

### Windows quick start (`build.bat`)

A single entry point that builds the WASM artifacts and generates a Visual Studio solution:

```bat
build.bat            :: all: build WASM, generate VS solution, run native tests
build.bat wasm       :: web\prime.js + web\prime.wasm (emcmake + Ninja)
build.bat wasm-debug :: same, with DWARF debug info for browser debugging
build.bat solution   :: generate build-vs\PrimeGenerator.sln  (open in Visual Studio 2022)
build.bat test       :: build native target (Release) and run CTest
build.bat clean      :: remove build dirs and generated WASM artifacts
```
**emsdk required**
`git clone https://github.com/emscripten-core/emsdk.git`
`emsdk\emsdk install latest && emsdk\emsdk activate latest`

In case emsdk is not downloaded, `build.bat` script will print the instructions to download it. 

**To test and try:**
Run `build.bat`, then `run.bat`. It will open the demo in browser (by default port is 8080 but you can specify your own `run.bat [port]`)