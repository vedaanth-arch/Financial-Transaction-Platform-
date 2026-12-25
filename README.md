# AnchorPay

**AnchorPay is an AI-built project.** Vedaanth, the project owner, initiated
the idea, directed development and reviewed and approved all five milestones.
AI wrote the implementation, tests and documentation under his direction.

AnchorPay is an educational financial simulator for macOS. Create local INR
accounts, transfer simulated money and inspect matching debit and credit
entries. Use fictional data and a disposable PIN. No real funds move.

## Download & Install

**Version 1.0 requires an Apple Silicon Mac running macOS 27.2 or later.**
The ZIP includes the FLTK and OpenSSL runtime libraries. No Homebrew,
compiler or separate library installation is needed.

1. Open [GitHub Releases](https://github.com/vedaanth-arch/Financial-Transaction-Platform-/releases)
   and download **AnchorPay-macOS.zip** under Assets. If the asset is missing,
   the binary has not been published yet.
2. Double-click the ZIP in Finder. Drag **AnchorPay.app** into **Applications**.
3. Open **AnchorPay** from Applications. Click **Create account** to begin.

**First launch and Gatekeeper.** This build is ad-hoc signed and has no Apple
notarization. If you trust the release, try right-click → **Open** in Finder.
If macOS still blocks it, follow [Apple’s Open Anyway instructions](https://support.apple.com/en-us/102445)
in **System Settings → Privacy & Security** after attempting to launch it.
Stop if macOS reports malware or a damaged download.

## Build from source

Developers need Xcode Command Line Tools (`xcode-select --install`) and
Homebrew. From the project root, run

```sh
brew install fltk openssl
make
make run
```

The Makefile uses g++ in C++17 mode and FLTK 1.4. It renders the icon, copies
the linked libraries and license notices into `build/AnchorPay.app`, rewrites
their paths and signs the bundle locally.

- `make install` copies it into /Applications or ~/Applications when necessary.
  Quit any running instance before reinstalling.
- `make release` packages the app as `AnchorPay-macOS.zip` in the project root.
  The architecture and minimum macOS version depend on the build Mac and
  libraries. Check them before publishing a new build.
- `make test` runs all four test suites. Use one live app instance at a time.

## Try the workflow

1. Click **Create account**, enter your name and a four-digit PIN. Leave the
   opening deposit blank for ₹0.00 or enter an amount such as 100.50.
2. Record the generated account ID. Choose **Go to dashboard**. Sign out with
   **Log out**. Create a second account to try transfers.
3. Sign in with an ID such as ACC1001 and the associated PIN. Three incorrect
   four-digit PINs trigger a 30-second pause for that account.
4. Choose **Deposit**, **Withdraw** or **Transfer**. Enter rupees without commas
   or the ₹ symbol. Use at most two decimal places. Correct mistakes in place.
5. Select **Review**. For transfers, verify the recipient's name and ID.
   **Edit details** preserves your entries. **Cancel** leaves balances unchanged.
   **Confirm** posts once and displays a receipt. Keep its transaction ID.
6. **History** lists entries newest first. Use **Older** and **Newer** for
   additional pages. Close and reopen the app to verify your saved balance.

## Files and recovery

The app uses `~/Library/Application Support/AnchorPay/accounts.txt`.
Finder's Go to Folder accepts that path with the filename removed.
A new installation creates an empty file. An empty directory named
`initialized` records that this location has already held a store.

- If startup reports missing or invalid data, close the application. Keep
  copies of the entire folder before investigating. Do not erase the marker.
- The .bak file usually contains the previous commit. Inspect the transaction
  IDs against your receipts. A .tmp or .interrupted file may be incomplete.
- To check a backup, use a copy in an isolated folder with the Accounts
  constructor as shown in tests/storage.cpp. Restore a verified copy as
  accounts.txt while the app is closed. Reconcile any missing transactions.
  The app checks the checksum and replays the ledger at startup.
- If a save fails, the change is rolled back. Check folder permissions and
  disk space before retrying.

The store is readable. PINs are salted and hashed. The checksum detects
accidental corruption. Files are not encrypted, four-digit PINs are weak,
and the signed-in process keeps the session PIN in memory. Cooldowns reset
on restart. A single mutex serializes operations within one store. Concurrent
processes and power-loss durability are outside the design.

## Run tests

```sh
make test
```

Run from a graphical macOS session. The foundation test waits 30 seconds.
The storage and desktop suites use separate temporary directories. The latter
shows windows and invokes real widget callbacks with fictional data. Do not
type into the test windows. Run an individual suite with e.g.
`make build/desktop && ./build/desktop`.

## Code map

- src/main.cpp chooses the data path and handles startup failures.
- src/gui/Desktop.cpp creates screens and routes button callbacks.
- src/validation/Input.cpp checks text, PINs, IDs and decimal amounts.
- src/core contains accounts, money formatting, transactions and file storage.
- src/security/Pin.cpp isolates OpenSSL PIN verification.
- PROGRESS.md records decisions and results for all five milestones.
