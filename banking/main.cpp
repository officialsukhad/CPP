#include "bank.hpp"

#include <charconv>
#include <csignal>
#include <iostream>
#include <optional>
#include <string>
#include <string_view>

#include <openssl/crypto.h>
#include <sys/stat.h>
#include <termios.h>
#include <unistd.h>

namespace {

using ledger::Action;
using ledger::Bank;
using ledger::Id;
using ledger::Kind;
using ledger::RuleError;
using ledger::money;

constexpr std::string_view usage =
    "Usage: ledger_bank [--db PATH] [--audit]\n"
    "  --db PATH   Use this SQLite file (default: ledger_bank.sqlite3)\n"
    "  --audit     Check the existing database and reconcile its ledger\n";

struct EndOfInput {};

volatile std::sig_atomic_t echoDisabled = 0;
termios originalTerminal{};

void restoreOnSignal(int signal) {
    if (echoDisabled) {
        tcsetattr(STDIN_FILENO, TCSANOW, &originalTerminal);
    }
    _exit(128 + signal);
}

class HiddenInput {
public:
    HiddenInput() {
        if (!isatty(STDIN_FILENO)) {
            return;
        }
        if (tcgetattr(STDIN_FILENO, &originalTerminal) != 0) {
            throw std::runtime_error("Could not read terminal settings.");
        }
        auto hidden = originalTerminal;
        hidden.c_lflag &= static_cast<tcflag_t>(~ECHO);
        hidden.c_cc[VSUSP] = _POSIX_VDISABLE;
        echoDisabled = 1;
        if (tcsetattr(STDIN_FILENO, TCSANOW, &hidden) != 0) {
            echoDisabled = 0;
            throw std::runtime_error("Could not hide password input.");
        }
    }

    ~HiddenInput() {
        if (echoDisabled) {
            tcsetattr(STDIN_FILENO, TCSANOW, &originalTerminal);
            echoDisabled = 0;
            std::cout << '\n';
        }
    }

    HiddenInput(const HiddenInput&) = delete;
    HiddenInput& operator=(const HiddenInput&) = delete;
};

struct Password {
    std::string value;
    ~Password() { OPENSSL_cleanse(value.data(), value.size()); }
};

void read(std::string_view prompt, std::string& line) {
    std::cout << prompt << std::flush;
    if (!std::getline(std::cin, line)) {
        throw EndOfInput{};
    }
    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }
}

std::string ask(std::string_view prompt) {
    std::string line;
    read(prompt, line);
    return line;
}

void askPassword(std::string_view prompt, Password& password) {
    const HiddenInput hidden;
    read(prompt, password.value);
}

Id askAccount(std::string_view prompt) {
    const auto value = ask(prompt);
    Id account = 0;
    const char* end = value.data() + value.size();
    const auto parsed = std::from_chars(value.data(), end, account);
    if (parsed.ec != std::errc{} || parsed.ptr != end || account <= 1) {
        throw RuleError("Enter a customer account number.");
    }
    return account;
}

void display(const ledger::Account& account) {
    std::cout << '#' << account.id << "  " << account.label << " (" << account.kind << ")  "
              << money(account.balance) << (account.closed ? "  [closed]" : "") << '\n';
}

void showStatement(Bank& bank, Id customer) {
    const auto account = askAccount("Account number: ");
    const auto statement = bank.statement(customer, account);
    display(statement.account);
    if (statement.entries.empty()) {
        std::cout << "No transactions yet.\n";
        return;
    }
    std::cout << "Latest 30 entries (newest first, UTC)\n";
    for (const auto& entry : statement.entries) {
        std::cout << "  #" << entry.reference << "  " << entry.time << "  " << entry.action
                  << "  " << money(entry.change) << "  balance " << money(entry.balance);
        if (entry.counterparty) {
            std::cout << (entry.change < 0 ? "  to #" : "  from #") << *entry.counterparty;
        }
        if (!entry.memo.empty()) {
            std::cout << "  | " << entry.memo;
        }
        std::cout << '\n';
    }
}

void makePosting(Bank& bank, Id customer, Action action) {
    const auto account = askAccount(action == Action::Transfer ? "From account: " : "Your account: ");
    const auto recipient = action == Action::Transfer ? askAccount("To account: ") : 0;
    const auto amount = ledger::parseAmount(ask("Amount (USD): "));
    const auto memo = ask("Memo (optional): ");
    const auto reference = bank.post(customer, action, account, recipient, amount, memo);
    std::cout << "Posted " << money(amount) << "  |  receipt #" << reference << '\n';
}

void signUp(Bank& bank) {
    const auto username = ask("New username: ");
    Password password;
    Password confirmation;
    askPassword("New password (12–128 bytes): ", password);
    askPassword("Repeat password: ", confirmation);
    if (password.value != confirmation.value) {
        throw RuleError("Passwords did not match.");
    }
    bank.registerCustomer(username, password.value);
    std::cout << "Profile created. Use login to sign in.\n";
}

std::optional<Id> signIn(Bank& bank) {
    const auto username = ask("Username: ");
    Password password;
    askPassword("Password: ", password);
    auto customer = bank.authenticate(username, password.value);
    std::cout << (customer ? "Signed in. Type help for account commands.\n"
                          : "Invalid username or password.\n");
    return customer;
}

void customerCommand(Bank& bank, Id customer, std::string_view command) {
    if (command == "help") {
        std::cout << "  accounts   List your balances and account numbers\n"
                     "  open       Open a checking or savings account\n"
                     "  close      Close an account with a zero balance\n"
                     "  deposit    Add simulated funds\n"
                     "  withdraw   Remove simulated funds\n"
                     "  transfer   Send to another account number\n"
                     "  statement  View recent activity and running balances\n"
                     "  logout     End your session\n"
                     "  quit       Exit Ledger Bank\n";
    } else if (command == "accounts") {
        const auto accounts = bank.accounts(customer);
        if (accounts.empty()) {
            std::cout << "No accounts. Use open to create one.\n";
        }
        for (const auto& account : accounts) {
            display(account);
        }
    } else if (command == "open") {
        const auto kind = ask("Type (checking/savings): ");
        if (kind != "checking" && kind != "savings") {
            throw RuleError("Choose checking or savings.");
        }
        const auto label = ask("Account label: ");
        const Id account = bank.openAccount(customer,
            kind == "checking" ? Kind::Checking : Kind::Savings, label);
        std::cout << "Opened account #" << account << ".\n";
    } else if (command == "close") {
        const auto account = askAccount("Account number: ");
        if (ask("Type yes to close it: ") == "yes") {
            bank.closeAccount(customer, account);
            std::cout << "Account closed. Its statement remains available.\n";
        }
    } else if (command == "deposit") {
        makePosting(bank, customer, Action::Deposit);
    } else if (command == "withdraw") {
        makePosting(bank, customer, Action::Withdrawal);
    } else if (command == "transfer") {
        makePosting(bank, customer, Action::Transfer);
    } else if (command == "statement") {
        showStatement(bank, customer);
    } else {
        std::cout << "Unknown command. Type help.\n";
    }
}

void console(Bank& bank) {
    std::cout << "\n"
                 "  +------------------------------+\n"
                 "  |  << GPT >>    L E D G E R    |\n"
                 "  |               B A N K        |\n"
                 "  +------------------------------+\n"
                 "  Built by ChatGPT  /  USD banking simulator\n"
                 "  Commands: register, login, help, quit\n\n";
    std::optional<Id> customer;
    while (true) {
        const auto command = ask(customer ? "bank> " : "guest> ");
        if (command == "quit") {
            return;
        }
        if (command.empty()) {
            continue;
        }
        try {
            if (customer && command == "logout") {
                customer.reset();
                std::cout << "Signed out.\n";
            } else if (customer) {
                customerCommand(bank, *customer, command);
            } else if (command == "register") {
                signUp(bank);
            } else if (command == "login") {
                customer = signIn(bank);
            } else {
                std::cout << "Commands: register, login, help, quit\n";
            }
        } catch (const RuleError& error) {
            std::cout << error.what() << '\n';
        }
    }
}

}  // namespace

int main(int argc, char* argv[]) {
    std::filesystem::path path = "ledger_bank.sqlite3";
    bool audit = false;
    bool customPath = false;
    for (int i = 1; i < argc; ++i) {
        const std::string_view arg = argv[i];
        if (arg == "--help" && argc == 2) {
            std::cout << usage;
            return 0;
        }
        if (arg == "--db" && !customPath && i + 1 < argc &&
            !std::string_view(argv[i + 1]).empty() && !std::string_view(argv[i + 1]).starts_with("--")) {
            path = argv[++i];
            customPath = true;
        } else if (arg == "--audit" && !audit) {
            audit = true;
        } else {
            std::cerr << usage;
            return 2;
        }
    }

    umask(0077);
    std::signal(SIGINT, restoreOnSignal);
    std::signal(SIGTERM, restoreOnSignal);
    std::signal(SIGHUP, restoreOnSignal);
    std::signal(SIGQUIT, restoreOnSignal);
    try {
        Bank bank(path, audit);
        if (audit) {
            const auto result = bank.audit();
            std::cout << "Audit passed: " << result.customers << " customers, " << result.accounts
                      << " accounts, " << result.postings << " postings.\n";
        } else {
            console(bank);
        }
    } catch (const EndOfInput&) {
        std::cout << '\n';
    } catch (const std::exception& error) {
        std::cerr << "Ledger Bank: " << error.what() << '\n';
        return 1;
    }
}
