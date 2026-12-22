#pragma once
#include "models/Models.hpp"
namespace atm {
DispenseResult dp(const CashBox &, int, bool bounded = true, Policy policy = Policy::Minimum,
                  Trace *trace = nullptr, Trace *path = nullptr);
}
