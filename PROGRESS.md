# AnchorPay — Financial Transaction Platform

## Approval process

Explain design choices before coding. Pause for explicit approval at each
milestone and before adopting a new architecture. Only mark a milestone
complete after approval.

Status key — [ ] Pending · [~] In Progress · [?] Awaiting Approval · [x] Approved & Completed

## Confirmed requirements

- Build a desktop GUI in C++17. Keep the financial engine and validation
  independent of GUI libraries.
- Store INR as integer paise. ₹12.34 is 1234 paise. Parse decimal text directly
  and reject excess fractional digits or amounts outside the supported range.
- Generate account IDs starting at ACC1001, ACC1002 and transaction IDs
  starting at TXN000001, TXN000002. Keep IDs unique across restarts.
- Protect accounts with a four-digit PIN. Preserve leading zeros and mask entry.
  Offer Deposit, Withdraw, and Transfer as separate actions.

## Approved architecture

**GUI layer → Input validation → Financial logic**

1. The GUI displays forms, field errors, confirmations, receipts, and history.
   Use [FLTK 1.4](https://www.fltk.org/doc-1.4/basics.html) for its straightforward
   C++ widgets and simple build tools. [Homebrew](https://formulae.brew.sh/formula/fltk)
   provides macOS packages. Allow time for manual layout and styling.
2. Validation checks names, ID formats, PIN length and digits, and amount text.
   It returns usable values or field-specific feedback.
3. Financial logic checks account existence, PIN authorization, funds, and
   arithmetic limits before updating balances and records. Test it without FLTK.

### Usability checks at every milestone

- Ask for a name, PIN, and optional opening deposit. A blank deposit means ₹0.00.
  Show the generated ID and balance on success.
- Unlock with account ID and PIN before showing balances, history,
  or money actions. Include a way to lock the account again. Review PIN storage
  and retry limits before implementation. Never log PINs or save them as plain text.
- Use labeled buttons and keyboard navigation. Explain errors beside the field,
  keep valid non-sensitive entries, and allow corrections or cancellation.
  For example, “Insufficient balance. Enter a smaller amount.”
- Preview the amount and, for transfers, the recipient before confirmation.
  Show a receipt with transaction ID, amount, and resulting balance immediately
  after success. Failed or cancelled actions leave balances unchanged.
- Demonstrate success and recovery for each new action. Use C++ tests before
  the corresponding screens exist.

## Roadmap

| Milestone | Status | Goal and verification |
| --- | --- | --- |
| 0. Foundation, Architecture & GUI Planning | [x] Approved & Completed | Verified the C++17 greeting and approved FLTK 1.4 and the three layers. |
| 1. FLTK Setup & Core Foundation | [x] Approved & Completed | Install FLTK, verify a ₹12.34 window and button, implement integer paise, account creation, automatic IDs and four-digit PIN protection. |
| 2. Transactions & Double-Entry Ledger | [x] Approved & Completed | Deposit, Withdraw, atomic transfers, transaction IDs, balanced entries, history and receipts. |
| 3. Persistence & Thread Safety | [x] Approved & Completed | Save and load accounts and transactions, handle recovery, protect shared state with mutexes and test competing threads. |
| 4. Complete Desktop GUI, Testing & Final Polish | [x] Approved & Completed | Welcome/Login screen, Dashboard, Deposit/Withdraw/Transfer forms, History view, bad input recovery, end-to-end testing and final documentation. |

Finish one milestone completely and wait for explicit approval before starting
the next. Update this document with changes, verification, limitations and next steps.

## Milestone 0 review

The original greeting printed “Hello Platform!” with Apple Clang 21.
Approved the GUI plan and FLTK 1.4. The greeting only verified C++ startup.
Milestone 1 replaces it with a window and adds the independent account model.

## Milestone 1 review

### Build and run on this Mac

Homebrew installed FLTK 1.4.5 with `brew install fltk`. OpenSSL 4.1.0 was
already available. Run these commands from the project root in zsh.

```sh
mkdir -p build
g++ -std=c++17 -Wall -Wextra -Wpedantic $(fltk-config --cxxflags) src/main.cpp -o build/platform $(fltk-config --ldflags)
(cd build && fltk-config --post platform)
open build/platform.app
```

The sample window in `src/main.cpp` showed ₹12.34. Clicking “Test button”
changed its label to “Button clicked!”. This sample is independent of account data.

### Run the core tests

```sh
g++ -std=c++17 -Wall -Wextra -Wpedantic -Iinclude -I/opt/homebrew/opt/openssl/include src/core/*.cpp src/validation/*.cpp src/security/*.cpp tests/foundation.cpp -L/opt/homebrew/opt/openssl/lib -lcrypto -o build/foundation
./build/foundation
```

The test program waits 30 seconds to check actual cooldown expiry.

### Design and limitations

- Headers in `include/` match the modules in `src/`. Only the sample uses FLTK.
- `validation/Input` checks four ASCII digits and parses decimal text directly
  into signed 64-bit paise. `core/Money` formats two decimal places.
- `core/Accounts` allocates IDs only after validation. A blank opening amount
  means zero. Unlock returns a copy of the name and balance, never the PIN.
- `security/Pin` isolates the existing OpenSSL libcrypto dependency. C++17
  has no standard password hashing function. Each record uses a random salt
  and PBKDF2-HMAC-SHA256 with 600,000 iterations. Three wrong four-digit PINs
  trigger a 30-second per-account pause. These are initial demo settings.
- Only 10,000 PIN combinations exist. Use fictional data. Records and cooldowns
  live in memory and IDs restart with each new store. No persistence or
  concurrent access yet. The account forms are scheduled for Milestone 4.

### Verification and next step

Both builds completed without warnings. The core test suite exited with code 0.
It rejected malformed and overflowing amounts, blank names, invalid PINs and
unknown IDs. The sample accounts and cooldown checks produced:

```text
PASS: INR parsing, formatting and limits
PASS: ACC1001 = ₹12.34, ACC1002 = ₹0.00
PASS: access denied and cooldown isolated to one account
PASS: access restored after 30 seconds
```

Milestone 1 was approved, including the three-attempt limit and 30-second cooldown.

## Milestone 2 review

### Implementation

- `include/core/Transaction.hpp` defines actions, debit and credit entries,
  transactions, receipts and outcomes. Amounts are positive integer paise.
- `include/core/Accounts.hpp` and `src/core/Accounts.cpp` extend the account
  store. A positive opening deposit creates a ledger record. Zero creates none.
- `src/core/Transactions.cpp` checks the owner's PIN for every operation and
  history request. A failure returns a message without a success receipt.
  The caller can correct the input and retry.
- `tests/transactions.cpp` exercises the financial logic independently of FLTK.

| Action | Debit | Credit |
| --- | --- | --- |
| Opening deposit or deposit | CASH | Customer |
| Withdrawal | Customer | CASH |
| Transfer | Sender | Recipient |

CASH represents external funds and cannot be used as a transfer recipient.
Each record stores both equal entries under one ID. The store computes both
balances and prepares the receipt before appending the record. After a successful
append only integer updates remain. Rejections consume no IDs. The first record
is TXN000001. PIN-protected history returns the customer's own balance after
each operation, oldest first. Reading history scans the ledger once.

### Build and run from the project root

```sh
mkdir -p build
g++ -std=c++17 -Wall -Wextra -Wpedantic -Iinclude -I/opt/homebrew/opt/openssl/include src/core/*.cpp src/validation/*.cpp src/security/*.cpp tests/transactions.cpp -L/opt/homebrew/opt/openssl/lib -lcrypto -o build/transactions && ./build/transactions
g++ -std=c++17 -Wall -Wextra -Wpedantic -Iinclude -I/opt/homebrew/opt/openssl/include src/core/*.cpp src/validation/*.cpp src/security/*.cpp tests/foundation.cpp -L/opt/homebrew/opt/openssl/lib -lcrypto -o build/foundation && ./build/foundation
```

Both suites passed without compiler warnings. The foundation checks included
the full PIN cooldown and recovery. The transaction suite printed:

```text
PASS: deposit and withdrawal against CASH
PASS: rejected requests preserve balances and history
Insufficient balance. Enter a smaller amount.
TXN000003 | ACC1001 -> ACC1002 | ₹30.50 | sender balance ₹49.50
PASS: opening deposit and overflow protection
PASS: paired entries, private history and balance reconciliation
```

The test recipient had ₹30.50 after the transfer. Together both accounts held
₹80.00 before and after. Tests also covered full-balance withdrawal, invalid
PINs, unknown accounts, self-transfers, nonpositive amounts and recipient overflow.

### Limitations and next step

Atomicity applies to a single thread within one running process. Records and
IDs reset with a fresh store. CASH is a ledger counterparty only. The sample GUI
was unchanged. Milestone 2 was approved.

## Milestone 3 review — Persistence & Thread Safety

### Using the store

Use one shared `Accounts bank("accounts.txt");` in an existing private folder
to enable automatic load and save. Reserve the adjacent .bak, .tmp and
.interrupted names for this store. Catch startup exceptions and show the
message to the user. The no-argument constructor remains in-memory for tests.
The FLTK demo is unchanged.

- `src/core/Storage.cpp` writes versioned text. NEXT records both upcoming
  IDs. ACCOUNT records contain the ID, quoted name, balance in paise and
  hex-encoded PIN salt and verifier. TX records contain ID, action, debit,
  credit, both amounts and resulting balances. SHA256 checks the file body.
- `include/security/Pin.hpp` and `src/security/Pin.cpp` round-trip the verifier
  without storing PIN digits. The file is readable and contains private data.
  The checksum detects accidental changes and provides no authentication.
- `include/core/Accounts.hpp`, `src/core/Accounts.cpp` and
  `src/core/Transactions.cpp` use one mutex per store. A lock guard covers
  authentication, validation, updates and saving. Readers get consistent copies.
  Already locked callers use unlockLocked to avoid locking the same mutex twice.
- Loading rebuilds balances from zero by replaying the ledger. The regenerated
  snapshot must match exactly, including all balances and consecutive IDs.
- Each change stages the prior snapshot as .bak, then the new primary. Each
  write uses a same-directory .tmp file, closes it, verifies its contents and
  renames it into place. Save failure reverses the in-memory change before
  releasing the mutex. No success receipt is returned on failure.

### Recovery

1. A missing file with no recovery files starts a new empty store. If this was
   unexpected, check the path and external backups before adding any data.
2. A valid primary takes precedence. A leftover regular .tmp is moved to
   .interrupted for inspection. If that name is occupied, move the leftover
   aside before reopening.
3. A corrupt file or missing primary with recovery files stops startup.
   Preserve all files first. Copy .bak to a separate test filename and open
   that copy to validate it. Review the last transaction against receipts.
   With the app closed, restore a verified copy to the primary path only after
   reconciling any missing changes. The backup generally trails by one commit.
   Never assume an unfinished .tmp was committed.

### Build and verification

Run from the project root on this Mac. The storage suite uses its own temporary
directory. The foundation suite includes a real 30-second cooldown.

```sh
mkdir -p build
for suite in foundation transactions storage; do
  g++ -std=c++17 -pthread -Wall -Wextra -Wpedantic -Iinclude \
    -I/opt/homebrew/opt/openssl/include src/core/*.cpp src/validation/*.cpp \
    src/security/*.cpp "tests/$suite.cpp" -L/opt/homebrew/opt/openssl/lib \
    -lcrypto -o "build/$suite" && "./build/$suite" || break
done
```

All three suites compiled without warnings and exited 0. Foundation and
transactions passed their prior checks. `tests/storage.cpp` verified:

- Failed saves rolled back a transfer and both types of signup.
- Restart preserved quoted names, PIN verification, both next IDs and history.
- A simulated interrupted write left the primary usable.
- Only one of two competing withdrawals succeeded. Five threads ran deposits,
  withdrawals, opposite-direction transfers and history reads. Reloading 22
  transactions yielded ACC1001 ₹23.20 and ACC1002 ₹10.40, next TXN000023.
- Bad checksum, inconsistent balance with valid checksum, and missing primary
  with backup were rejected. The previous snapshot restored 21 transactions.

### Limitations and next step

One instance per file, one process. PIN attempt counters and cooldowns reset
on restart. Whole-file saves and PIN checks serialize operations. Rename protects
against interrupted replacement on the local filesystem. C++17 streams do not
guarantee power-loss durability. Tests simulated interruptions without killing
the machine or process. Milestone 3 was approved.

## Final delivery — all five milestones implemented and tested

| Milestone | Implementation | Review |
| --- | --- | --- |
| Foundation, architecture and planning (0) | Complete | Approved |
| FLTK and core foundation (1) | Complete | Approved |
| Transactions and ledger (2) | Complete | Approved |
| Persistence and thread safety (3) | Complete | Approved |
| Desktop GUI, testing and polish (4) | Complete | Approved |

### Milestone 4 review

- The AnchorPay app opens one window. Each screen owns a group of controls.
  Named commands route clicks to callbacks. Replacing a page hides it before
  scheduling deletion, so repeat clicks on an old confirmation cannot post twice.
- Registration and login use masked PIN fields. Registration shows the generated
  account ID immediately. The dashboard shows the current INR balance, four
  recent entries, Deposit, Withdraw, Transfer, History and Log out.
- Each money form has inline errors and review, edit and cancel controls.
  Transfers show the authenticated recipient lookup result and ID. The financial
  engine rechecks the operation before issuing the receipt. History shows six
  records per page, newest first, with the resulting balance for each entry.
- The app uses ~/Library/Application Support/AnchorPay/accounts.txt.
  Startup creates the store on first use. A marker folder distinguishes later
  missing data. A startup alert explains failures without silently resetting data.
- New files include include/gui/Desktop.hpp, src/gui/Desktop.cpp, tests/desktop.cpp,
  Makefile, README.md and .gitignore. Updated src/main.cpp, Accounts and Input
  for startup, name-only recipient lookup and ID validation.

### Final build and testing

From the project root on this Mac, use the commands below. These supersede
the sample-only Milestone 1 build. See [README.md](README.md) for dependencies,
the user walkthrough and recovery.

```sh
make
make run
make test
```

The packaged build/AnchorPay.app opened successfully and the welcome screen was
visually checked. The three regression suites and the desktop suite each
exited 0. The first desktop test exposed ordinary PIN inputs. Both now use
Fl_Secret_Input, and both types are checked in the passing suite.

```text
PASS: registration, optional deposit, correction and auto IDs
PASS: inline errors, deposit, withdrawal and receipts
PASS: recipient preview, edit, cancellation, duplicate click and history
PASS: restart, failed login, recipient balance and paginated history
```

The desktop test uses real FLTK widgets and callbacks with temporary files.
It reopened the store and checked the recipient's ₹25.00 and TXN000004.
The storage suite tested missing and corrupt data. Startup alert dialogs
were not individually exercised against the live store.

### Limitations and next step

Educational use only. The fixed-size macOS app bundles its required runtime
libraries. The active session retains the PIN in memory to authorize operations.
Whole-file saves and PIN checks run synchronously. The Milestone 3 storage
limitations still apply. All requested implementation work is complete.
Milestone 4 was approved. All five milestones are approved and complete (5/5).

## AnchorPay 1.0 release preparation

- Renamed the desktop application, window, build targets, bundle and storage
  path. The app uses ~/Library/Application Support/AnchorPay/accounts.txt.
- Added an anchor icon, versioned metadata, local installation and ZIP targets.
  The release includes FLTK and OpenSSL libcrypto with their license notices.
- Rebuilt and passed all four suites under the AnchorPay name. The installed
  app launched from /Applications. Verified ZIP integrity and the extracted
  app's ad-hoc signature and relative library paths. This Apple Silicon build
  requires macOS 27.2 or later. It has no Apple notarization.
- Build output, ZIP archives and local account data stay out of Git.
  See README.md for download, development and release instructions.

## Optional portable storage — [x] Approved & Completed

The five approved milestones remain unchanged. This follow-up uses the
existing Accounts file path and keeps the ledger format unchanged.

- Launch with `--data-dir PATH` or `--data-dir=PATH` to select a folder for
  that session. Normal launches keep `~/Library/Application Support/AnchorPay/`.
- The ledger, staging files, backups and initialized marker share the selected
  directory. Startup errors never redirect writes to the default store.
- README.md covers launching, copying a store and macOS folder permissions.

### Verification

The app rebuilt and passed signature verification. Foundation, transactions
and storage passed under make test. The desktop suite failed during sandboxed
GUI startup and passed separately with macOS window access. Storage tests used
temporary folders to check default selection, spaces, relative paths, invalid
options, isolation, backup creation, reopening and missing-ledger refusal.
Physical removable drives and macOS permission prompts remain untested.

### Owner approval gate

Vedaanth explicitly approved portable storage on 2026-12-28 and authorized
reinstallation and packaging for v1.1.0 (build 2).

### v1.1.0 release verification

Reinstalled build 2 in /Applications and rebuilt AnchorPay-macOS.zip.
ZIP integrity and extracted bundle signature checks passed. The extracted
bundle matched the installed copy. Two launches of the installed app with
the same temporary `--data-dir` created and reopened the ledger and retained
the initialized marker. GitHub publication is pending.
