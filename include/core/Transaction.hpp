#pragma once
#include "core/Money.hpp"
#include <optional>
#include <string>

enum class Action { OpeningDeposit, Deposit, Withdrawal, Transfer };

struct Entry {
    std::string accountId;
    MinorUnits amount;
};

// The two entries share one ID. Their amounts are always positive and equal.
struct Transaction {
    std::string id;
    Action action;
    Entry debit;
    Entry credit;
};

// A receipt only shows the requesting customer's balance at that moment.
struct Receipt {
    Transaction transaction;
    MinorUnits balanceAfter;
};

struct Outcome {
    std::optional<Receipt> receipt;
    std::string error;
};
