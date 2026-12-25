#include "gui/Desktop.hpp"
#include <FL/Fl.H>
#include <FL/fl_ask.H>
#include <cstdlib>
#include <filesystem>

int main() {
    namespace fs = std::filesystem;
    Fl::scheme("gtk+");
    fs::path file;
    try {
        // Finder and Terminal may start in different working directories.
        const char* home = std::getenv("HOME");
        if (!home || !*home) throw std::runtime_error("Cannot locate your home folder.");
        auto folder = fs::path(home) / "Library/Application Support/AnchorPay";
        file = folder / "accounts.txt";
        fs::create_directories(folder);
        const auto marker = folder / "initialized";
        const bool firstRun = !fs::exists(file);
        if (firstRun && fs::exists(marker))
            throw std::runtime_error("accounts.txt is missing. Restore a verified copy from backup before reopening.");
        Accounts bank(file);
        // Remember that this folder has held data, even if all snapshots disappear.
        fs::create_directory(marker);
        Desktop window(bank, firstRun);
        window.show();
        return Fl::run();
    } catch (const std::exception& problem) {
        fl_alert("AnchorPay could not open the account store.\n\n%s\n\n%s\n\nKeep the original files. See README.md for recovery.",
                 problem.what(), file.string().c_str());
        return 1;
    }
}
