// embind bindings exposing PrimeGenerator to JavaScript.
//
// All exported names use PascalCase, matching the C++ surface, per the project's
// export convention. The JS-side wrapper (web/prime-service.js) adapts these to a
// camelCase public API.

#include <emscripten/bind.h>

#include "PrimeGenerator.h"

using namespace emscripten;

EMSCRIPTEN_BINDINGS(prime_module) {
    // std::vector<uint32_t> <-> a JS-iterable vector object (.size()/.get(i)).
    register_vector<uint32_t>("VectorUint32");

    enum_<PrimeGenerator::Status>("PrimeStatus")
        .value("Idle", PrimeGenerator::Status::Idle)
        .value("Running", PrimeGenerator::Status::Running)
        .value("Done", PrimeGenerator::Status::Done)
        .value("Cancelled", PrimeGenerator::Status::Cancelled);

    class_<PrimeGenerator>("PrimeGenerator")
        .constructor<>()
        .function("Start", &PrimeGenerator::Start)
        .function("Cancel", &PrimeGenerator::Cancel)
        .function("GetProgress", &PrimeGenerator::GetProgress)
        .function("GetStatus", &PrimeGenerator::GetStatus)
        .function("IsRunning", &PrimeGenerator::IsRunning)
        .function("GetCount", &PrimeGenerator::GetCount)
        .function("GetPrimes", &PrimeGenerator::GetPrimes);
}
