#include "PrimeGenerator.h"

#include <algorithm>
#include <cmath>

namespace
{

	// Segment size for the alghorithm 
	constexpr uint32_t kSegmentSize = 1u << 16;  // 65,536

	// Base primes up to and including floor(sqrt(limit-1)) — every composite below
	// `limit` has a factor in this set, so they are all we need to sieve segments.
	std::vector<uint32_t> BasePrimesUpTo(uint32_t bound)
	{
		std::vector<uint32_t> primes;
		if (bound < 2)
		{
			return primes;
		}

		std::vector<bool> is_composite(static_cast<size_t>(bound) + 1, false);
		for (uint32_t i = 2; i <= bound; ++i)
		{
			if (is_composite[i])
			{
				continue;
			}

			primes.push_back(i);
			for (uint64_t j = static_cast<uint64_t>(i) * i; j <= bound; j += i)
			{
				is_composite[static_cast<size_t>(j)] = true;
			}
		}

		return primes;
	}

}  // namespace

bool PrimeGenerator::Start(uint32_t limit)
{
	if (status_.load(std::memory_order_acquire) == Status::Running)
	{
		return false;  // already running
	}

	progress_.store(0, std::memory_order_relaxed);
	count_.store(0, std::memory_order_relaxed);
	primes_.clear();
	status_.store(Status::Running, std::memory_order_release);

	// stop and joins any previous jthread and only then start the new one. 
	//here used stop_token as the lambda first argument.
	worker_ = std::jthread([this, limit](std::stop_token stop) { Run(stop, limit); });

	return true;
}

void PrimeGenerator::Cancel()
{
	worker_.request_stop();
}

int PrimeGenerator::GetProgress() const
{
	return progress_.load(std::memory_order_relaxed);
}

PrimeGenerator::Status PrimeGenerator::GetStatus() const
{
	return status_.load(std::memory_order_acquire);
}

bool PrimeGenerator::IsRunning() const
{
	return status_.load(std::memory_order_acquire) == Status::Running;
}

uint32_t PrimeGenerator::GetCount() const
{
	return count_.load(std::memory_order_relaxed);
}

std::vector<uint32_t> PrimeGenerator::GetPrimes() const
{
	if (status_.load(std::memory_order_acquire) == Status::Running)
	{
		return {};
	}

	return primes_;
}

void PrimeGenerator::Run(std::stop_token stop, uint32_t limit)
{
	// if no primes below 2 — finish immediately with an empty result.
	if (limit < 2)
	{
		progress_.store(100, std::memory_order_relaxed);
		status_.store(Status::Done, std::memory_order_release);
		return;
	}

	const uint32_t sqrt_bound = static_cast<uint32_t>(std::sqrt(static_cast<double>(limit - 1)));
	const std::vector<uint32_t> base = BasePrimesUpTo(sqrt_bound);

	std::vector<uint32_t> result;
	std::vector<char> is_composite(kSegmentSize);

	const uint32_t total = limit - 2;  // size of the range [2, limit)

	for (uint32_t low = 2; low < limit; low += kSegmentSize)
	{
		if (stop.stop_requested())
		{
			status_.store(Status::Cancelled, std::memory_order_release);
			return;
		}

		const uint32_t high = std::min<uint32_t>(low + kSegmentSize, limit);
		const uint32_t span = high - low;
		std::fill(is_composite.begin(), is_composite.begin() + span, char{ 0 });

		for (const uint32_t p : base)
		{
			const uint64_t p2 = static_cast<uint64_t>(p) * p;
			if (p2 >= high) 
				break;  
			
			uint64_t start = p2;
			if (start < low)
			{
				start = static_cast<uint64_t>((low + p - 1) / p) * p;
			}
			for (uint64_t m = start; m < high; m += p)
			{
				is_composite[static_cast<size_t>(m - low)] = 1;
			}
		}

		for (uint32_t i = 0; i < span; ++i)
		{
			if (!is_composite[i]) 
				result.push_back(low + i);
		}

		// increment progress once finishing this segment, clamped to [0, 100].
		const uint64_t done = static_cast<uint64_t>(high) - 2;
		progress_.store(static_cast<int>(done * 100 / total), std::memory_order_relaxed);
	}

	count_.store(static_cast<uint32_t>(result.size()), std::memory_order_relaxed);
	primes_ = std::move(result);
	progress_.store(100, std::memory_order_relaxed);
	status_.store(Status::Done, std::memory_order_release);  // publishes primes_
}
