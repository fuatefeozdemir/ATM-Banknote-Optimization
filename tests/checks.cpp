#include "algorithms/DpSolver.hpp"
#include "algorithms/GreedySolver.hpp"
#include "algorithms/SortSearch.hpp"
#include <iostream>
#include <stdexcept>
using namespace atm;
#define CHECK(x)                                                                                        \
    do {                                                                                                \
        if (!(x))                                                                                       \
            throw std::runtime_error(#x);                                                               \
    } while (false)
int main() {
    Trace path;
    for (bool bounded : {true, false}) {
        for (int amount = 1; amount <= 150; ++amount) {
            auto r = dp({{50, 1}, {20, 3}, {10, 2}}, amount, bounded, Policy::Minimum, nullptr, &path);
            int left = amount, units = 0;
            for (auto e : path) {
                CHECK(e.before == left && e.after == left - e.value * e.units && e.after >= 0);
                left = e.after;
                units += e.units;
            }
            CHECK((r.ok && !left && units == r.count) || (!r.ok && path.empty()));
        }
    }
    Trace trace;
    CashBox sample{{50, 40}, {20, 80}};
    CHECK(!greedy(sample, 60, true, &trace).ok && trace.size() == 2 && trace.back().after == 10);
    CHECK(dp(sample, 60, true, Policy::Minimum, &trace).count == 3 && trace.size() == 4 &&
          trace[2].after == 60 && trace[2].count == 3 && trace.back().after == 40);
    CHECK(dp(sample, 60, false, Policy::Minimum, &trace).count == 3 && trace.back().after == 60);
    CHECK(greedy(sample, 50).notes[1].stock == 0);
    std::vector<int> a{4, 1, 2, 1, 5, 4};
    quickSort(a);
    CHECK((a == std::vector<int>{1, 1, 2, 4, 4, 5}));
    CHECK(binarySearch(a, 2) == 2 && binarySearch(a, 3) == 6);
    CHECK(lowerBound(a, 4) == 3 && upperBound(a, 4) == 5);
    quickSort(a, std::greater<>{});
    CHECK(a.front() == 5 && a.back() == 1);
    CashBox b{{50, 1}, {20, 3}};
    CHECK(!greedy(b, 60).ok && dp(b, 60).notes[1].stock == 3);
    CHECK(!dp(b, 80).ok && dp(b, 80, false).count == 4);
    CHECK(!dp(b, 11).ok && !dp(b, 0).ok);
    CHECK(greedy(b, 100, false).count == 2);
    CHECK(dp({{20, 1}, {10, 20}}, 20, true, Policy::Balance).count == 2);
    for (int i = 0; i <= 6; ++i)
        for (int j = 0; j <= 8; ++j)
            for (int x = 1; x <= 90; ++x) {
                int expected = 999;
                for (int u = 0; u <= i; ++u)
                    for (int v = 0; v <= j; ++v)
                        if (6 * u + 10 * v == x && u + v < expected)
                            expected = u + v;
                auto r = dp({{6, i}, {10, j}}, x);
                CHECK(r.ok == (expected != 999));
                if (r.ok) {
                    int u = r.notes[0].stock, v = r.notes[1].stock;
                    CHECK(u <= i && v <= j && 6 * u + 10 * v == x && r.count == expected);
                }
            }
    std::cout << "OK\n";
}
