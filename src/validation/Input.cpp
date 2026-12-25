#include "validation/Input.hpp"
#include <limits>

std::string trim(const std::string& text) {
    const auto first = text.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return "";
    const auto last = text.find_last_not_of(" \t\r\n");
    return text.substr(first, last - first + 1);
}

bool validPin(const std::string& pin) {
    return pin.size() == 4 && pin.find_first_not_of("0123456789") == std::string::npos;
}

std::optional<MinorUnits> parseINR(const std::string& text) {
    std::string digits = trim(text);
    const auto point = digits.find('.');
    if (point == std::string::npos) {
        digits += "00";
    } else {
        // Require a whole rupee part and one or two fractional digits.
        const auto fraction = digits.size() - point - 1;
        if (point == 0 || fraction == 0 || fraction > 2) return std::nullopt;
        digits.erase(point, 1);
        if (fraction == 1) digits += '0';
    }
    if (digits.size() < 3) return std::nullopt;

    MinorUnits value = 0;
    for (char c : digits) {
        if (c < '0' || c > '9') return std::nullopt;
        int digit = c - '0';
        // Check before multiplying so a very large input cannot overflow.
        if (value > (std::numeric_limits<MinorUnits>::max() - digit) / 10)
            return std::nullopt;
        value = value * 10 + digit;
    }
    return value;
}

bool validAccountId(const std::string& id) {
    return id.size() >= 7 && id.substr(0, 3) == "ACC" &&
           id.find_first_not_of("0123456789", 3) == std::string::npos;
}
