#include "AtmEngine.hpp"
#include "algorithms/SortSearch.hpp"
namespace atm {
CashBox profile(int id) {
    // Banknot kasetleri küçükten büyüğe tutulur.
    switch (id) {
    case 1:
        return {{5, 0}, {10, 0}, {20, 80}, {50, 40}, {100, 0}, {200, 0}};
    case 2:
        return {{5, 1}, {10, 0}, {20, 9}, {50, 4}, {100, 1}, {200, 2}};
    case 3:
        return {{5, 0}, {10, 0}, {20, 2}, {50, 1}, {100, 0}, {200, 0}};
    case 4:
        return {{5, 20}, {10, 20}, {20, 20}, {50, 0}, {100, 0}, {200, 0}};
    // Deneme para türleri. Greedy ve Backtracking burada en az adedi kaçırabilir.
    case 5:
        return {{1, 100}, {4, 100}, {6, 100}, {9, 100}};
    case 6:
        return {{4, 100}, {6, 100}, {9, 100}};
    // 1.000 TL burada ödenebilir, fakat Greedy 990 TL'de kalır.
    case 7:
        return {{5, 0}, {10, 0}, {20, 10}, {50, 3}, {100, 0}, {200, 4}};
    default:
        return {{5, 100}, {10, 90}, {20, 80}, {50, 70}, {100, 60}, {200, 50}};
    }
}
void debit(CashBox &box, const DispenseResult &r) {
    for (auto &d : box)
        for (auto p : r.notes)
            if (d.value == p.value)
                d.stock -= p.stock;
}
// Karma ödemede iki yöntem de aynı ön ayırma sırasını kullanır.
DispenseResult solve(const CashBox &box, int amount, Policy p, bool useGreedy, bool bounded) {
    auto start = Clock::now();
    auto run = [&](const CashBox &b, int x) {
        return useGreedy ? greedy(b, x, bounded)
                         : dp(b, x, bounded, p == Policy::Balance ? Policy::Balance : Policy::Minimum);
    };
    if (p != Policy::Mixed || !valid(box, amount))
        return run(box, amount);
    CashBox rest = box, reserved;
    quickSort(rest, [](auto a, auto b) { return a.value < b.value; });
    int left = amount;
    for (auto &d : rest) {
        if (d.value > left)
            break;
        if (bounded && !d.stock)
            continue;
        reserved.push_back({d.value, 1});
        if (bounded)
            --d.stock;
        left -= d.value;
    }
    DispenseResult r;
    size_t peak = 0;
    // Kalan ödenemiyorsa son ayrılan kupürü geri koy. Son deneme tam tutardır.
    while (true) {
        if (left)
            r = run(rest, left);
        else {
            r.ok = true;
            r.notes = rest;
            for (auto &d : r.notes)
                d.stock = 0;
            r.bytes = r.notes.capacity() * sizeof(Denomination);
        }
        if (r.bytes > peak)
            peak = r.bytes;
        if (r.ok || reserved.empty())
            break;
        auto v = reserved.back().value;
        reserved.pop_back();
        left += v;
        if (bounded)
            ++rest[binarySearch(rest, v, [](auto d) { return d.value; })].stock;
    }
    for (auto d : reserved) {
        for (auto &note : r.notes)
            if (note.value == d.value)
                ++note.stock;
        ++r.count;
    }
    r.bytes = peak + (rest.capacity() + reserved.capacity()) * sizeof(Denomination);
    r.us = elapsed(start);
    return r;
}
// Dört karşılaştırma da stok düşülmeden önce yapılır.
Withdrawal AtmEngine::withdraw(int amount, bool bounded) {
    using W = Withdrawal;
    W report;
    report.amount = amount;
    auto &r = report.results;
    report.bounded = bounded;
    r[W::Greedy] = greedy(box, amount, bounded);
    r[W::Minimum] = dp(box, amount, bounded);
    r[W::Back] = searchNotes(box, amount, bounded, SearchMode::FirstSolution);
    r[W::Branch] = searchNotes(box, amount, bounded, SearchMode::BranchAndBound);
    // Ekrandaki arama izini performans ölçümünün dışında topla.
    Trace steps;
    greedy(box, amount, bounded, &steps, &report.lookup);
    if (!r[W::Greedy].ok) {
        report.remainder = amount;
        for (auto step : steps) {
            if (step.units)
                report.attempted.push_back({step.value, step.units});
            report.remainder = step.after;
        }
    }
    if (bounded && report.actual().ok)
        debit(box, report.actual());
    return report;
}
bool AtmEngine::pay(int amount, Policy policy, bool useGreedy, bool bounded) {
    auto g = solve(box, amount, policy, true, bounded);
    auto opt = dp(box, amount, bounded);
    auto r = useGreedy ? g : solve(box, amount, policy, false, bounded);
    if (!r.ok)
        return false;
    history.push_back({static_cast<int>(history.size()) + 1, amount, r.count,
                       g.ok ? g.count - opt.count : -1, r.us, policy, r.notes, bounded, useGreedy});
    if (bounded)
        debit(box, r);
    return true;
}
} // namespace atm
