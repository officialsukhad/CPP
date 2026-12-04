#include "bank.hpp"

#include <algorithm>
#include <array>
#include <charconv>
#include <span>

#include <openssl/crypto.h>
#include <openssl/evp.h>
#include <openssl/rand.h>

namespace ledger {
namespace {

constexpr Cents maxPosting = 100'000'000;
constexpr Cents maxBalance = 10'000'000'000;
constexpr Id treasury = 1;
constexpr int applicationId = 0x4c444742;
constexpr int passwordRounds = 600'000;
using Salt = std::array<unsigned char, 16>;
using Digest = std::array<unsigned char, 32>;

constexpr char schema[] = R"sql(
CREATE TABLE customers (
    id INTEGER PRIMARY KEY,
    username TEXT NOT NULL COLLATE NOCASE UNIQUE,
    salt BLOB NOT NULL CHECK(length(salt) = 16),
    digest BLOB NOT NULL CHECK(length(digest) = 32),
    rounds INTEGER NOT NULL CHECK(rounds BETWEEN 600000 AND 2000000)
) STRICT;

CREATE TABLE accounts (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    owner INTEGER REFERENCES customers(id),
    label TEXT NOT NULL,
    kind TEXT NOT NULL CHECK(kind IN ('treasury', 'checking', 'savings')),
    balance INTEGER NOT NULL DEFAULT 0,
    closed INTEGER NOT NULL DEFAULT 0 CHECK(closed IN (0, 1)),
    CHECK(
        (id = 1 AND kind = 'treasury' AND owner IS NULL AND closed = 0)
        OR
        (id > 1 AND kind <> 'treasury' AND owner IS NOT NULL
         AND balance BETWEEN 0 AND 10000000000 AND (closed = 0 OR balance = 0))
    )
) STRICT;
CREATE INDEX accounts_owner ON accounts(owner, id);
INSERT INTO accounts(id, label, kind) VALUES (1, 'Simulation treasury', 'treasury');

CREATE TABLE postings (
    id INTEGER PRIMARY KEY,
    debit INTEGER NOT NULL REFERENCES accounts(id),
    credit INTEGER NOT NULL REFERENCES accounts(id),
    amount INTEGER NOT NULL CHECK(amount BETWEEN 1 AND 100000000),
    action TEXT NOT NULL CHECK(
        (action = 'deposit' AND debit = 1 AND credit > 1)
        OR (action = 'withdrawal' AND debit > 1 AND credit = 1)
        OR (action = 'transfer' AND debit > 1 AND credit > 1)
    ),
    memo TEXT NOT NULL CHECK(length(memo) <= 80),
    occurred TEXT NOT NULL DEFAULT (strftime('%Y-%m-%dT%H:%M:%SZ', 'now')),
    CHECK(debit <> credit)
) STRICT;
CREATE INDEX postings_debit ON postings(debit, id);
CREATE INDEX postings_credit ON postings(credit, id);

CREATE TRIGGER apply_posting AFTER INSERT ON postings BEGIN
    SELECT RAISE(ABORT, 'Cannot post to a closed account')
        WHERE EXISTS (SELECT 1 FROM accounts WHERE id IN (NEW.debit, NEW.credit) AND closed = 1);
    UPDATE accounts SET balance = balance - NEW.amount WHERE id = NEW.debit;
    UPDATE accounts SET balance = balance + NEW.amount WHERE id = NEW.credit;
END;
CREATE TRIGGER postings_no_update BEFORE UPDATE ON postings BEGIN
    SELECT RAISE(ABORT, 'Ledger entries are append-only');
END;
CREATE TRIGGER postings_no_delete BEFORE DELETE ON postings BEGIN
    SELECT RAISE(ABORT, 'Ledger entries are append-only');
END;
PRAGMA user_version = 1;
PRAGMA application_id = 0x4c444742;
)sql";

void check(sqlite3* db, int result) {
    if (result != SQLITE_OK) {
        throw std::runtime_error(sqlite3_errmsg(db));
    }
}

void execute(sqlite3* db, const char* sql) {
    check(db, sqlite3_exec(db, sql, nullptr, nullptr, nullptr));
}

class Query {
public:
    Query(sqlite3* db, const char* sql) : db_(db) {
        sqlite3_stmt* statement = nullptr;
        const int result = sqlite3_prepare_v2(db, sql, -1, &statement, nullptr);
        statement_.reset(statement);
        check(db, result);
    }

    void bind(int index, std::int64_t value) {
        check(db_, sqlite3_bind_int64(statement_.get(), index, value));
    }

    void bind(int index, std::string_view text) {
        check(db_, sqlite3_bind_text(statement_.get(), index, text.empty() ? "" : text.data(),
                                    static_cast<int>(text.size()), SQLITE_TRANSIENT));
    }

    void bind(int index, std::span<const unsigned char> blob) {
        check(db_, sqlite3_bind_blob(statement_.get(), index, blob.data(),
                                    static_cast<int>(blob.size()), SQLITE_TRANSIENT));
    }

    bool next() {
        const int result = sqlite3_step(statement_.get());
        if (result == SQLITE_DONE || result == SQLITE_ROW) {
            return result == SQLITE_ROW;
        }
        check(db_, result);
        return false;
    }

    std::int64_t integer(int column) const {
        return sqlite3_column_int64(statement_.get(), column);
    }

    std::string text(int column) const {
        const auto* value = sqlite3_column_text(statement_.get(), column);
        const int size = sqlite3_column_bytes(statement_.get(), column);
        return value ? std::string(reinterpret_cast<const char*>(value), size) : std::string{};
    }

    template <std::size_t Size>
    void copyBlob(int column, std::array<unsigned char, Size>& buffer) const {
        const auto* blob = static_cast<const unsigned char*>(
            sqlite3_column_blob(statement_.get(), column));
        if (!blob || sqlite3_column_bytes(statement_.get(), column) != Size) {
            throw std::runtime_error("Invalid password data in database.");
        }
        std::copy_n(blob, Size, buffer.begin());
    }

private:
    sqlite3* db_;
    std::unique_ptr<sqlite3_stmt, decltype(&sqlite3_finalize)> statement_{nullptr, sqlite3_finalize};
};

class Transaction {
public:
    Transaction(sqlite3* db, bool write) : db_(db) {
        execute(db_, write ? "BEGIN IMMEDIATE" : "BEGIN");
    }

    ~Transaction() {
        if (active_) {
            sqlite3_exec(db_, "ROLLBACK", nullptr, nullptr, nullptr);
        }
    }

    Transaction(const Transaction&) = delete;
    Transaction& operator=(const Transaction&) = delete;

    void commit() {
        execute(db_, "COMMIT");
        active_ = false;
    }

private:
    sqlite3* db_;
    bool active_ = true;
};

bool letter(char ch) {
    return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z');
}

bool digit(char ch) {
    return ch >= '0' && ch <= '9';
}

bool validUsername(std::string_view name) {
    return name.size() >= 3 && name.size() <= 32 && letter(name.front())
        && std::all_of(name.begin(), name.end(), [](char ch) {
            return letter(ch) || digit(ch) || ch == '-' || ch == '_';
        });
}

bool printable(std::string_view text) {
    return std::all_of(text.begin(), text.end(), [](char ch) { return ch >= ' ' && ch <= '~'; });
}

Digest hashPassword(std::string_view password, const Salt& salt, int rounds) {
    Digest hash{};
    if (PKCS5_PBKDF2_HMAC(password.data(), static_cast<int>(password.size()), salt.data(),
                          static_cast<int>(salt.size()), rounds, EVP_sha256(),
                          static_cast<int>(hash.size()), hash.data()) != 1) {
        throw std::runtime_error("Could not hash password.");
    }
    return hash;
}

Account readAccount(const Query& query) {
    return {query.integer(0), query.text(1), query.text(2), query.integer(3),
            query.integer(4) != 0};
}

std::string_view actionName(Action action) {
    switch (action) {
        case Action::Deposit: return "deposit";
        case Action::Withdrawal: return "withdrawal";
        case Action::Transfer: return "transfer";
    }
    throw std::logic_error("Invalid posting action.");
}

}  // namespace

Bank::Bank(const std::filesystem::path& path, bool readOnly) {
    sqlite3* connection = nullptr;
    const int flags = readOnly ? SQLITE_OPEN_READONLY : SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE;
    const int result = sqlite3_open_v2(path.string().c_str(), &connection, flags, nullptr);
    db_.reset(connection);
    if (!db_) {
        throw std::runtime_error("Could not allocate a database connection.");
    }
    check(db_.get(), result);
    check(db_.get(), sqlite3_busy_timeout(db_.get(), 5000));
    execute(db_.get(), "PRAGMA foreign_keys = ON; PRAGMA trusted_schema = OFF");

    Transaction transaction(db_.get(), !readOnly);
    Query version(db_.get(), "PRAGMA user_version");
    version.next();
    const auto currentVersion = version.integer(0);
    version.next();
    Query application(db_.get(), "PRAGMA application_id");
    application.next();
    const auto currentApplication = application.integer(0);
    application.next();
    if (currentVersion == 0 && currentApplication == 0 && !readOnly) {
        Query tables(db_.get(), "SELECT 1 FROM sqlite_schema WHERE name NOT LIKE 'sqlite_%' LIMIT 1");
        if (tables.next()) {
            throw std::runtime_error("This database does not belong to Ledger Bank.");
        }
        execute(db_.get(), schema);
    } else if (currentVersion != 1 || currentApplication != applicationId) {
        throw std::runtime_error("This database is not a supported Ledger Bank database.");
    }
    transaction.commit();
}

void Bank::registerCustomer(std::string_view username, std::string_view password) {
    if (!validUsername(username)) {
        throw RuleError("Use 3–32 letters, digits, underscores or hyphens, starting with a letter.");
    }
    if (password.size() < 12 || password.size() > 128) {
        throw RuleError("Use a password between 12 and 128 bytes.");
    }
    Salt salt{};
    if (RAND_bytes(salt.data(), static_cast<int>(salt.size())) != 1) {
        throw std::runtime_error("Could not generate a password salt.");
    }
    const auto digest = hashPassword(password, salt, passwordRounds);
    Query insert(db_.get(), R"sql(
        INSERT INTO customers(username, salt, digest, rounds) VALUES (?, ?, ?, ?)
        ON CONFLICT(username) DO NOTHING
    )sql");
    insert.bind(1, username);
    insert.bind(2, salt);
    insert.bind(3, digest);
    insert.bind(4, passwordRounds);
    insert.next();
    if (sqlite3_changes(db_.get()) == 0) {
        throw RuleError("That username is already registered.");
    }
}

std::optional<Id> Bank::authenticate(std::string_view username, std::string_view password) {
    if (!validUsername(username) || password.size() > 128) {
        return std::nullopt;
    }
    Salt salt{};
    Digest stored{};
    Id customer = 0;
    int rounds = passwordRounds;
    {
        Query select(db_.get(), "SELECT id, salt, digest, rounds FROM customers WHERE username = ?");
        select.bind(1, username);
        if (select.next()) {
            customer = select.integer(0);
            select.copyBlob(1, salt);
            select.copyBlob(2, stored);
            const auto storedRounds = select.integer(3);
            if (storedRounds < passwordRounds || storedRounds > 2'000'000) {
                throw std::runtime_error("Invalid password settings in database.");
            }
            rounds = static_cast<int>(storedRounds);
        }
    }
    const auto candidate = hashPassword(password, salt, rounds);
    const bool matches = CRYPTO_memcmp(stored.data(), candidate.data(), stored.size()) == 0;
    return matches && customer > 0 ? std::optional{customer} : std::nullopt;
}

Id Bank::openAccount(Id customer, Kind kind, std::string_view label) {
    if (label.empty() || label.size() > 40 || !printable(label)) {
        throw RuleError("Use a label of 1–40 printable ASCII characters.");
    }
    Query insert(db_.get(), "INSERT INTO accounts(owner, kind, label) VALUES (?, ?, ?)");
    insert.bind(1, customer);
    insert.bind(2, kind == Kind::Checking ? "checking" : "savings");
    insert.bind(3, label);
    insert.next();
    return sqlite3_last_insert_rowid(db_.get());
}

Account Bank::ownedAccount(Id customer, Id account) {
    Query select(db_.get(), R"sql(
        SELECT id, label, kind, balance, closed FROM accounts WHERE id = ? AND owner = ?
    )sql");
    select.bind(1, account);
    select.bind(2, customer);
    if (!select.next()) {
        throw RuleError("Account not found in your profile.");
    }
    return readAccount(select);
}

void Bank::closeAccount(Id customer, Id account) {
    Transaction transaction(db_.get(), true);
    const auto current = ownedAccount(customer, account);
    if (current.closed || current.balance != 0) {
        throw RuleError("Only an open account with a zero balance can be closed.");
    }
    Query update(db_.get(), "UPDATE accounts SET closed = 1 WHERE id = ?");
    update.bind(1, account);
    update.next();
    transaction.commit();
}

std::vector<Account> Bank::accounts(Id customer) {
    Query select(db_.get(), R"sql(
        SELECT id, label, kind, balance, closed FROM accounts WHERE owner = ? ORDER BY id
    )sql");
    select.bind(1, customer);
    std::vector<Account> result;
    while (select.next()) {
        result.push_back(readAccount(select));
    }
    return result;
}

Id Bank::post(Id customer, Action action, Id account, Id recipient, Cents cents,
              std::string_view memo) {
    if (cents <= 0 || cents > maxPosting) {
        throw RuleError("Enter an amount from $0.01 through $1000000.00.");
    }
    if (memo.size() > 80 || !printable(memo)) {
        throw RuleError("Use at most 80 printable ASCII characters for the memo.");
    }
    if (action == Action::Transfer && (recipient <= treasury || recipient == account)) {
        throw RuleError("Choose a different customer account as the recipient.");
    }

    // Acquire the write lock before reading balances so concurrent sessions cannot overspend.
    Transaction transaction(db_.get(), true);
    const auto current = ownedAccount(customer, account);
    if (current.closed) {
        throw RuleError("This account is closed.");
    }
    if (action != Action::Deposit && current.balance < cents) {
        throw RuleError("Insufficient funds.");
    }
    if (action == Action::Deposit && current.balance > maxBalance - cents) {
        throw RuleError("This deposit would exceed the balance limit.");
    }
    if (action == Action::Transfer) {
        Query destination(db_.get(), "SELECT balance FROM accounts WHERE id = ? AND closed = 0");
        destination.bind(1, recipient);
        if (!destination.next()) {
            throw RuleError("The recipient account is unavailable.");
        }
        if (destination.integer(0) > maxBalance - cents) {
            throw RuleError("This transfer would exceed the recipient's balance limit.");
        }
    }

    const Id debit = action == Action::Deposit ? treasury : account;
    const Id credit = action == Action::Deposit ? account :
                      action == Action::Withdrawal ? treasury : recipient;
    Query insert(db_.get(), R"sql(
        INSERT INTO postings(debit, credit, amount, action, memo) VALUES (?, ?, ?, ?, ?)
    )sql");
    insert.bind(1, debit);
    insert.bind(2, credit);
    insert.bind(3, cents);
    insert.bind(4, actionName(action));
    insert.bind(5, memo);
    insert.next();
    const Id reference = sqlite3_last_insert_rowid(db_.get());
    transaction.commit();
    return reference;
}

Statement Bank::statement(Id customer, Id account) {
    Transaction transaction(db_.get(), false);
    Statement result{ownedAccount(customer, account), {}};
    Query select(db_.get(), R"sql(
        WITH movements AS (
            SELECT id, occurred, action, credit AS other, -amount AS change, memo
              FROM postings WHERE debit = ?1
            UNION ALL
            SELECT id, occurred, action, debit, amount, memo
              FROM postings WHERE credit = ?1
        ),
        running AS (
            SELECT *, sum(change) OVER (ORDER BY id ROWS UNBOUNDED PRECEDING) AS balance
              FROM movements
        )
        SELECT id, occurred, action, other, change, balance, memo
          FROM running ORDER BY id DESC LIMIT 30
    )sql");
    select.bind(1, account);
    while (select.next()) {
        const Id other = select.integer(3);
        result.entries.push_back({select.integer(0), select.text(1), select.text(2),
                                  other == treasury ? std::nullopt : std::optional{other},
                                  select.integer(4), select.integer(5), select.text(6)});
    }
    transaction.commit();
    return result;
}

Audit Bank::audit() {
    Transaction transaction(db_.get(), false);
    auto* db = db_.get();
    Query integrity(db, "PRAGMA integrity_check");
    if (!integrity.next() || integrity.text(0) != "ok" || integrity.next()) {
        throw std::runtime_error("SQLite integrity check failed.");
    }
    Query foreignKeys(db, "PRAGMA foreign_key_check");
    if (foreignKeys.next()) {
        throw std::runtime_error("A ledger row references a missing record.");
    }
    Query reconcile(db, R"sql(
        WITH deltas AS (
            SELECT debit AS account_id, id, -amount AS change FROM postings
            UNION ALL
            SELECT credit, id, amount FROM postings
        ),
        history AS (
            SELECT account_id, sum(change) OVER (
                PARTITION BY account_id ORDER BY id ROWS UNBOUNDED PRECEDING
            ) AS balance
            FROM deltas
        ),
        totals AS (
            SELECT account_id, sum(change) AS balance FROM deltas GROUP BY account_id
        )
        SELECT EXISTS(SELECT 1 FROM accounts WHERE id = 1),
               EXISTS(SELECT 1 FROM accounts a LEFT JOIN totals t ON t.account_id = a.id
                      WHERE a.balance <> coalesce(t.balance, 0)),
               EXISTS(SELECT 1 FROM history WHERE account_id > 1
                      AND balance NOT BETWEEN 0 AND 10000000000)
    )sql");
    if (!reconcile.next() || reconcile.integer(0) != 1 || reconcile.integer(1) != 0
                         || reconcile.integer(2) != 0) {
        throw std::runtime_error("Ledger reconciliation failed.");
    }
    reconcile.next();
    Query counts(db, R"sql(
        SELECT (SELECT count(*) FROM customers),
               (SELECT count(*) FROM accounts WHERE id > 1),
               (SELECT count(*) FROM postings)
    )sql");
    counts.next();
    const Audit result{counts.integer(0), counts.integer(1), counts.integer(2)};
    counts.next();
    transaction.commit();
    return result;
}

Cents parseAmount(std::string_view text) {
    const auto point = text.find('.');
    const auto whole = text.substr(0, point);
    const auto fraction = point == std::string_view::npos ? std::string_view{} : text.substr(point + 1);
    Cents dollars = 0;
    if (whole.empty() || whole.size() > 7 || !std::all_of(whole.begin(), whole.end(), digit)
        || (point != std::string_view::npos && (fraction.empty() || fraction.size() > 2))
        || !std::all_of(fraction.begin(), fraction.end(), digit)) {
        throw RuleError("Enter dollars with up to two decimal places, for example 12.50.");
    }
    std::from_chars(whole.data(), whole.data() + whole.size(), dollars);
    Cents cents = dollars * 100;
    if (!fraction.empty()) {
        cents += (fraction.front() - '0') * 10;
        if (fraction.size() == 2) {
            cents += fraction.back() - '0';
        }
    }
    if (cents == 0 || cents > maxPosting) {
        throw RuleError("Enter an amount from $0.01 through $1000000.00.");
    }
    return cents;
}

std::string money(Cents cents) {
    const auto magnitude = cents < 0 ? static_cast<std::uint64_t>(-(cents + 1)) + 1
                                     : static_cast<std::uint64_t>(cents);
    const auto remainder = magnitude % 100;
    return std::string(cents < 0 ? "-$" : "$") + std::to_string(magnitude / 100)
           + (remainder < 10 ? ".0" : ".") + std::to_string(remainder);
}

}  // namespace ledger
