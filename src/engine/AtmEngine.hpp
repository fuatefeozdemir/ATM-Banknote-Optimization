#pragma once
#include "algorithms/DpSolver.hpp"
#include "algorithms/GreedySolver.hpp"
#include "algorithms/SearchSolver.hpp"
#include <array>
namespace atm {
CashBox profile(int id);
void debit(CashBox &, const DispenseResult &);
DispenseResult solve(const CashBox &, int, Policy, bool useGreedy, bool bounded = true);
struct Withdrawal {
    enum Method : size_t { Greedy, Minimum, Back, Branch, Count };
    int amount{};
    bool bounded = true;
    Lookup lookup;
    CashBox attempted;
    int remainder{};
    std::array<DispenseResult, Count> results;
    const DispenseResult &actual() const { return results[Minimum]; }
};
struct AtmEngine {
    Withdrawal withdraw(int amount, bool bounded = true);
    CashBox box = profile(0);
    std::vector<TransactionRecord> history;
    bool pay(int amount, Policy policy, bool useGreedy = false, bool bounded = true);
};
} // namespace atm
