#pragma once
#include <chrono>
#include <cstddef>
#include <vector>
namespace atm {
using Clock = std::chrono::steady_clock;
inline double elapsed(Clock::time_point t) {
    return std::chrono::duration<double, std::micro>(Clock::now() - t).count();
}
struct Denomination {
    int value, stock;
    bool operator==(const Denomination &) const = default;
};
using CashBox = std::vector<Denomination>;
enum class Policy { Minimum, Mixed, Balance };
// Yalnızca kararlar incelenirken doldurulur. Ölçüm çağrıları iz toplamaz.
struct Decision {
    int value, units, before, after, count;
};
using Trace = std::vector<Decision>;
struct Work {
    long long operations{}, updates{}, returns{}, pruned{};
    Work &operator+=(const Work &w) {
        operations += w.operations;
        updates += w.updates;
        returns += w.returns;
        pruned += w.pruned;
        return *this;
    }
};
struct DispenseResult {
    Work work;
    bool limited{};
    bool ok{};
    int count{};
    CashBox notes;
    double us{};
    std::size_t bytes{};
};
struct TransactionRecord {
    int id, amount, count, difference;
    double us;
    Policy policy;
    CashBox notes;
    bool bounded = true, usedGreedy = false;
};
struct SearchMetrics {
    double us{};
    std::size_t bytes{};
    int ok{}, optimal{}, limited{};
    double avg{}, gap{};
};
struct BenchmarkMetrics {
    SearchMetrics back, branch;
    Work work[4]{};
    bool bounded = true;
    int n{}, seed{}, greedyOK{}, dpOK{}, both{}, falseReject{}, optimal{};
    double commonG{}, commonD{};
    double greedyUs{}, dpUs{}, sortUs{}, searchUs{}, avgG{}, avgD{}, gap{}, rejectRate{};
    std::size_t greedyBytes{}, dpBytes{};
};
inline bool valid(const CashBox &b, int amount) {
    if (amount < 1 || amount > 100000 || b.empty() || b.size() > 16)
        return false;
    for (std::size_t i = 0; i < b.size(); ++i) {
        if (b[i].value <= 0 || b[i].stock < 0)
            return false;
        for (std::size_t j = 0; j < i; ++j)
            if (b[i].value == b[j].value)
                return false;
    }
    return true;
}
} // namespace atm
