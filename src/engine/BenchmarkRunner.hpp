#pragma once
#include "AtmEngine.hpp"
#include <random>
namespace atm {
inline constexpr int sizes[] = {100, 1000, 5000, 10000, 50000};
int requestAmount(std::mt19937 &);
struct Life {
    CashBox box;
    int served{}, firstReject{}, falseReject{}, notes{};
    double us{};
    std::vector<double> fill{100};
    double initial{};
};
struct Simulation {
    std::mt19937 rng;
    Life g, d;
    int done{}, limit{};
    Policy policy{};
    void start(const CashBox &, int n, int seed, Policy);
    void step(int batch);
};
BenchmarkMetrics benchmark(int n, int seed, const CashBox &,bool bounded=true);
bool exportCsv(const char *, const std::vector<BenchmarkMetrics> &);
bool exportLife(const char *, const Simulation &);
} // namespace atm
