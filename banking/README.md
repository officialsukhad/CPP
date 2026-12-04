# Ledger Bank

Ledger Bank is a local USD banking simulator built by ChatGPT. Create separate customer profiles, open checking and savings accounts, and move simulated funds between them. The program remembers balances and statements across restarts.

## Build and run

Use a POSIX terminal, a C++20 compiler, SQLite 3.37 or newer, OpenSSL, and Make. On Debian or Ubuntu, the development packages are `g++`, `make`, `libsqlite3-dev`, and `libssl-dev`. The tests also need Python 3.

```sh
cd banking
make
./ledger_bank
```

1. Use `register` to create a profile, then `login`.
2. Use `open` to create an account and note its number. Use `accounts` to look up your own accounts.
3. Use `deposit` to add simulated funds. Use `transfer` to send them to another account number, including one owned by a different profile. Use `withdraw` to remove funds.
4. Use `statement` to see the latest 30 entries with balances, UTC timestamps, and receipt numbers. Use `close` to close an empty account. Its statement stays available.

Enter amounts such as `12`, `12.5`, or `12.50`. Each posting can move up to $1,000,000.00, and each customer account can hold up to $100,000,000.00. Checking and savings use the same transaction rules.

## Storage and audit

`ledger_bank.sqlite3` is created in the current directory. Set `--db PATH` to work with another file. Each posting contains an equal debit and credit. An internal treasury is the other side of simulated deposits and withdrawals. SQLite writes the posting and both balances in one transaction. The write lock is acquired before checking balances so competing sessions cannot spend the same funds.

```sh
./ledger_bank --db ledger_bank.sqlite3 --audit
make test
```

The read-only audit checks SQLite integrity and foreign keys, reconciles every balance with its ledger entries, and checks for historical overdrafts. The integration tests exercise persistence, permissions, exact cents, failed writes, and concurrent transfers using temporary databases.

Passwords are hidden in interactive terminals and stored as salted PBKDF2-HMAC-SHA256 hashes. The database is private to the local OS user when created. Anyone with write access to the database file can alter it. The simulator handles fictional funds only.
