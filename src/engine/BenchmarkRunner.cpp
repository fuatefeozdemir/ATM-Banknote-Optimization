#include "BenchmarkRunner.hpp"
#include "algorithms/SortSearch.hpp"
#include <fstream>
#include <iomanip>
#include <stdexcept>
namespace atm {
static double sum(const CashBox &b) {
    double v = 0;
    for (auto d : b)
        v += double(d.value) * d.stock;
    return v;
}
int requestAmount(std::mt19937 &rng) { return 5 * (1 + int(rng() % 200)); }
void Simulation::start(const CashBox &b, int n, int seed, Policy p) {
    rng.seed(seed);
    done = 0;
    limit = n;
    policy = p;
    g = Life{};
    g.box = b;
    g.initial = sum(b);
    if (!g.initial)
        g.fill[0] = 0;
    d = g;
}
void Simulation::step(int batch) {
    while (done < limit && batch-- > 0) {
        int x = requestAmount(rng);
        ++done;
        auto serve = [&](Life &l, const DispenseResult &r) {
            l.us += r.us;
            l.notes += r.count;
            if (r.ok) {
                ++l.served;
                debit(l.box, r);
            } else if (!l.firstReject)
                l.firstReject = done;
            l.fill.push_back(l.initial ? 100 * sum(l.box) / l.initial : 0);
        };
        auto fast = greedy(g.box, x);
        // Kasalar zamanla ayrışır. Greedy reddini kendi stoğunda doğrula.
        if (!fast.ok && dp(g.box, x).ok)
            ++g.falseReject;
        serve(g, fast);
        serve(d, dp(d.box, x, true, policy));
    }
}
BenchmarkMetrics benchmark(int n, int seed, const CashBox &b, bool bounded) {
    BenchmarkMetrics m;
    m.bounded = bounded;
    m.n = n;
    m.seed = seed;
    std::mt19937 rng(seed);
    std::vector<TransactionRecord> rows;
    rows.reserve(n);
    for (int i = 0; i < n; ++i) {
        int x = requestAmount(rng);
        auto g = greedy(b, x, bounded);
        auto d = dp(b, x, bounded);
        m.work[Withdrawal::Greedy] += g.work;
        m.work[Withdrawal::Minimum] += d.work;
        auto measure = [&](SearchMode mode, SearchMetrics &stats) {
            auto r = searchNotes(b, x, bounded, mode);
            m.work[mode == SearchMode::FirstSolution ? Withdrawal::Back : Withdrawal::Branch] += r.work;
            stats.us += r.us;
            if (r.bytes > stats.bytes)
                stats.bytes = r.bytes;
            stats.limited += r.limited;
            stats.ok += r.ok;
            stats.avg += r.count;
            if (r.ok && d.ok)
                stats.gap += 100. * (r.count - d.count) / d.count;
            stats.optimal += r.ok && r.count == d.count;
        };
        measure(SearchMode::FirstSolution, m.back);
        measure(SearchMode::BranchAndBound, m.branch);
        m.greedyUs += g.us;
        m.dpUs += d.us;
        if (g.bytes > m.greedyBytes)
            m.greedyBytes = g.bytes;
        if (d.bytes > m.dpBytes)
            m.dpBytes = d.bytes;
        m.greedyOK += g.ok;
        m.dpOK += d.ok;
        m.avgG += g.count;
        m.avgD += d.count;
        if (g.ok && d.ok) {
            ++m.both;
            m.optimal += g.count == d.count;
            m.commonG += g.count;
            m.commonD += d.count;
            m.gap += 100.0 * (g.count - d.count) / d.count;
        }
        m.falseReject += d.ok && !g.ok;
        rows.push_back({i + 1, x, d.count, g.ok ? g.count - d.count : -1, d.us, Policy::Minimum, {}});
    }
    for (auto stats : {&m.back, &m.branch})
        if (stats->ok) {
            stats->avg /= stats->ok;
            stats->gap /= stats->ok;
        }
    if (m.greedyOK)
        m.avgG /= m.greedyOK;
    if (m.dpOK) {
        m.avgD /= m.dpOK;
        m.rejectRate = 100.0 * m.falseReject / m.dpOK;
    }
    if (m.both) {
        m.gap /= m.both;
        m.commonG /= m.both;
        m.commonD /= m.both;
    }
    auto t = Clock::now();
    auto key = [](const auto &r) { return r.amount; };
    quickSort(rows, [&](const auto &a, const auto &c) { return key(a) < key(c); });
    m.sortUs = elapsed(t);
    t = Clock::now();
    for (const auto &row : rows)
        if (binarySearch(rows, row.amount, key) == rows.size())
            throw std::logic_error("search");
    m.searchUs = elapsed(t);
    return m;
}
bool exportCsv(const char *path, const std::vector<BenchmarkMetrics> &rows) {
    std::ofstream f(path);
    f << "n,seed,greedy_us,dp_us,sort_us,search_us,greedy_peak_B,dp_peak_B,greedy_avg,dp_avg,gap_pct,"
         "false_reject_pct,greedy_ok,dp_ok,both,false_reject,common_g,common_dp,greedy_optimal,back_us,"
         "back_peak_B,back_ok,back_optimal,back_limit,branch_us,branch_peak_B,branch_ok,branch_optimal,"
         "branch_limit,bounded,back_avg,back_gap_pct,branch_avg,branch_gap_pct,greedy_notes_checked,"
         "back_nodes,back_returns,branch_nodes,branch_pruned,dp_checks,dp_updates\n"
      << std::setprecision(15);
    for (auto m : rows)
        f << m.n << ',' << m.seed << ',' << m.greedyUs << ',' << m.dpUs << ',' << m.sortUs << ','
          << m.searchUs << ',' << m.greedyBytes << ',' << m.dpBytes << ',' << m.avgG << ',' << m.avgD
          << ',' << m.gap << ',' << m.rejectRate << ',' << m.greedyOK << ',' << m.dpOK << ',' << m.both
          << ',' << m.falseReject << ',' << m.commonG << ',' << m.commonD << ',' << m.optimal << ','
          << m.back.us << ',' << m.back.bytes << ',' << m.back.ok << ',' << m.back.optimal << ','
          << m.back.limited << ',' << m.branch.us << ',' << m.branch.bytes << ',' << m.branch.ok << ','
          << m.branch.optimal << ',' << m.branch.limited << ',' << m.bounded << ',' << m.back.avg << ','
          << m.back.gap << ',' << m.branch.avg << ',' << m.branch.gap << ',' << m.work[0].operations
          << ',' << m.work[2].operations << ',' << m.work[2].returns << ',' << m.work[3].operations
          << ',' << m.work[3].pruned << ',' << m.work[1].operations << ',' << m.work[1].updates << '\n';
    f.close();
    return bool(f);
}
bool exportLife(const char *path, const Simulation &s) {
    std::ofstream f(path);
    f << "customer,greedy_pct,dp_pct,greedy_served,dp_served,greedy_first_reject,dp_first_reject,greedy_"
         "false_reject,greedy_notes,dp_notes,greedy_us,dp_us\n";
    for (int i = 0; i <= s.done; ++i)
        f << i << ',' << s.g.fill[i] << ',' << s.d.fill[i] << ',' << s.g.served << ',' << s.d.served
          << ',' << s.g.firstReject << ',' << s.d.firstReject << ',' << s.g.falseReject << ','
          << s.g.notes << ',' << s.d.notes << ',' << s.g.us << ',' << s.d.us << '\n';
    f.close();
    return bool(f);
}
} // namespace atm
