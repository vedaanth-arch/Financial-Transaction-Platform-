#include "core/Accounts.hpp"
#include "validation/Input.hpp"
#include <stdexcept>

Creation Accounts::create(const std::string& name, const std::string& pin,
                          const std::string& openingDeposit) {
    std::lock_guard<std::mutex> lock(mutex);
    const auto owner = trim(name);
    if (owner.empty()) return {"", "Enter your name."};
    if (owner.find_first_of("\r\n") != std::string::npos)
        return {"", "Enter your name on one line."};
    if (!validPin(pin)) return {"", "Enter exactly four PIN digits."};

    // Only the opening deposit is optional. Blank means zero here.
    const auto text = trim(openingDeposit);
    const auto amount = parseINR(text.empty() ? "0" : text);
    if (!amount) return {"", "Enter a non-negative amount such as 12.34."};

    // IDs are consecutive because accounts cannot be deleted.
    const auto id = "ACC" + std::to_string(1001 + accounts.size());
    try {
        accounts.emplace(id, Account{{owner, 0}, Pin(pin)});
    } catch (const std::runtime_error& error) {
        return {"", error.what()};
    }
    // Opening funds follow the same ledger rules as later deposits.
    // Remove the new account if its opening record cannot be created.
    if (*amount > 0) {
        try {
            auto opening = post(Action::OpeningDeposit, id, *amount);
            if (!opening.receipt) {
                accounts.erase(id);
                return {"", opening.error};
            }
        } catch (...) {
            accounts.erase(id);
            throw;
        }
    }
    // A positive opening amount was already saved by post().
    if (*amount == 0 && !save()) {
        accounts.erase(id);
        return {"", "Could not save the account. Check the data folder."};
    }
    return {id, ""};
}

std::optional<AccountView> Accounts::unlock(const std::string& id, const std::string& pin) {
    std::lock_guard<std::mutex> lock(mutex);
    return unlockLocked(id, pin);
}

// Transactions already hold the mutex when they check the PIN.
std::optional<AccountView> Accounts::unlockLocked(const std::string& id, const std::string& pin) {
    auto found = accounts.find(trim(id));
    if (found == accounts.end() || !validPin(pin)) return std::nullopt;

    auto& account = found->second;
    using Clock = std::chrono::steady_clock;
    if (Clock::now() < account.retryAfter) return std::nullopt;
    try {
        if (account.pin.matches(pin)) {
            account.failures = 0;
            return account.details;  // Only a copy leaves the account store.
        }
    } catch (const std::runtime_error&) {
        return std::nullopt;  // Never grant access if verification fails.
    }
    if (++account.failures == 3) {
        account.retryAfter = Clock::now() + std::chrono::seconds(30);
        account.failures = 0;
    }
    return std::nullopt;
}

std::optional<std::string> Accounts::recipientName(const std::string& owner,
        const std::string& pin, const std::string& recipient) {
    std::lock_guard<std::mutex> lock(mutex);
    if (!unlockLocked(owner, pin)) return std::nullopt;
    auto found = accounts.find(recipient);
    if (found == accounts.end()) return std::nullopt;
    return found->second.details.name;
}
