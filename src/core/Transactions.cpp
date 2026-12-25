#include "core/Accounts.hpp"
#include "validation/Input.hpp"
#include <limits>

namespace {
const char* accessError = "Check your account ID and PIN. After three failed attempts, wait 30 seconds.";

}

std::string Accounts::transactionId(std::size_t number) {
    std::string digits = std::to_string(number);
    while (digits.size() < 6) digits.insert(0, "0");
    return "TXN" + digits;
}

Outcome Accounts::deposit(const std::string& id, const std::string& pin, MinorUnits amount) {
    std::lock_guard<std::mutex> lock(mutex);
    if (!unlockLocked(id, pin)) return {std::nullopt, accessError};
    return post(Action::Deposit, trim(id), amount);
}

Outcome Accounts::withdraw(const std::string& id, const std::string& pin, MinorUnits amount) {
    std::lock_guard<std::mutex> lock(mutex);
    if (!unlockLocked(id, pin)) return {std::nullopt, accessError};
    return post(Action::Withdrawal, trim(id), amount);
}

Outcome Accounts::transfer(const std::string& from, const std::string& pin,
                           const std::string& to, MinorUnits amount) {
    std::lock_guard<std::mutex> lock(mutex);
    if (!unlockLocked(from, pin)) return {std::nullopt, accessError};
    return post(Action::Transfer, trim(from), amount, trim(to));
}

Outcome Accounts::post(Action action, const std::string& owner, MinorUnits amount,
                       const std::string& recipient) {
    if (amount <= 0) return {std::nullopt, "Enter an amount greater than zero."};

    // A customer balance is a liability for the platform. A debit lowers
    // that balance and a credit raises it. CASH is the opposite side of
    // a deposit or withdrawal and has no customer balance to update.
    const bool incoming = action == Action::Deposit || action == Action::OpeningDeposit;
    const std::string debitId = incoming ? "CASH" : owner;
    std::string creditId = incoming ? owner : "CASH";
    if (action == Action::Transfer) {
        if (owner == recipient)
            return {std::nullopt, "Choose a different account for the transfer."};
        if (accounts.count(recipient) == 0)
            return {std::nullopt, "Recipient not found. Check the account ID."};
        creditId = recipient;
    }

    // Work out both new balances before writing either one.
    auto debit = accounts.find(debitId);
    auto credit = accounts.find(creditId);
    MinorUnits debitAfter = 0;
    MinorUnits creditAfter = 0;
    if (debit != accounts.end()) {
        const MinorUnits balance = debit->second.details.balance;
        if (balance < amount)
            return {std::nullopt, "Insufficient balance. Enter a smaller amount."};
        debitAfter = balance - amount;
    }
    if (credit != accounts.end()) {
        const MinorUnits balance = credit->second.details.balance;
        if (amount > std::numeric_limits<MinorUnits>::max() - balance)
            return {std::nullopt, "This would exceed the balance limit. Try a smaller amount."};
        creditAfter = balance + amount;
    }

    Transaction tx{transactionId(ledger.size() + 1), action,
                   {debitId, amount}, {creditId, amount}};
    Outcome result{Receipt{tx, incoming ? creditAfter : debitAfter}, ""};

    // No other thread can see these changes until the save succeeds.
    ledger.push_back({tx, debitAfter, creditAfter});
    if (debit != accounts.end()) debit->second.details.balance = debitAfter;
    if (credit != accounts.end()) credit->second.details.balance = creditAfter;
    if (!save()) {
        if (debit != accounts.end()) debit->second.details.balance += amount;
        if (credit != accounts.end()) credit->second.details.balance -= amount;
        ledger.pop_back();
        return {std::nullopt, "Could not save. Balances are unchanged. Check the data folder."};
    }
    return result;
}

std::optional<std::vector<Receipt>> Accounts::history(const std::string& id,
                                                       const std::string& pin) {
    std::lock_guard<std::mutex> lock(mutex);
    if (!unlockLocked(id, pin)) return std::nullopt;
    const auto owner = trim(id);
    std::vector<Receipt> receipts;
    for (const Record& record : ledger) {
        const auto& tx = record.transaction;
        if (tx.debit.accountId == owner)
            receipts.push_back({tx, record.debitBalanceAfter});
        else if (tx.credit.accountId == owner)
            receipts.push_back({tx, record.creditBalanceAfter});
    }
    return receipts;
}
