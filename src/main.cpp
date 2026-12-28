#include "Startup.hpp"
#include "gui/Desktop.hpp"
#include <FL/Fl.H>
#include <FL/fl_ask.H>
#include <cstdlib>
#include <filesystem>

int main(int argc, char* argv[]) {
    namespace fs = std::filesystem;
    Fl::scheme("gtk+");
    fs::path file;
    try {
        const auto folder = dataDirectory(argc, argv, std::getenv("HOME"));
        file = folder / "accounts.txt";
        const bool firstRun = prepareStore(file);
        Accounts bank(file);
        // Remember that this folder has held data, even if all snapshots disappear.
        fs::create_directory(folder / "initialized");
        Desktop window(bank, firstRun);
        window.show();
        return Fl::run();
    } catch (const std::exception& problem) {
        fl_alert("AnchorPay could not open the account store.\n\n%s\n\n%s\n\nKeep the original files. See README.md for recovery.",
                 problem.what(), file.string().c_str());
        return 1;
    }
}
