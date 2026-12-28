# AnchorPay v1.1.0 — Portable local ledger storage

You can now choose where AnchorPay keeps its local account database. Use a
separate folder for a demo or take your simulated accounts and transaction
history with you on a removable drive. The database remains a local
`accounts.txt` file. There is no public database, server or automatic sync.

## Try it

Quit AnchorPay, then launch the installed app from Terminal.

```sh
/Applications/AnchorPay.app/Contents/MacOS/AnchorPay --data-dir "$HOME/AnchorPay Demo"
```

- Use the same path on each launch to reopen that ledger. The
  `--data-dir=PATH` form also works.
- Opening the app normally continues to use
  `~/Library/Application Support/AnchorPay/`. No migration is required.
- A new folder starts empty. To take existing data with you, quit the app
  and copy the entire folder, including backups and the `initialized` marker.
  Use one instance at a time and quit before disconnecting a drive.
- Pick a private, writable folder. macOS may request permission. If the
  selected store cannot be opened, AnchorPay reports the error without
  switching to your default ledger.

## macOS download

Download `AnchorPay-macOS.zip`, unzip it and drag AnchorPay.app into
Applications. Quit the previous version before replacing it. This Apple
Silicon build requires macOS 27.2 or later and includes its runtime libraries.
It is ad-hoc signed and has no Apple notarization.

AnchorPay is an educational simulator. Use fictional data and a disposable
PIN. The ledger is readable and no real funds move.

SHA-256 for `AnchorPay-macOS.zip` (build 2)

```text
1d4ccd1c5de94517861650b666000431787bc2619de31eac7fce075db06ad3fb
```
