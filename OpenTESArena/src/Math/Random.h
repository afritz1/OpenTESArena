#pragma once

#include <cstdint>
#include <limits>
#include <random>
#include <type_traits>
#include <utility>

#include "components/debug/Debug.h"

class Random
{
private:
	std::default_random_engine generator;
	std::uniform_int_distribution<int> integerDistribution;
	std::uniform_real_distribution<double> realDistribution;
public:
	// Initialized with the given seed.
	Random(int seed);

	// Initialized with the current time.
	Random();

	// Initialized with the given seed.
	void init(int seed);

	// Initialized with the current time.
	void init();

	// Includes 0 to ~2.14 billion.
	int next();

	// Includes 0 to (exclusiveMax - 1).
	int next(int exclusiveMax);

	// Randomly returns true or false.
	bool nextBool();

	// Includes [0.0, 1.0).
	double nextReal();

	// Includes 0 to the last index in the range, or -1 if empty.
	template<typename ContainerT>
	int nextIndex(const ContainerT &container)
	{
		const int elementCount = static_cast<int>(std::size(container));
		if (elementCount == 0)
		{
			return -1;
		}

		return this->next() % elementCount;
	}

	// Returns a reference to a random element in the container, or errors if empty.
	template<typename ContainerT, typename ValueRefT = std::remove_reference_t<decltype(std::declval<ContainerT>()[0])>&>
	ValueRefT nextElement(ContainerT &container)
	{
		static_assert(std::is_reference_v<ValueRefT>);

		const int randomIndex = this->nextIndex(container);
		if (randomIndex < 0)
		{
			DebugCrashFormat("No elements in empty container.");
			return container[0];
		}

		return container[randomIndex];
	}
};

// Matches the behavior of Arena's random number generator.
class ArenaRandom
{
private:
	static constexpr uint32_t DEFAULT_SEED = 12345;

	uint32_t value;
public:
	ArenaRandom(uint32_t seed);
	ArenaRandom();

	static constexpr int MAX = std::numeric_limits<uint16_t>::max();

	uint32_t getSeed() const;
	
	int next();

	// Includes 0 to (exclusiveMax - 1).
	int next(int exclusiveMax);

	// Randomly returns true or false.
	bool nextBool();

	// Includes 0 to the last index in the range, or -1 if empty.
	template<typename ContainerT>
	int nextIndex(const ContainerT &container)
	{
		const int elementCount = static_cast<int>(std::size(container));
		if (elementCount == 0)
		{
			return -1;
		}

		return this->next() % elementCount;
	}

	// Returns a reference to a random element in the container, or errors if empty.
	template<typename ContainerT, typename ValueRefT = std::remove_reference_t<decltype(std::declval<ContainerT>()[0])>&>
	ValueRefT nextElement(ContainerT &container)
	{
		static_assert(std::is_reference_v<ValueRefT>);

		const int randomIndex = this->nextIndex(container);
		if (randomIndex < 0)
		{
			DebugCrashFormat("No elements in empty container.");
			return container[0];
		}

		return container[randomIndex];
	}

	void srand(uint32_t seed);
};
