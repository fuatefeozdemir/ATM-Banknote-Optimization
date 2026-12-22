#pragma once
#include "models/Models.hpp"
namespace atm {
enum class SearchMode { FirstSolution, BranchAndBound };
DispenseResult searchNotes(const CashBox &, int, bool bounded, SearchMode, int budget = 50000);
} // namespace atm
