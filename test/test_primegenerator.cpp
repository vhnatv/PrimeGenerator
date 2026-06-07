// Native (host-compiler) unit test for PrimeGenerator.
// No external test framework: a tiny assert harness keeps the build dependency-free.
// This exercises the real std::thread-based class (the same code compiled to WASM),
// so correctness and the async lifecycle are verified without a browser.

#include "../src/PrimeGenerator.h"

#include <chrono>
#include <cstdint>
#include <cstdio>
#include <thread>
#include <vector>

namespace 
{

	int g_failures = 0;
	int g_checks = 0;

	void Check(bool cond, const char* expr, const char* file, int line)
	{
		++g_checks;
		if (!cond)
		{
			++g_failures;
			std::printf("  FAIL: %s  (%s:%d)\n", expr, file, line);
		}
	}

#define CHECK(cond) Check((cond), #cond, __FILE__, __LINE__)

	// Drive the async API to completion: Start, then poll until the worker stops.
	// Returns false if Start was rejected.
	bool RunAndWait(PrimeGenerator& gen, uint32_t limit)
	{
		if (!gen.Start(limit))
		{
			return false;
		}

		while (gen.IsRunning())
		{
			std::this_thread::sleep_for(std::chrono::milliseconds(1));
		}

		return true;
	}

	void TestPrimeCounts()
	{
		std::printf("TestPrimeCounts\n");
		// "primes below limit" == primes strictly less than limit.
		// The round limits below are non-prime, so counts equal the standard pi(N).
		struct Case { uint32_t limit; uint32_t expected; };
		const Case cases[] =
		{
			{0, 0}, {1, 0}, {2, 0}, {3, 1}, {10, 4}, {100, 25},
			{1000, 168}, {10000, 1229}, {100000, 9592}, {1000000, 78498},
		};

		for (const Case& c : cases)
		{
			PrimeGenerator gen;
			const bool started = RunAndWait(gen, c.limit);
			CHECK(started);
			CHECK(gen.GetStatus() == PrimeGenerator::Status::Done);
			CHECK(gen.GetCount() == c.expected);
			if (gen.GetCount() != c.expected)
			{
				std::printf("    limit=%u expected=%u got=%u\n",
					c.limit, c.expected, gen.GetCount());
			}
		}
	}

	void TestPrimeList()
	{
		std::printf("TestPrimeList\n");
		PrimeGenerator gen;
		CHECK(RunAndWait(gen, 30));
		const std::vector<uint32_t> primes = gen.GetPrimes();
		const std::vector<uint32_t> expected = { 2, 3, 5, 7, 11, 13, 17, 19, 23, 29 };
		CHECK(primes == expected);
		CHECK(gen.GetCount() == expected.size());
		// GetPrimes() must agree with GetCount().
		CHECK(primes.size() == gen.GetCount());
	}

	void TestLifecycle()
	{
		std::printf("TestLifecycle\n");
		PrimeGenerator gen;
		CHECK(gen.GetStatus() == PrimeGenerator::Status::Idle);
		CHECK(!gen.IsRunning());
		CHECK(gen.GetProgress() == 0);

		CHECK(RunAndWait(gen, 1000000));
		CHECK(!gen.IsRunning());
		CHECK(gen.GetStatus() == PrimeGenerator::Status::Done);
		CHECK(gen.GetProgress() == 100);

		// The instance is reusable: a second Start with a new limit must work.
		CHECK(RunAndWait(gen, 100));
		CHECK(gen.GetStatus() == PrimeGenerator::Status::Done);
		CHECK(gen.GetCount() == 25);
	}

	void TestStartRejectedWhileRunning()
	{
		std::printf("TestStartRejectedWhileRunning\n");
		PrimeGenerator gen;
		// Large enough that the worker is still running when we try to re-Start.
		CHECK(gen.Start(50000000));
		bool secondRejected = false;
		if (gen.IsRunning())
		{
			secondRejected = !gen.Start(10);  // must be rejected while running
		}

		gen.Cancel();
		while (gen.IsRunning()) std::this_thread::sleep_for(std::chrono::milliseconds(1));
		CHECK(secondRejected);
	}

	void TestCancel()
	{
		std::printf("TestCancel\n");
		PrimeGenerator gen;
		CHECK(gen.Start(200000000));  // big enough to observe mid-run on normal hardware
		// Wait until we observe genuine mid-run progress, then cancel.
		bool observedMidRun = false;
		for (int i = 0; i < 5000 && gen.IsRunning(); ++i)
		{
			const int p = gen.GetProgress();
			if (p > 0 && p < 100) { observedMidRun = true; break; }
			std::this_thread::sleep_for(std::chrono::milliseconds(1));
		}
		gen.Cancel();
		while (gen.IsRunning())
		{
			std::this_thread::sleep_for(std::chrono::milliseconds(1));
		}
		// If we caught it mid-run, it must report Cancelled; otherwise it finished first.
		if (observedMidRun)
		{
			CHECK(gen.GetStatus() == PrimeGenerator::Status::Cancelled);
		}
		else
		{
			CHECK(gen.GetStatus() == PrimeGenerator::Status::Done);
		}
		CHECK(!gen.IsRunning());
	}

}  // namespace

int main()
{
	TestPrimeCounts();
	TestPrimeList();
	TestLifecycle();
	TestStartRejectedWhileRunning();
	TestCancel();

	std::printf("\n%d checks, %d failures\n", g_checks, g_failures);
	
	if (g_failures == 0) 
	{
		std::printf("ALL TESTS PASSED\n");
		return 0;
	}
	std::printf("TESTS FAILED\n");

	return 1;
}
