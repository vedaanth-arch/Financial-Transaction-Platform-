#include "core/Money.hpp"

std::string formatINR(MinorUnits amount) {
    // Split the digits as text so even the smallest signed integer is safe.
    std::string digits = std::to_string(amount);
    if (amount < 0) digits.erase(0, 1);
    while (digits.size() < 3) digits.insert(0, "0");
    digits.insert(digits.size() - 2, ".");
    return (amount < 0 ? u8"-₹" : u8"₹") + digits;
}
