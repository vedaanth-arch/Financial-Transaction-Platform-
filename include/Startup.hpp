#pragma once
#include "core/Accounts.hpp"
#include <stdexcept>
#include <string_view>

inline std::filesystem::path dataDirectory(int argc, const char* const argv[], const char* home) {
    namespace fs = std::filesystem;
    if (argc == 1) {
        if (!home || !*home) throw std::runtime_error("Cannot locate your home folder.");
        return fs::path(home) / "Library/Application Support/AnchorPay";
    }

    const std::string_view option(argv[1]);
    std::string_view value;
    if (argc == 3 && option == "--data-dir") value = argv[2];
    if (argc == 2 && option.substr(0, 11) == "--data-dir=") value = option.substr(11);
    if (value.empty() || value.front() == '-')
        throw std::invalid_argument("Usage: AnchorPay [--data-dir FOLDER]");
    return fs::absolute(fs::path(value));
}

inline bool prepareStore(const std::filesystem::path& file) {
    namespace fs = std::filesystem;
    fs::create_directories(file.parent_path());
    const bool firstRun = !fs::exists(file);
    if (firstRun && fs::exists(file.parent_path() / "initialized"))
        throw std::runtime_error("accounts.txt is missing. Restore a verified copy from backup before reopening.");
    return firstRun;
}
