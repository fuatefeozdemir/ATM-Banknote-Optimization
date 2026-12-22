#pragma once
#include "models/Models.hpp"
namespace atm {
struct Lookup {
    std::vector<int> input, sorted, probes;
    size_t comparisons{}, swaps{};
    int start{};
};
DispenseResult greedy(const CashBox &, int, bool bounded = true, Trace *trace = nullptr,
                      Lookup *lookup = nullptr);
} // namespace atm
