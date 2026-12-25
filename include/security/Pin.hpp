#pragma once
#include <array>
#include <string>

// The account stores a verifier, never the original PIN.
class Pin {
public:
    explicit Pin(const std::string& digits);
    bool matches(const std::string& digits) const;
    std::string encoded() const;
    static Pin fromEncoded(const std::string& text);

private:
    Pin() = default;
    std::array<unsigned char, 16> salt{};
    std::array<unsigned char, 32> hash{};
};
