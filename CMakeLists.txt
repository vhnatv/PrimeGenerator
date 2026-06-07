cmake_minimum_required(VERSION 3.20)
project(PrimeGenerator LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)


option(PRIME_WASM_DEBUG "Build the WASM module with DWARF debug info for browser debugging" OFF)

# unit-test target (no emscripten)
if(NOT EMSCRIPTEN)
    add_executable(prime_tests
        test/test_primegenerator.cpp
        src/PrimeGenerator.cpp)
    find_package(Threads REQUIRED)
    target_link_libraries(prime_tests PRIVATE Threads::Threads)

    enable_testing()
    add_test(NAME prime_tests COMMAND prime_tests)
endif()

# WASM target
if(EMSCRIPTEN)
    add_executable(prime
        src/PrimeGenerator.cpp
        src/bindings.cpp)

    target_compile_options(prime PRIVATE -fno-exceptions -pthread) # no exceptions according to the task

    target_link_options(prime PRIVATE
        -lembind                              # embind bindings
        -pthread                              # real threads via Web Workers
        -sPTHREAD_POOL_SIZE=2                 # pre-warm a worker; Start() never blocks
        -sDISABLE_EXCEPTION_CATCHING=1        # -fno-exceptions
        -sMODULARIZE=1                        # export a module factory
        -sEXPORT_NAME=createPrimeModule       # named createPrimeModule()
        -sEXPORT_ES6=1                        # ES module output (import in the wrapper)
        -sENVIRONMENT=web,worker              # browser + pthread worker only
        -sALLOW_MEMORY_GROWTH=1               # growable SharedArrayBuffer heap
    )

    # DWARF debug info for Chrome DevTools C++ debugging (build.bat wasm-debug).
    if(PRIME_WASM_DEBUG)
        target_compile_options(prime PRIVATE -g -O0)
        target_link_options(prime PRIVATE -g)
    endif()

    # Generate prime.js into web folder
    set_target_properties(prime PROPERTIES
        OUTPUT_NAME "prime"
        SUFFIX ".js"
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/web")
endif()
