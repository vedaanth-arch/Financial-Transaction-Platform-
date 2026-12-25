#include "gui/Desktop.hpp"
#include <FL/Fl.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Secret_Input.H>
#include <cassert>
#include <iostream>

namespace fs = std::filesystem;

// Exercise the actual FLTK controls and callbacks using fictional accounts.
class Session {
    Accounts bank;
    Desktop window;

    Fl_Group* page() {
        return window.child(window.children()-1)->as_group();
    }
public:
    explicit Session(const fs::path& path) : bank(path), window(bank) {
        window.show();
        Fl::check();
    }
    Fl_Widget* find(const std::string& label) {
        auto* group = page();
        for (int i = 0; i < group->children(); ++i) {
            auto* widget = group->child(i);
            if (widget->label() && label == widget->label()) return widget;
        }
        std::cerr << "Missing label: " << label << std::endl;
        std::abort();
    }
    void click(const std::string& label) {
        auto* b = dynamic_cast<Fl_Button*>(find(label));
        assert(b && b->visible_r());
        b->do_callback();
        Fl::check();
    }
    Fl_Input* field(int index) {
        auto* group = page();
        for (int i = 0; i < group->children(); ++i) {
            auto* input = dynamic_cast<Fl_Input*>(group->child(i));
            if (input && index-- == 0) return input;
        }
        std::abort();
    }
    void enter(int index, const char* value) { field(index)->value(value); }
};

int main() {
    Fl::scheme("gtk+");
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto dir = fs::temp_directory_path() / ("anchorpay-ui-" + std::to_string(stamp));
    if (!fs::create_directory(dir)) return 1;
    const auto file = dir / "accounts.txt";
    {
        Session ui(file);
        ui.find("Welcome to AnchorPay");
        assert(dynamic_cast<Fl_Secret_Input*>(ui.field(1)));
        ui.click("Create account");
        assert(dynamic_cast<Fl_Secret_Input*>(ui.field(2)));
        ui.enter(0, "Ravi");
        ui.enter(2, "1111");
        ui.click("Open account");
        ui.find("ACC1001");
        ui.click("Log out");
        ui.click("Create account");
        ui.enter(0, "Asha");
        ui.enter(1, "-1");
        ui.enter(2, "0042");
        ui.click("Open account");
        ui.find("Enter a non-negative amount such as 12.34.");
        ui.enter(1, "100");
        ui.click("Open account");
        ui.find("ACC1002");
        ui.click("Go to dashboard");
        ui.find("Hello, Asha");
        ui.find(u8"₹100.00");
        std::cout << "PASS: registration, optional deposit, correction and auto IDs\n";

        ui.click("Deposit");
        ui.enter(0, "oops");
        ui.click("Review");
        ui.find("Enter an amount above zero with up to two decimal places.");
        ui.enter(0, "10.50");
        ui.click("Review");
        ui.click("Confirm");
        ui.find("TXN000002");
        ui.click("Dashboard");
        ui.click("Withdraw");
        ui.enter(0, "999");
        ui.click("Review");
        ui.find("Insufficient balance. Enter a smaller amount.");
        ui.enter(0, "5.50");
        ui.click("Review");
        ui.click("Confirm");
        ui.find("TXN000003");
        ui.click("Dashboard");
        ui.find(u8"₹105.00");
        std::cout << "PASS: inline errors, deposit, withdrawal and receipts\n";

        ui.click("Transfer");
        ui.enter(0, "ACC9999");
        ui.enter(1, "25");
        ui.click("Review");
        ui.find("Recipient not found. Check the account ID.");
        ui.enter(0, "ACC1001");
        ui.click("Review");
        ui.find("Ravi");
        ui.click("Edit details");
        assert(std::string(ui.field(1)->value()) == "25.00");
        ui.click("Review");
        ui.click("Cancel");
        ui.find(u8"₹105.00");
        ui.click("Transfer");
        ui.enter(0, "ACC1001");
        ui.enter(1, "25");
        ui.click("Review");
        auto* confirm = ui.find("Confirm");
        confirm->do_callback();
        confirm->do_callback(); // A queued repeat from the old page must do nothing.
        Fl::check();
        ui.find("TXN000004");
        ui.click("History");
        ui.find("To ACC1001");
        ui.find(u8"Balance ₹80.00");
        ui.click("Dashboard");
        ui.click("Log out");
        assert(std::string(ui.field(1)->value()).empty());
        std::cout << "PASS: recipient preview, edit, cancellation, duplicate click and history\n";
    }
    {
        Session ui(file);
        ui.find("Welcome to AnchorPay");
        ui.enter(0, "ACC1001");
        ui.enter(1, "1112");
        ui.click("Log in");
        ui.find("Check your account ID and PIN. After three wrong PINs, wait 30 seconds.");
        ui.enter(1, "1111");
        ui.click("Log in");
        ui.find(u8"₹25.00");
        ui.find("From ACC1002");
        ui.find("TXN000004");
        for (int i = 0; i < 6; ++i) {
            ui.click("Deposit");
            ui.enter(0, "1");
            ui.click("Review");
            ui.click("Confirm");
            ui.click("Dashboard");
        }
        ui.click("History");
        ui.find("TXN000010");
        ui.click("Older");
        ui.find("TXN000004");
        ui.click("Newer");
        ui.find("TXN000010");
        std::cout << "PASS: restart, failed login, recipient balance and paginated history\n";
    }
    fs::remove_all(dir);
}
