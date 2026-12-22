#include "GreedySolver.hpp"
#include "SortSearch.hpp"
namespace atm {
DispenseResult greedy(const CashBox &box, int amount, bool bounded, Trace *trace, Lookup *lookup) {
    if (lookup)
        *lookup = {};
    if (trace)
        trace->clear();
    auto t = Clock::now();
    DispenseResult r;
    if (valid(box, amount)) {
        r.notes.reserve(box.size());
        for (auto d : box)
            if (!bounded || d.stock) {
                r.notes.push_back(d);
                if (lookup)
                    lookup->input.push_back(d.value);
            }
        quickSort(
            r.notes,
            [lookup](auto a, auto b) {
                if (lookup)
                    ++lookup->comparisons;
                return a.value > b.value;
            },
            lookup ? &lookup->swaps : nullptr);
        // Negatif anahtarlar büyükten küçüğe sıralı kupürleri artan sıraya dönüştürür.
        if (lookup)
            for (auto d : r.notes)
                lookup->sorted.push_back(d.value);
        auto first = lowerBound(r.notes, -amount, [lookup](auto d) {
            if (lookup)
                lookup->probes.push_back(d.value);
            return -d.value;
        });
        if (lookup && first < r.notes.size())
            lookup->start = r.notes[first].value;
        for (size_t i = 0; i < first; ++i)
            r.notes[i].stock = 0;
        for (size_t i = first; i < r.notes.size(); ++i) {
            auto &d = r.notes[i];
            ++r.work.operations;
            int n = amount / d.value;
            if (bounded && n > d.stock)
                n = d.stock;
            d.stock = n;
            amount -= n * d.value;
            r.count += n;
            if (trace)
                trace->push_back({d.value, n, amount + n * d.value, amount, r.count});
            if (!amount) {
                for (size_t j = i + 1; j < r.notes.size(); ++j)
                    r.notes[j].stock = 0;
                break;
            }
        }
        r.bytes = r.notes.capacity() * sizeof(Denomination);
        r.ok = amount == 0;
        if (!r.ok) {
            r.count = 0;
            r.notes.clear();
        }
    }
    r.us = elapsed(t);
    return r;
}
} // namespace atm
