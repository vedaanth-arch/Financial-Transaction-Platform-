#include "core/Accounts.hpp"
#include "validation/Input.hpp"
#include <openssl/sha.h>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace fs = std::filesystem;

namespace {
std::string checksum(const std::string& text) {
    unsigned char digest[SHA256_DIGEST_LENGTH];
    if (!SHA256(reinterpret_cast<const unsigned char*>(text.data()), text.size(), digest))
        throw std::runtime_error("Could not check the data file.");
    std::ostringstream out;
    out << std::hex << std::setfill('0');
    for (unsigned char byte : digest) out << std::setw(2) << int(byte);
    return out.str();
}

std::string readFile(const fs::path& path) {
    if (!fs::is_regular_file(fs::symlink_status(path)))
        throw std::runtime_error("Expected a regular account file.");
    std::ifstream input(path, std::ios::binary);
    std::ostringstream data;
    data << input.rdbuf();
    if (!input || !data) throw std::runtime_error("Cannot read the account file.");
    return data.str();
}

const char* label(Action action) {
    switch (action) {
        case Action::OpeningDeposit: return "OPEN";
        case Action::Deposit: return "DEPOSIT";
        case Action::Withdrawal: return "WITHDRAW";
        case Action::Transfer: return "TRANSFER";
    }
    throw std::runtime_error("Unknown action.");
}

void requireValid(bool valid) {
    if (!valid) throw std::runtime_error("Invalid snapshot.");
}
}

// Format version 1 uses integer paise and the existing PBKDF2 PIN settings.
std::string Accounts::snapshot() const {
    std::ostringstream out;
    out << "PLATFORM 1 INR\nNEXT ACC" << 1001 + accounts.size()
        << ' ' << transactionId(ledger.size() + 1) << '\n';
    for (const auto& [id, account] : accounts) {
        out << "ACCOUNT " << id << ' ' << std::quoted(account.details.name)
            << ' ' << account.details.balance << ' ' << account.pin.encoded() << '\n';
    }
    for (const auto& record : ledger) {
        const auto& tx = record.transaction;
        out << "TX " << tx.id << ' ' << label(tx.action)
            << " DEBIT " << tx.debit.accountId << ' ' << tx.debit.amount
            << " CREDIT " << tx.credit.accountId << ' ' << tx.credit.amount
            << " AFTER " << record.debitBalanceAfter << ' ' << record.creditBalanceAfter << '\n';
    }
    if (!out) throw std::runtime_error("Could not build snapshot.");
    const auto body = out.str();
    return body + "SHA256 " + checksum(body) + "\n";
}

void Accounts::restore(const std::string& data) {
    const auto footer = data.rfind("SHA256 ");
    requireValid(footer != std::string::npos);
    requireValid(data.substr(footer) == "SHA256 " + checksum(data.substr(0, footer)) + "\n");

    std::istringstream input(data.substr(0, footer));
    std::string line;
    std::getline(input, line);
    requireValid(line == "PLATFORM 1 INR");
    std::getline(input, line);  // NEXT is cross-checked after replay below.
    std::map<std::string, bool> active;
    while (std::getline(input, line)) {
        std::istringstream row(line);
        std::string type, id;
        requireValid(bool(row >> type >> id));
        if (type == "ACCOUNT") {
            std::string name, verifier;
            MinorUnits savedBalance;
            requireValid(bool(row >> std::quoted(name) >> savedBalance >> verifier));
            requireValid(!name.empty() && name == trim(name) && id != "CASH");
            // Start at zero. Transactions must explain every saved paise.
            requireValid(accounts.emplace(id, Account{{name, 0}, Pin::fromEncoded(verifier)}).second);
            continue;
        }

        std::string action, debit, from, credit, to;
        MinorUnits amount = 0, credited = 0;
        requireValid(type == "TX" && bool(row >> action >> debit >> from >> amount
                                              >> credit >> to >> credited));
        requireValid(amount > 0 && amount == credited);
        // Replay with the same financial checks as a live operation. The file
        // path stays empty until construction finishes, so replay never writes.
        Outcome result;
        if (action == "OPEN" || action == "DEPOSIT") {
            requireValid(from == "CASH" && accounts.count(to));
            if (action == "OPEN") requireValid(!active[to]);
            result = post(action == "OPEN" ? Action::OpeningDeposit : Action::Deposit, to, amount);
        } else if (action == "WITHDRAW") {
            requireValid(accounts.count(from) && to == "CASH");
            result = post(Action::Withdrawal, from, amount);
        } else {
            requireValid(action == "TRANSFER" && accounts.count(from) && accounts.count(to));
            result = post(Action::Transfer, from, amount, to);
        }
        requireValid(result.receipt.has_value());
        active[from] = active[to] = true;
    }
    for (std::size_t i = 0; i < accounts.size(); ++i)
        requireValid(accounts.count("ACC" + std::to_string(1001 + i)) == 1);

    // Exact comparison also checks NEXT, every TXN ID, both historical
    // balances, final balances, field labels and any trailing data.
    requireValid(snapshot() == data);
}

Accounts::Accounts(const fs::path& path) {
    if (path.empty()) throw std::invalid_argument("Choose an account file.");
    const auto target = fs::absolute(path);
    if (!fs::exists(fs::symlink_status(target))) {
        if (fs::exists(target.string() + ".bak") || fs::exists(target.string() + ".tmp")
            || fs::exists(target.string() + ".interrupted"))
            throw std::runtime_error("Account file missing. Inspect the backup and temporary file before restarting.");
        file = target;
        if (!save()) throw std::runtime_error("Cannot create the account file. Check the folder and permissions.");
        return;
    }
    try {
        lastSnapshot = readFile(target);
        restore(lastSnapshot);
    } catch (const std::exception&) {
        throw std::runtime_error("Cannot validate account data. Preserve the file and check the .bak copy before restoring.");
    }
    // A crash can leave an unfinished staging file. Preserve it for inspection.
    const fs::path pending = target.string() + ".tmp";
    const fs::path interrupted = target.string() + ".interrupted";
    if (fs::exists(fs::symlink_status(pending))) {
        if (!fs::is_regular_file(fs::symlink_status(pending)) ||
            fs::exists(fs::symlink_status(interrupted)))
            throw std::runtime_error("Move the leftover .tmp file aside before reopening.");
        fs::rename(pending, interrupted);
    }
    file = target;
}

namespace {
// Stage each complete file next to its destination so rename stays on one volume.
void replaceFile(const fs::path& temp, const fs::path& destination, const std::string& data) {
    if (fs::exists(fs::symlink_status(temp)))
        throw std::runtime_error("Staging path is occupied.");
    try {
        std::ofstream out(temp, std::ios::binary);
        out.exceptions(std::ios::failbit | std::ios::badbit);
        fs::permissions(temp, fs::perms::owner_read | fs::perms::owner_write);
        out << data;
        out.close();
        requireValid(readFile(temp) == data);
        fs::rename(temp, destination);
    } catch (...) {
        std::error_code ignored;
        fs::remove(temp, ignored);
        throw;
    }
}
}

bool Accounts::save() noexcept {
    if (file.empty()) return true;
    try {
        auto next = snapshot();
        const fs::path temp = file.string() + ".tmp";
        const fs::path backup = file.string() + ".bak";
        // Do not overwrite an externally changed file or follow a temp symlink.
        if (!lastSnapshot.empty() && readFile(file) != lastSnapshot) return false;
        if (!lastSnapshot.empty()) replaceFile(temp, backup, lastSnapshot);
        replaceFile(temp, file, next);
        lastSnapshot.swap(next);
        return true;
    } catch (const std::exception&) {
        return false;
    }
}
