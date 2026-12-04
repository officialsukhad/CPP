#ifndef LEDGER_BANK_HPP
#define LEDGER_BANK_HPP

#include <cstdint>
#include <filesystem>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#include <sqlite3.h>

namespace ledger {

using Id = std::int64_t;
using Cents = std::int64_t;

enum class Kind { Checking, Savings };
enum class Action { Deposit, Withdrawal, Transfer };

class RuleError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

struct Account {
    Id id;
    std::string label;
    std::string kind;
    Cents balance;
    bool closed;
};

struct Entry {
    Id reference;
    std::string time;
    std::string action;
    std::optional<Id> counterparty;
    Cents change;
    Cents balance;
    std::string memo;
};

struct Statement {
    Account account;
    std::vector<Entry> entries;
};

struct Audit {
    std::int64_t customers;
    std::int64_t accounts;
    std::int64_t postings;
};

class Bank {
public:
    Bank(const std::filesystem::path& path, bool readOnly);

    void registerCustomer(std::string_view username, std::string_view password);
    std::optional<Id> authenticate(std::string_view username, std::string_view password);
    Id openAccount(Id customer, Kind kind, std::string_view label);
    void closeAccount(Id customer, Id account);
    std::vector<Account> accounts(Id customer);
    Id post(Id customer, Action action, Id account, Id recipient, Cents cents,
            std::string_view memo);
    Statement statement(Id customer, Id account);
    Audit audit();

private:
    std::unique_ptr<sqlite3, decltype(&sqlite3_close)> db_{nullptr, sqlite3_close};
    Account ownedAccount(Id customer, Id account);
};

Cents parseAmount(std::string_view text);
std::string money(Cents cents);

}  // namespace ledger

#endif
