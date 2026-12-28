#include "Startup.hpp"
#include "core/Accounts.hpp"
#include <atomic>
#include <cassert>
#include <fstream>
#include <iostream>
#include <iomanip>
#include <sstream>
#include <openssl/sha.h>
#include <thread>

namespace fs = std::filesystem;

std::string contents(const fs::path& file) {
    std::ifstream in(file);
    assert(in);
    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}

void expectRefusal(const fs::path& file) {
    try {
        Accounts unexpected(file);
        assert(false && "Unsafe data was accepted");
    } catch (const std::runtime_error& error) {
        std::cout << "Expected refusal: " << error.what() << '\n';
    }
}

int main() {
    // Use a fresh private test area. Never touch the user's account files.
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto folder = fs::temp_directory_path() / ("platform-" + std::to_string(stamp));
    if (!fs::create_directory(folder)) return 1;
    const char* normal[] = {"AnchorPay"};
    const auto standard = folder / "Library/Application Support/AnchorPay";
    assert(dataDirectory(1, normal, folder.c_str()) == standard);
    const auto portable = folder / "My Drive" / "Ledger";
    const char* args[] = {"AnchorPay", "--data-dir", portable.c_str()};
    const auto ledger = dataDirectory(3, args, nullptr) / "accounts.txt";
    assert(ledger == portable / "accounts.txt");
    assert(prepareStore(ledger));
    {
        Accounts bank(ledger);
        fs::create_directory(portable / "initialized");
        assert(bank.create("Asha", "0042", "10").id == "ACC1001");
    }
    assert(!prepareStore(ledger));
    assert(Accounts(ledger).unlock("ACC1001", "0042")->balance == 1000);
    assert(fs::exists(portable / "accounts.txt.bak"));
    fs::remove(ledger);
    try {
        prepareStore(ledger);
        assert(false && "Missing portable ledger accepted");
    } catch (const std::runtime_error&) {}
    const char* relative[] = {"AnchorPay", "--data-dir=local"};
    assert(dataDirectory(2, relative, nullptr) == fs::absolute("local"));
    for (const char* option : {"--data-dir", "--data-dir=", "--unknown"}) {
        const char* invalid[] = {"AnchorPay", option};
        try {
            dataDirectory(2, invalid, folder.c_str());
            assert(false && "Invalid option accepted");
        } catch (const std::invalid_argument&) {}
    }
    assert(!fs::exists(standard));
    std::cout << "PASS: default and portable paths, restart, recovery and invalid options\n";

    const auto file = folder / "accounts.txt";
    const auto temp = folder / "accounts.txt.tmp";
    const auto backup = folder / "accounts.txt.bak";
    const std::string a = "ACC1001", b = "ACC1002";
    {
        Accounts bank(file);
        assert(fs::exists(file));
        assert(bank.create("Asha \"A\"", "0042", "100").id == a);
        assert(bank.create("Ravi", "1234").id == b);
        assert(bank.deposit(a, "0042", 50).receipt);
        assert(bank.withdraw(a, "0042", 100).receipt);
        assert(bank.transfer(a, "0042", b, 950).receipt);
        const auto before = contents(file);
        assert(before.find("NEXT ACC1003 TXN000005") != std::string::npos);
        assert(before.find("DEBIT ACC1001 950 CREDIT ACC1002 950") != std::string::npos);

        // Simulate a blocked staging path for a transfer and both signup paths.
        fs::create_directory(temp);
        assert(!bank.transfer(a, "0042", b, 100).receipt);
        assert(bank.create("Kim", "1111", "1").id.empty());
        assert(bank.create("Kim", "1111").id.empty());
        assert(bank.unlock(a, "0042")->balance == 9000);
        assert(bank.unlock(b, "1234")->balance == 950);
        assert(bank.history(a, "0042")->size() == 4);
        assert(contents(file) == before);
        fs::remove(temp);
        std::cout << "PASS: failed saves roll back accounts, balances and ledger\n";
    }

    std::ofstream(temp) << "partial write";
    {
        Accounts bank(file);
        assert(contents(folder / "accounts.txt.interrupted") == "partial write");
        assert(!bank.unlock(a, "1111"));
        assert(bank.unlock(a, "0042")->name == "Asha \"A\"");
        assert(bank.history(a, "0042")->at(2).balanceAfter == 9950);
        assert(bank.history(b, "1234")->at(0).balanceAfter == 950);
        assert(bank.create("Kim", "1111").id == "ACC1003");
        assert(bank.deposit(b, "1234", 50).receipt->transaction.id == "TXN000005");
        std::cout << "PASS: restart, interrupted save, PINs, IDs and history\n";

        // Both withdrawals can pass individually, but only one can spend 7000.
        std::atomic<int> successes{0};
        auto attempt = [&] {
            if (bank.withdraw(a, "0042", 7000).receipt) ++successes;
        };
        std::thread first(attempt), second(attempt);
        first.join();
        second.join();
        assert(successes == 1 && bank.unlock(a, "0042")->balance == 2000);

        std::thread deposits([&] {
            for (int i = 0; i < 4; ++i) assert(bank.deposit(a, "0042", 100).receipt);
        });
        std::thread withdrawals([&] {
            for (int i = 0; i < 4; ++i) assert(bank.withdraw(b, "1234", 10).receipt);
        });
        std::thread forward([&] {
            for (int i = 0; i < 4; ++i) assert(bank.transfer(a, "0042", b, 25).receipt);
        });
        std::thread reverse([&] {
            for (int i = 0; i < 4; ++i) assert(bank.transfer(b, "1234", a, 5).receipt);
        });
        std::thread reader([&] {
            for (int i = 0; i < 4; ++i) {
                const auto history = bank.history(a, "0042").value();
                MinorUnits balance = 0;
                for (const auto& receipt : history) {
                    const auto& tx = receipt.transaction;
                    balance += tx.credit.accountId == a ? tx.credit.amount : -tx.debit.amount;
                    assert(balance == receipt.balanceAfter);
                }
            }
        });
        deposits.join();
        withdrawals.join();
        forward.join();
        reverse.join();
        reader.join();
    }
    {
        Accounts reopened(file);
        const auto balanceA = reopened.unlock(a, "0042").value().balance;
        const auto balanceB = reopened.unlock(b, "1234").value().balance;
        assert(balanceA == 2320 && balanceB == 1040);
        assert(reopened.history(a, "0042")->size() == 17);
        assert(reopened.history(b, "1234")->size() == 14);
        assert(contents(file).find("NEXT ACC1004 TXN000023") != std::string::npos);
        std::cout << "PASS: competing withdrawals, concurrent writes and history reads\n"
                  << "Reloaded 22 transactions: ACC1001 = " << formatINR(balanceA)
                  << ", ACC1002 = " << formatINR(balanceB) << '\n';
    }

    const auto previous = contents(backup);
    auto damaged = contents(file);
    damaged.at(damaged.find(" 2320 ") + 1) = '9';
    std::ofstream(file) << damaged;
    expectRefusal(file);
    assert(contents(file) == damaged && contents(backup) == previous);

    // Recompute the checksum to isolate the independent ledger replay check.
    const auto body = damaged.substr(0, damaged.rfind("SHA256 "));
    unsigned char digest[SHA256_DIGEST_LENGTH];
    SHA256(reinterpret_cast<const unsigned char*>(body.data()), body.size(), digest);
    std::ostringstream updated;
    updated << body << "SHA256 " << std::hex << std::setfill('0');
    for (auto byte : digest) updated << std::setw(2) << int(byte);
    updated << '\n';
    std::ofstream(file) << updated.str();
    expectRefusal(file);
    assert(contents(file) == updated.str() && contents(backup) == previous);
    std::cout << "PASS: ledger replay rejected a mismatched balance with valid checksum\n";
    fs::remove(file);
    expectRefusal(file);
    assert(!fs::exists(file));
    fs::copy_file(backup, file);
    Accounts recovered(file);
    assert(recovered.unlock(a, "0042"));
    assert(contents(file).find("NEXT ACC1004 TXN000022") != std::string::npos);
    std::cout << "PASS: damaged or missing primary protected, previous snapshot recoverable\n";
    fs::remove_all(folder);
}
