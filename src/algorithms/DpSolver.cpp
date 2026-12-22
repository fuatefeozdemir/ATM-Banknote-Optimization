#include "DpSolver.hpp"
#include "SortSearch.hpp"
#include <limits>
namespace atm {
struct Pack {
    int index, units, weight;
    double cost;
};
DispenseResult dp(const CashBox &box, int amount, bool bounded, Policy policy, Trace *trace,
                  Trace *path) {
    if (path)
        path->clear();
    if (trace)
        trace->clear();
    auto t = Clock::now();
    DispenseResult r;
    auto finish = [&]() {
        r.us = elapsed(t);
        return std::move(r);
    };
    if (!valid(box, amount))
        return finish();
    int scale = 0;
    double total = 0;
    for (auto d : box) {
        if (!bounded || d.stock)
            scale = gcd(scale, d.value);
        total += d.stock;
    }
    if (!scale || amount % scale)
        return finish();
    int target = amount / scale, width = target + 1;
    constexpr double inf = std::numeric_limits<double>::infinity();
    std::vector<double> best(width, inf);
    best[0] = 0;
    r.notes = box;
    for (auto &d : r.notes)
        d.stock = 0;
    r.bytes = best.capacity() * sizeof(double) + r.notes.capacity() * sizeof(Denomination);
    int n = static_cast<int>(box.size());
    if (!bounded) {
        std::vector<int> parent(width, -1);
        r.bytes += parent.capacity() * sizeof(int);
        for (int x = 1; x <= target; ++x) {
            for (int i = 0; i < n; ++i) {
                ++r.work.operations;
                int w = box[i].value / scale;
                if (w <= x && best[x - w] + 1 < best[x]) {
                    best[x] = best[x - w] + 1;
                    ++r.work.updates;
                    parent[x] = i;
                    if (trace && (trace->size() < 200 || x == target))
                        trace->push_back({box[i].value, 1, (x - w) * scale, x * scale, int(best[x])});
                }
            }
        }
        if (best[target] != inf) {
            int used = 0;
            for (int x = target; x > 0;) {
                auto &d = r.notes[parent[x]];
                // Geri izleme sırasını koru. Ardışık aynı kupürleri tek satırda göster.
                if (path) {
                    ++used;
                    if (!path->empty() && path->back().value == d.value) {
                        ++path->back().units;
                        path->back().count = used;
                        path->back().after -= d.value;
                    } else
                        path->push_back({d.value, 1, x * scale, x * scale - d.value, used});
                }
                ++d.stock;
                x -= d.value / scale;
            }
        }
    } else {
        std::vector<Pack> packs;
        for (int i = 0; i < n; ++i) {
            auto [v, s] = box[i];
            if (!s || v > amount)
                continue;
            double cost = 1;
            if (policy == Policy::Balance)
                cost = total / s;
            int left = s < amount / v ? s : amount / v;
            for (int k = 1; left; k *= 2) {
                int q = k < left ? k : left;
                packs.push_back({i, q, q * v / scale, q * cost});
                left -= q;
            }
        }
        // One decision row per pack prevents reuse during reconstruction.
        std::vector<unsigned char> take(packs.size() * width);
        r.bytes += packs.capacity() * sizeof(Pack) + take.capacity();
        for (size_t j = 0; j < packs.size(); ++j) {
            auto p = packs[j];
            auto row = take.data() + j * width;
            for (int x = target; x >= p.weight; --x) {
                ++r.work.operations;
                double candidate = best[x - p.weight] + p.cost;
                if (candidate < best[x]) {
                    best[x] = candidate;
                    ++r.work.updates;
                    row[x] = 1;
                    if (trace && (trace->size() < 200 || x == target))
                        trace->push_back({box[p.index].value, p.units, (x - p.weight) * scale, x * scale,
                                          int(candidate)});
                }
            }
        }
        if (best[target] != inf) {
            int x = target;
            int used = 0;
            for (size_t j = packs.size(); j-- > 0;) {
                if (take[j * width + x]) {
                    auto p = packs[j];
                    r.notes[p.index].stock += p.units;
                    if (path) {
                        used += p.units;
                        path->push_back(
                            {box[p.index].value, p.units, x * scale, (x - p.weight) * scale, used});
                    }
                    x -= p.weight;
                }
            }
        }
    }
    r.ok = best[target] != inf;
    if (!r.ok)
        r.notes.clear();
    for (auto d : r.notes)
        r.count += d.stock;
    return finish();
}
} // namespace atm
