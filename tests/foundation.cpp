#include "core/Accounts.hpp"
#include "validation/Input.hpp"
#include <cassert>
#include <iostream>
#include <limits>
#include <thread>

int main() {
    assert(parseINR("12.34") == 1234);
    assert(parseINR(" 2.5 ") == 250);
    assert(parseINR("7") == 700);
    assert(parseINR("0.01") == 1);
    assert(parseINR("92233720368547758.07") == std::numeric_limits<MinorUnits>::max());
    for (auto invalid : {"", "-1", "abc", "1.234", "1.", ".5", "1..2", "92233720368547758.08"})
        assert(!parseINR(invalid));
    assert(formatINR(1234) == u8"₹12.34");
    assert(formatINR(0) == u8"₹0.00");
    assert(formatINR(1) == u8"₹0.01");
    std::cout << "PASS: INR parsing, formatting and limits\n";

    Accounts bank;
    assert(!bank.create("  ", "0042").error.empty());
    for (auto pin : {"123", "12345", "ab12", " 123"})
        assert(!bank.create("Asha", pin).error.empty());
    assert(!bank.create("Asha", "0042", "-5").error.empty());
    auto first = bank.create(" Asha ", "0042", "12.34");
    auto second = bank.create("Ravi", "1234");
    assert(first.id == "ACC1001" && second.id == "ACC1002");
    auto view = bank.unlock(first.id, "0042");
    assert(view && view->name == "Asha" && view->balance == 1234);
    assert(bank.unlock(second.id, "1234").value().balance == 0);
    std::cout << "PASS: ACC1001 = " << formatINR(view->balance)
              << ", ACC1002 = " << formatINR(0) << '\n';

    assert(!bank.unlock("ACC9999", "0042"));
    assert(!bank.unlock(first.id, "42"));
    for (int i = 0; i < 3; ++i) assert(!bank.unlock(first.id, "0000"));
    assert(!bank.unlock(first.id, "0042"));
    assert(bank.unlock(second.id, "1234"));
    std::cout << "PASS: access denied and cooldown isolated to one account" << std::endl;
    std::this_thread::sleep_for(std::chrono::seconds(30));
    assert(bank.unlock(first.id, "0042"));
    std::cout << "PASS: access restored after 30 seconds\n";
}
