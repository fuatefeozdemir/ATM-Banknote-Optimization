#include "SearchSolver.hpp"
#include "SortSearch.hpp"
namespace atm {
DispenseResult searchNotes(const CashBox &box, int amount, bool bounded, SearchMode mode, int budget) {
    auto start = Clock::now();
    DispenseResult result;
    if (!valid(box, amount))
        return result;
    CashBox path;
    for (auto d : box)
        if ((!bounded || d.stock) && d.value <= amount)
            path.push_back({d.value, 0});
    quickSort(path, [](auto a, auto b) { return a.value > b.value; });
    auto n = path.size();
    std::vector<int> limit(n), divisor(n + 1), capacity(n + 1);
    for (size_t i = n; i-- > 0;) {
        int v = path[i].value;
        limit[i] = amount / v;
        if (bounded)
            for (auto d : box)
                if (d.value == v && d.stock < limit[i])
                    limit[i] = d.stock;
        divisor[i] = gcd(v, divisor[i + 1]);
        capacity[i] = capacity[i + 1] + v * limit[i];
    }
    int best = amount + 1;
    // İlk çözümde geri izleme durur. Dal ve sınır daha iyi bir çözüm arar.
    auto visit = [&](auto &self, size_t i, int left, int used) -> bool {
        if (--budget < 0) {
            result.limited = true;
            return true;
        }
        ++result.work.operations;
        if (!left) {
            if (used < best) {
                best = used;
                result.notes = path;
                for (size_t j = i; j < n; ++j)
                    result.notes[j].stock = 0;
            }
            return mode == SearchMode::FirstSolution;
        }
        if (i == n || left > capacity[i] || left % divisor[i])
            return false;
        int v = path[i].value;
        int maxUnits = left / v;
        if (maxUnits > limit[i])
            maxUnits = limit[i];
        for (int take = maxUnits; take >= 0; --take) {
            int rest = left - take * v;
            if (rest > capacity[i + 1])
                break;
            // Daha küçük kupürlere geçildikçe alt sınır azalamaz.
            if (mode == SearchMode::BranchAndBound && i + 1 < n &&
                used + take + (rest + path[i + 1].value - 1) / path[i + 1].value >= best) {
                // Bu seçim ve aşağıdaki daha küçük adetler aynı alt sınırı aşar.
                result.work.pruned += take + 1;
                break;
            }
            path[i].stock = take;
            if (self(self, i + 1, rest, used + take))
                return true;
            ++result.work.returns;
        }
        return false;
    };
    visit(visit, 0, amount, 0);
    result.ok = !result.limited && best <= amount;
    if (result.ok)
        result.count = best;
    else
        result.notes.clear();
    result.bytes = (path.capacity() + result.notes.capacity()) * sizeof(Denomination) +
                   (limit.capacity() + divisor.capacity() + capacity.capacity()) * sizeof(int);
    result.us = elapsed(start);
    return result;
}
} // namespace atm
