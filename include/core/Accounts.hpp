#pragma once
#include "core/Money.hpp"
#include "core/Transaction.hpp"
#include <vector>
#include "security/Pin.hpp"
#include <chrono>
#include <map>
#include <filesystem>
#include <mutex>
#include <optional>
#include <string>

struct Creation {
    std::string id;
    std::string error;
};

struct AccountView {
    std::string name;
    MinorUnits balance;
};

class Accounts {
public:
    Accounts() = default;  // An isolated, in-memory store for tests.
    explicit Accounts(const std::filesystem::path& file);
    Creation create(const std::string& name, const std::string& pin,
                    const std::string& openingDeposit = "");
    std::optional<AccountView> unlock(const std::string& id, const std::string& pin);

    // Only disclose the recipient name for an authenticated transfer preview.
    std::optional<std::string> recipientName(const std::string& owner, const std::string& pin,
                                             const std::string& recipient);
    Outcome deposit(const std::string& id, const std::string& pin, MinorUnits amount);
    Outcome withdraw(const std::string& id, const std::string& pin, MinorUnits amount);
    Outcome transfer(const std::string& from, const std::string& pin,
                     const std::string& to, MinorUnits amount);

    // No value means access denied. An empty list means no activity yet.
    std::optional<std::vector<Receipt>> history(const std::string& id,
                                                const std::string& pin);

private:
    // Each public operation takes this lock once, including its disk write.
    std::mutex mutex;
    std::filesystem::path file;
    std::string lastSnapshot;
    std::string snapshot() const;
    void restore(const std::string& data);
    bool save() noexcept;
    std::optional<AccountView> unlockLocked(const std::string& id, const std::string& pin);
    struct Account {
        AccountView details;
        Pin pin;
        int failures = 0;
        std::chrono::steady_clock::time_point retryAfter{};
    };
    std::map<std::string, Account> accounts;

    struct Record {
        Transaction transaction;
        MinorUnits debitBalanceAfter;
        MinorUnits creditBalanceAfter;
    };
    std::vector<Record> ledger;
    static std::string transactionId(std::size_t number);

    Outcome post(Action action, const std::string& owner, MinorUnits amount,
                 const std::string& recipient = "");
};
