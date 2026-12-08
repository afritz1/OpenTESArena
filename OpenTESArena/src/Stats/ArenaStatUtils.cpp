#include <cmath>

#include "ArenaStatUtils.h"
#include "../Math/MathUtils.h"

int ArenaStatUtils::scale256To100(int value)
{
	const double scaledValue = (static_cast<double>(value) * 100.0) / 256.0;
	return MathUtils::roundToInt(scaledValue);
}

int ArenaStatUtils::scale100To256(int value)
{
	return (value * 256) / 100;
}
