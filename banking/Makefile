CXXFLAGS ?= -O2 -Wall -Wextra -Wpedantic
CPPFLAGS ?=
LDFLAGS ?=
LDLIBS ?= -lsqlite3 -lcrypto
PYTHON ?= python3

.PHONY: all test clean
all: ledger_bank

ledger_bank: main.cpp bank.cpp bank.hpp
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++20 main.cpp bank.cpp $(LDFLAGS) $(LDLIBS) -o $@

test: ledger_bank
	$(PYTHON) test_bank.py ./ledger_bank

clean:
	$(RM) ledger_bank
