#pragma once
#include <cstdint>
#include <string>

// All balances use whole paise. There are 100 paise in one rupee.
using MinorUnits = std::int64_t;
std::string formatINR(MinorUnits amount);
