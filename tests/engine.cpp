#include "engine/BenchmarkRunner.hpp"
#include <fstream>
#include <iostream>
#include <string>
using namespace atm;
int main(int argc, char **argv) {
    // Senaryoların beklenen sonuçları, çözücüden bağımsız sabit değerlerdir.
    struct Case {
        CashBox box;
        int amount, g, d;
    };
    const Case examples[] = {{profile(0), 350, 3, 3}, {profile(1), 60, 0, 3},
                             {profile(3), 60, 0, 0},  {profile(4), 60, 3, 3},
                             {profile(1), 35, 0, 0},  {{{50, 1}, {20, 2}}, 60, 0, 0}};
    for (const auto &c : examples) {
        auto g = greedy(c.box, c.amount), d = dp(c.box, c.amount);
        if (g.count != c.g || d.count != c.d || g.ok != (c.g > 0) || d.ok != (c.d > 0))
            return 5;
    }
    for (int mask = 0; mask < 64; ++mask)
        for (int x = 1; x <= 60; ++x)
            for (bool bounded : {true, false}) {
                CashBox box = {{3, mask % 4}, {9, (mask / 4) % 4}, {7, mask / 16}};
                auto ref = dp(box, x, bounded);
                for (auto mode : {SearchMode::FirstSolution, SearchMode::BranchAndBound}) {
                    auto r = searchNotes(box, x, bounded, mode);
                    if (r.limited || r.ok != ref.ok ||
                        (mode == SearchMode::BranchAndBound && r.count != ref.count))
                        return 25;
                    int total = 0, count = 0;
                    for (auto note : r.notes) {
                        total += note.stock * note.value;
                        count += note.stock;
                        for (auto stock : box)
                            if (bounded && note.value == stock.value && note.stock > stock.stock)
                                return 26;
                    }
                    if (total != (ref.ok ? x : 0) || count != r.count)
                        return 27;
                }
            }
    if (!searchNotes(profile(0), 100, true, SearchMode::BranchAndBound, 1).limited)
        return 28;
    AtmEngine tie;
    tie.box={{5,2},{10,0},{20,3},{50,1},{100,0},{200,0}};
    auto equal = tie.withdraw(60);
    const auto &fast=equal.results[Withdrawal::Greedy];
    if(!fast.ok || fast.count!=3 || fast.notes!=CashBox{{50,1},{20,0},{5,2}} ||
       !equal.actual().ok || equal.actual().count!=3 || equal.actual().notes[2].stock!=3)
        return 34;
    AtmEngine virtualAtm;
    virtualAtm.box = {{50, 0}, {20, 0}};
    auto original = virtualAtm.box;
    if (!virtualAtm.pay(60, Policy::Minimum, false, false) || virtualAtm.box != original ||
        virtualAtm.history.back().count != 3 || virtualAtm.pay(60, Policy::Minimum))
        return 6;
    for (bool useG : {true, false}) {
        auto r = solve(profile(0), 385, Policy::Mixed, useG);
        if (!r.ok || r.count != 6)
            return 7;
        for (auto d : r.notes)
            if (d.stock != 1)
                return 8;
        auto fallback = solve({{10, 1}, {30, 2}}, 60, Policy::Mixed, useG);
        if (!fallback.ok || fallback.count != 2)
            return 9;
    }
    for (int x = 1; x <= 200; ++x) {
        auto b = profile(2);
        auto r = solve(b, x, Policy::Mixed, false);
        if (r.ok != dp(b, x).ok)
            return 10;
        int sum = 0;
        for (auto d : r.notes) {
            for (auto ref : b)
                if (ref.value == d.value && d.stock > ref.stock)
                    return 11;
            sum += d.stock * d.value;
        }
        if (r.ok && sum != x)
            return 12;
    }
    if (argc == 2 && std::string(argv[1]) == "--experiments") {
        for (int id = 0; id < 5; ++id) {
            std::vector<BenchmarkMetrics> results;
            for (int repeat = 0; repeat < 3; ++repeat)
                for (int n : sizes)
                    results.push_back(benchmark(n, 42, profile(id)));
            if (!exportCsv(("profil" + std::to_string(id) + ".csv").c_str(), results))
                return 13;
        }
        std::mt19937 rng(42);
        std::ofstream inputs("istekler.csv");
        inputs << "id,tl\n";
        for (int i = 1; i <= 50000; ++i)
            inputs << i << ',' << requestAmount(rng) << '\n';
        if (!inputs)
            return 14;
    }
    AtmEngine a;
    a.box = profile(1);
    if (a.pay(60, Policy::Minimum, true) || !a.pay(60, Policy::Minimum) || a.box[2].stock != 77 ||
        a.history.size() != 1)
        return 1;
    AtmEngine compare;
    compare.box = {{50, 1}, {20, 3}};

    auto report = compare.withdraw(60);
    if (report.lookup.start != 50 || report.lookup.probes.empty() ||
        report.results[Withdrawal::Back].count != 3)
        return 29;
    if (report.results[Withdrawal::Greedy].ok || report.remainder != 10 ||
        report.attempted != CashBox{{50, 1}})
        return 18;
    if (report.actual().count != 3 || compare.box != CashBox{{50, 1}, {20, 0}})
        return 19;
    auto before = compare.box;
    auto exhausted = compare.withdraw(60);
    if (exhausted.actual().ok || compare.withdraw(60, false).actual().count != 3 ||
        compare.box != before)
        return 21;
    compare.box = profile(3);
    if (compare.withdraw(60).actual().ok || compare.box != profile(3))
        return 30;
    auto example = AtmEngine{}.withdraw(60);
    if (example.lookup.input != std::vector<int>{5, 10, 20, 50, 100, 200} ||
        example.lookup.sorted != std::vector<int>{200, 100, 50, 20, 10, 5} ||
        example.lookup.probes != std::vector<int>{20, 100, 50} || !example.lookup.swaps ||
        !example.lookup.comparisons || !example.results[Withdrawal::Branch].work.pruned ||
        !example.actual().work.updates || example.results[Withdrawal::Greedy].work.operations != 3 ||
        !report.results[Withdrawal::Back].work.returns)
        return 22;
    // Deneme para türlerinde ilk çözüm ile en az adetli çözüm farklıdır.
    compare.box = profile(5);
    auto coins = compare.withdraw(8);
    if (coins.results[Withdrawal::Greedy].count != 3 || coins.results[Withdrawal::Back].count != 3 ||
        coins.results[Withdrawal::Branch].count != 2 || coins.actual().count != 2)
        return 31;
    compare.box = profile(6);
    auto noOnes = compare.withdraw(8);
    if (noOnes.results[Withdrawal::Greedy].ok || noOnes.results[Withdrawal::Back].count != 2 ||
        noOnes.actual().count != 2)
        return 32;
    compare.box = profile(7);
    auto low = compare.withdraw(1000);
    if (low.results[Withdrawal::Greedy].ok || low.remainder != 10 || low.actual().count != 11 ||
        low.results[Withdrawal::Back].count != 11 || low.results[Withdrawal::Branch].count != 11)
        return 33;
    compare.box = profile(7);
    if (compare.withdraw(30).actual().ok)
        return 34;
    compare.box = profile(1);
    auto impossible = compare.withdraw(35);
    if (impossible.actual().ok || !compare.withdraw(35, false).actual().ok || compare.box != profile(1))
        return 23;
    auto standard = benchmark(100, 42, profile(0));
    auto special = benchmark(1000, 42, profile(3));
    if (standard.optimal != 100 || !special.optimal || !special.work[1].operations ||
        !standard.work[3].pruned)
        return 24;
    auto emptyStock = CashBox{{50, 0}, {20, 0}};
    compare.box = emptyStock;
    auto trial = compare.withdraw(60, false);
    if (trial.bounded || compare.box != emptyStock || trial.actual().count != 3 ||
        trial.results[Withdrawal::Back].count != 3 || trial.results[Withdrawal::Branch].count != 3 ||
        trial.remainder != 10)
        return 31;
    if (benchmark(100, 42, emptyStock).dpOK || !benchmark(100, 42, emptyStock, false).dpOK)
        return 32;
    if (special.back.gap != 0 || special.branch.gap != 0 || special.branch.avg != special.avgD)
        return 33;
    Simulation verify;
    verify.start(profile(1), 1000, 42, Policy::Minimum);
    verify.step(1000);
    if (!verify.g.falseReject || verify.g.notes < verify.g.served || verify.d.notes < verify.d.served)
        return 15;
    AtmEngine atm;
    if (!atm.pay(500, Policy::Minimum) || atm.box[5].stock != 48 || atm.box[4].stock != 59)
        return 16;
    auto stock = atm.box;
    if (atm.pay(3, Policy::Minimum) || atm.box != stock || atm.history.size() != 1)
        return 17;
    Simulation s;
    s.start(profile(2), 1000, 42, Policy::Balance);
    s.step(1000);
    if (s.g.fill.size() != 1001 || !s.d.firstReject || !exportLife("life_test.csv", s))
        return 2;
    std::vector<BenchmarkMetrics> rows;
    for (int n : sizes) {
        auto m = benchmark(n, 42, profile(2));
        if (m.dpOK < m.greedyOK || !m.falseReject || m.gap < 0)
            return 3;
        std::cout << n << " DP ms " << m.dpUs / 1000 << " false " << m.falseReject << '\n';
        rows.push_back(m);
    }
    return exportCsv("bench_test.csv", rows) ? 0 : 4;
}
