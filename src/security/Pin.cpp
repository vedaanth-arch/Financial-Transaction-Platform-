#include "security/Pin.hpp"
#include "validation/Input.hpp"
#include <openssl/crypto.h>
#include <openssl/evp.h>
#include <openssl/rand.h>
#include <stdexcept>

namespace {
using Digest = std::array<unsigned char, 32>;

Digest derive(const std::string& digits, const std::array<unsigned char, 16>& salt) {
    Digest result{};
    if (PKCS5_PBKDF2_HMAC(digits.data(), 4, salt.data(), salt.size(),
                          600000, EVP_sha256(), result.size(), result.data()) != 1)
        throw std::runtime_error("PIN verification is unavailable.");
    return result;
}
}

Pin::Pin(const std::string& digits) {
    if (!validPin(digits)) throw std::invalid_argument("Enter exactly four digits.");
    // Each account gets fresh random data even when two users pick the same PIN.
    if (RAND_bytes(salt.data(), salt.size()) != 1)
        throw std::runtime_error("Could not set up the PIN.");
    hash = derive(digits, salt);
}

bool Pin::matches(const std::string& digits) const {
    if (!validPin(digits)) return false;
    const auto candidate = derive(digits, salt);
    return CRYPTO_memcmp(candidate.data(), hash.data(), hash.size()) == 0;
}

// The file contains 16 salt bytes followed by 32 verifier bytes in hex.
std::string Pin::encoded() const {
    const char* hex = "0123456789abcdef";
    std::string result;
    auto append = [&](unsigned char byte) {
        result += hex[byte / 16];
        result += hex[byte % 16];
    };
    for (auto byte : salt) append(byte);
    for (auto byte : hash) append(byte);
    return result;
}

Pin Pin::fromEncoded(const std::string& text) {
    Pin pin;
    if (text.size() != 2 * (pin.salt.size() + pin.hash.size()) ||
        text.find_first_not_of("0123456789abcdef") != std::string::npos)
        throw std::invalid_argument("Invalid PIN verifier.");

    std::size_t offset = 0;
    auto readByte = [&]() {
        auto byte = std::stoul(text.substr(offset, 2), nullptr, 16);
        offset += 2;
        return static_cast<unsigned char>(byte);
    };
    for (auto& byte : pin.salt) byte = readByte();
    for (auto& byte : pin.hash) byte = readByte();
    return pin;
}
