#include "core/Accounts.hpp"
#include <cassert>
#include <iostream>
#include <limits>

void rejected(const Outcome& outcome) {
    assert(!outcome.receipt && !outcome.error.empty());
}

// Replay entries in order. A receipt must preserve its original balance
// even after more transactions have changed the live account.
void reconcile(Accounts& bank, const std::string& id, const std::string& pin,
               std::size_t expectedCount) {
    auto history = bank.history(id, pin);
    assert(history && history->size() == expectedCount);
    MinorUnits balance = 0;
    for (const auto& receipt : *history) {
        const auto& tx = receipt.transaction;
        assert(tx.debit.amount > 0 && tx.debit.amount == tx.credit.amount);
        assert(tx.debit.accountId != tx.credit.accountId);
        if (tx.debit.accountId == id) {
            assert(balance >= tx.debit.amount);
            balance -= tx.debit.amount;
        } else {
            assert(tx.credit.accountId == id);
            balance += tx.credit.amount;
        }
        assert(receipt.balanceAfter == balance);
    }
    assert(bank.unlock(id, pin).value().balance == balance);
}

int main() {
    Accounts bank;
    auto a = bank.create("Asha", "0042").id;
    auto b = bank.create("Ravi", "1337", "0").id;
    assert(bank.history(a, "0042").value().empty());
    assert(!bank.history(b, "0000"));
    rejected(bank.deposit(a, "9999", 100));
    rejected(bank.deposit(a, "0042", 0));
    rejected(bank.withdraw(a, "0042", -1));

    auto deposit = bank.deposit(a, "0042", 10000).receipt.value();
    assert(deposit.transaction.id == "TXN000001");
    assert(deposit.transaction.action == Action::Deposit);
    assert(deposit.transaction.debit.accountId == "CASH");
    assert(deposit.balanceAfter == 10000);
    auto withdrawal = bank.withdraw(a, "0042", 2000).receipt.value();
    assert(withdrawal.transaction.id == "TXN000002");
    assert(withdrawal.transaction.action == Action::Withdrawal);
    assert(withdrawal.transaction.credit.accountId == "CASH");
    assert(withdrawal.balanceAfter == 8000);
    std::cout << "PASS: deposit and withdrawal against CASH\n";

    rejected(bank.withdraw(a, "0042", 8001));
    rejected(bank.withdraw(a, "1234", 1));
    rejected(bank.transfer(a, "0042", " " + a, 1));
    rejected(bank.transfer(a, "0042", "ACC9999", 1));
    rejected(bank.transfer(a, "0042", "CASH", 1));
    rejected(bank.transfer("ACC9999", "0042", b, 1));
    rejected(bank.transfer(a, "9999", b, 1));
    rejected(bank.transfer(a, "0042", b, 0));
    rejected(bank.transfer(a, "0042", b, -1));
    auto failure = bank.transfer(a, "0042", b, 8001);
    rejected(failure);
    assert(bank.unlock(a, "0042").value().balance == 8000);
    assert(bank.unlock(b, "1337").value().balance == 0);
    reconcile(bank, a, "0042", 2);
    reconcile(bank, b, "1337", 0);
    std::cout << "PASS: rejected requests preserve balances and history\n"
              << failure.error << '\n';

    auto sent = bank.transfer(a, "0042", b, 3050).receipt.value();
    auto received = bank.history(b, "1337").value().at(0);
    const auto& tx = sent.transaction;
    assert(tx.action == Action::Transfer && tx.id == "TXN000003");
    assert(tx.debit.accountId == a && tx.credit.accountId == b);
    assert(tx.debit.amount == 3050 && received.transaction.id == tx.id);
    assert(sent.balanceAfter == 4950 && received.balanceAfter == 3050);
    assert(sent.balanceAfter + received.balanceAfter == 8000);
    std::cout << tx.id << " | " << a << " -> " << b << " | " << formatINR(tx.debit.amount)
              << " | sender balance " << formatINR(sent.balanceAfter) << '\n';

    auto full = bank.create("Meera", "5050", "92233720368547758.07").id;
    auto opening = bank.history(full, "5050").value().at(0);
    assert(opening.transaction.action == Action::OpeningDeposit);
    assert(opening.transaction.id == "TXN000004");
    assert(opening.balanceAfter == std::numeric_limits<MinorUnits>::max());
    rejected(bank.deposit(full, "5050", 1));
    rejected(bank.transfer(a, "0042", full, 1));
    reconcile(bank, full, "5050", 1);
    reconcile(bank, a, "0042", 3);
    std::cout << "PASS: opening deposit and overflow protection\n";

    auto back = bank.transfer(b, "1337", a, 3050).receipt.value();
    assert(back.balanceAfter == 0 && back.transaction.id == "TXN000005");
    assert(bank.withdraw(a, "0042", 8000).receipt.value().balanceAfter == 0);
    reconcile(bank, a, "0042", 5);
    reconcile(bank, b, "1337", 2);
    std::cout << "PASS: paired entries, private history and balance reconciliation\n";
}
