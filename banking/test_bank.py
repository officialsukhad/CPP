"""End-to-end ledger regression checks using a disposable database."""

import concurrent.futures
import hashlib
from pathlib import Path
import sqlite3
import subprocess
import sys
import tempfile
import unittest


BINARY = Path(sys.argv.pop(1)).resolve()
PASSWORD = "ledger-test-password"


class LedgerTest(unittest.TestCase):
    def setUp(self):
        self.directory = tempfile.TemporaryDirectory(prefix="ledger-test-")
        self.addCleanup(self.directory.cleanup)
        self.db = Path(self.directory.name) / "test.sqlite3"

    def run_bank(self, commands=(), *flags, code=0):
        result = subprocess.run(
            [BINARY, "--db", self.db, *flags],
            input="\n".join((*commands, "")),
            capture_output=True,
            text=True,
            timeout=15,
        )
        self.assertEqual(result.returncode, code, result.stdout + result.stderr)
        return result.stdout if code == 0 else result.stderr

    def login(self, name, *commands, code=0):
        return self.run_bank(("login", name, PASSWORD, *commands, "quit"), code=code)

    def register_accounts(self):
        self.run_bank(
            (
                "register", "Alice", PASSWORD, PASSWORD, "login", "alice", PASSWORD,
                "open", "checking", "Everyday", "open", "savings", "Rainy day", "logout",
                "register", "Bob", PASSWORD, PASSWORD, "login", "BOB", PASSWORD,
                "open", "checking", "Bob's wallet", "quit",
            )
        )

    def balances(self):
        with sqlite3.connect(self.db) as connection:
            balances = connection.execute(
                "SELECT id, balance FROM accounts ORDER BY id"
            ).fetchall()
            count = connection.execute("SELECT count(*) FROM postings").fetchone()[0]
            return dict(balances), count

    def test_customer_access_exact_amounts_and_restart(self):
        self.register_accounts()
        failed = self.run_bank(
            (
                "register", "ALICE", PASSWORD, PASSWORD,
                "login", "Alice", "incorrect password", "accounts", "quit",
            )
        )
        self.assertIn("already registered", failed)
        self.assertIn("Invalid username or password", failed)
        self.assertNotIn("Everyday", failed)

        posted = self.login(
            "Alice", "deposit", "2", "200.10", "Opening deposit",
            "withdraw", "2", "20.05", "Cash",
            "transfer", "2", "4", "75.35", "For Bob",
            "transfer", "2", "3", "4.70", "Savings",
            "accounts", "statement", "2",
        )
        self.assertIn("Everyday (checking)  $100.00", posted)
        self.assertIn("Rainy day (savings)  $4.70", posted)
        self.assertIn("balance $104.70  to #4  | For Bob", posted)

        denied = self.login(
            "Bob", "statement", "2", "withdraw", "2", "0.01", "",
            "transfer", "4", "999", "0.01", "",
            "withdraw", "4", "75.36", "",
            "transfer", "4", "4", "0.01", "",
            "deposit", "4", "0.001", "deposit", "4", "-1.00", "deposit", "4", "1000000.01",
            "close", "4", "yes",
            "open", "savings", "Empty", "close", "5", "yes",
            "deposit", "5", "1", "", "statement", "5", "statement", "4",
        )
        self.assertEqual(denied.count("Account not found in your profile"), 2)
        self.assertIn("recipient account is unavailable", denied)
        self.assertIn("Insufficient funds", denied)
        self.assertIn("different customer account", denied)
        self.assertEqual(denied.count("up to two decimal places"), 2)
        self.assertIn("through $1000000.00", denied)
        self.assertIn("open account with a zero balance", denied)
        self.assertIn("Empty (savings)  $0.00  [closed]", denied)
        self.assertIn("This account is closed", denied)
        self.assertIn("balance $75.35  from #2  | For Bob", denied)
        self.assertEqual(self.balances(), ({1: -18005, 2: 10000, 3: 470, 4: 7535, 5: 0}, 4))
        self.assertIn("2 customers, 4 accounts, 4 postings", self.run_bank((), "--audit"))
        self.assertEqual(self.db.stat().st_mode & 0o077, 0)

        with sqlite3.connect(self.db) as db:
            records = db.execute("SELECT salt, digest, rounds FROM customers ORDER BY id").fetchall()
        self.assertEqual(len(records), 2)
        self.assertNotEqual(records[0][0], records[1][0])
        for salt, digest, rounds in records:
            self.assertEqual(digest, hashlib.pbkdf2_hmac("sha256", PASSWORD.encode(), salt, rounds))

    def test_concurrent_transfers_and_failure_after_debit(self):
        self.register_accounts()
        self.login("Alice", "deposit", "2", "100", "")

        def transfer():
            return self.login("Alice", "transfer", "2", "4", "80.00", "Concurrent transfer")

        with concurrent.futures.ThreadPoolExecutor(max_workers=2) as workers:
            first = workers.submit(transfer)
            second = workers.submit(transfer)
            combined = first.result() + second.result()
        self.assertEqual(combined.count("Posted $80.00"), 1)
        self.assertEqual(combined.count("Insufficient funds"), 1)
        expected = ({1: -10000, 2: 2000, 3: 0, 4: 8000}, 2)
        self.assertEqual(self.balances(), expected)

        # Make the credit fail after the debit trigger has already run.
        with sqlite3.connect(self.db) as db:
            db.executescript(
                "CREATE TRIGGER fail_credit BEFORE UPDATE OF balance ON accounts "
                "WHEN NEW.id = 4 BEGIN SELECT RAISE(ABORT, 'simulated credit failure'); END;"
            )
        failed = self.login("Alice", "transfer", "2", "4", "1.23", "", code=1)
        self.assertIn("simulated credit failure", failed)
        self.assertEqual(self.balances(), expected)
        self.assertIn("Audit passed", self.run_bank((), "--audit"))

        with sqlite3.connect(self.db) as db:
            db.execute("DROP TRIGGER fail_credit")
            with self.assertRaisesRegex(sqlite3.IntegrityError, "append-only"):
                db.execute("UPDATE postings SET amount = 1 WHERE id = 1")
            with self.assertRaisesRegex(sqlite3.IntegrityError, "append-only"):
                db.execute("DELETE FROM postings WHERE id = 1")
            db.execute("UPDATE accounts SET balance = balance + 1 WHERE id = 4")
        self.assertIn("Ledger reconciliation failed", self.run_bank((), "--audit", code=1))

    def test_statement_keeps_running_balance_when_history_is_truncated(self):
        self.register_accounts()
        script = ("deposit", "3", "1", "") * 32
        output = self.login("Alice", *script, "statement", "3")
        statement = output.split("Latest 30 entries (newest first, UTC)")[1]
        self.assertEqual(statement.count("balance $"), 30)
        self.assertIn("balance $32.00", statement)
        self.assertIn("balance $3.00", statement)
        self.assertNotIn("balance $2.00", statement)

    def test_balance_cap_rejects_deposits_and_incoming_transfers(self):
        self.register_accounts()
        self.login("Alice", *(("deposit", "2", "1000000", "") * 100))
        self.login("Bob", "deposit", "4", "0.01", "")
        blocked_deposit = self.login("Alice", "deposit", "2", "0.01", "")
        blocked_transfer = self.login("Bob", "transfer", "4", "2", "0.01", "")
        self.assertIn("deposit would exceed the balance limit", blocked_deposit)
        self.assertIn("recipient's balance limit", blocked_transfer)
        self.assertEqual(self.balances(), ({1: -10000000001, 2: 10000000000, 3: 0, 4: 1}, 101))
        self.assertIn("101 postings", self.run_bank((), "--audit"))

    def test_audit_does_not_create_a_database_and_foreign_files_are_rejected(self):
        self.run_bank((), "--audit", code=1)
        self.assertFalse(self.db.exists())
        with sqlite3.connect(self.db) as unrelated:
            unrelated.execute("CREATE TABLE example (id INTEGER)")
        self.assertIn("does not belong to Ledger Bank", self.run_bank(("quit",), code=1))
        with sqlite3.connect(self.db) as unrelated:
            self.assertEqual(unrelated.execute("PRAGMA user_version").fetchone(), (0,))
            self.assertEqual(
                unrelated.execute("SELECT name FROM sqlite_schema").fetchall(), [("example",)]
            )


if __name__ == "__main__":
    unittest.main(verbosity=2)
