// PrimeGenerator: finds all primes strictly below a given limit.
#pragma once

#include <atomic>
#include <cstdint>
#include <stop_token>
#include <thread>
#include <vector>

class PrimeGenerator {
public:
    enum class Status : int {
        Idle = 0,       // no run has been started yet
        Running = 1,    // worker thread is computing
        Done = 2,       // finished normally; results are available
        Cancelled = 3,  // a run was cancelled before completion
    };

    PrimeGenerator() = default;
    // The std::jthread member auto-joins (after requesting stop) on destruction, so the
    // default destructor is enough. This relies on worker_ being the LAST data member.
    ~PrimeGenerator() = default;

    // non-copyable
    PrimeGenerator(const PrimeGenerator&) = delete;
    PrimeGenerator& operator=(const PrimeGenerator&) = delete;

    // Begins computing primes below limit on a background thread and returns
    // immediately. Returns false if a run is already in progress (call is ignored);
    bool Start(uint32_t limit);

    // cancel of the running computation. 
    // the run stops at the next segment boundary.
    void Cancel();

    // Progress of the current run. Safe to call from another thread.
    int GetProgress() const;

    Status GetStatus() const;

    // True for the worker thread that computing.
    bool IsRunning() const;

    // Number of primes found.
    uint32_t GetCount() const;

    // Return a copy of primes ascending.
    std::vector<uint32_t> GetPrimes() const;

private:
    // Worker body (segmented sieve). stop is the jthread's token.
    void Run(std::stop_token stop, uint32_t limit);

    std::atomic<int> progress_{0};
    std::atomic<Status> status_{Status::Idle};
    std::atomic<uint32_t> count_{0};
    std::vector<uint32_t> primes_;  // published via status_ release/acquire

    // MUST be the last member - on destruction it is destroyed first automatically
    // request_stop() + join() completes while the state above is still alive.
    std::jthread worker_;
};
