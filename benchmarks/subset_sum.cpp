// Run with bash benchmarks/subset_sum.sh. Median time per public call, including allocation.
#include "Algorithm/SubsetSum.hpp"
#include "baseline.hpp"
#include <array>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <random>

using Vec = std::vector<int>;
Vec reference_indices(Vec&, int);

template<class F>
static double elapsed(F& f, int repeat) {
    using Clock = std::chrono::steady_clock;
    auto start = Clock::now();
    for (int i = 0; i < repeat; ++i) {
        auto result = f();
        asm volatile("" : : "g"(&result) : "memory");
    }
    return std::chrono::duration<double, std::micro>(Clock::now() - start).count() / repeat;
}

template<class A, class B, class C>
static void measure(const char* name, int n, int t, A before, B after, C ref) {
    constexpr int rounds = 9;
    std::array<std::function<double(int)>, 3> run{
        [&](int k) { return elapsed(before, k); },
        [&](int k) { return elapsed(after, k); },
        [&](int k) { return elapsed(ref, k); }
    };
    int reps[3];
    double times[3][rounds];
    for (int i = 0; i < 3; ++i)
        reps[i] = std::clamp(int(1500 / std::max(0.1, run[i](1))), 1, 5000);
    for (int r = 0; r < rounds; ++r) {
        for (int j = 0; j < 3; ++j) {
            int i = (r + j) % 3;
            times[i][r] = run[i](reps[i]);
        }
    }
    for (auto& row : times) std::sort(row, row + rounds);
    const double x = times[0][rounds/2], y = times[1][rounds/2], z = times[2][rounds/2];
    std::printf("SS %-20s %7d %8d %11.3f %11.3f %11.3f %9.2f %9.2f\n", name, n, t, x, y, z, x/y, z/y);
    std::fflush(stdout);
}

// Active-range 64-bit bitset, with early exit for single queries.
template<bool Stop>
static DynamicBitset bits(const Vec& a, int t) {
    DynamicBitset b(1, true);
    for (int x : a) if (x && x <= t) {
        b.resize(b.size() + std::min(t + 1 - b.size(), x));
        b.shift_or(x);
        if (Stop && b.size() > t && b.test(t)) break;
    }
    b.resize(t + 1);
    return b;
}

static void check(bool ok) { if (!ok) std::abort(); }

static void bench(const char* name, Vec a, int t) {
    int n = int(a.size());
    auto truth = bits<false>(a, t);
    check(truth == old_subset_sum(a, t) && truth == subset_sum(a, t));
    check(subset_sum_exists(a, t) == truth.test(t));
    check(subset_sum_max(a, t) == truth.find_last());
    auto validate = [&](Vec v) {
        check(v.empty() == !truth.test(t));
        std::sort(v.begin(), v.end());
        int prev = -1;
        long long sum = 0;
        for (int i : v) {
            check(i > prev && i < n);
            sum += a[i];
            prev = i;
        }
        check(sum == (truth.test(t) ? t : 0));
    };
    validate(old_subset_sum_indices(a, t));
    validate(subset_sum_indices(a, t));
    validate(reference_indices(a, t));
    std::printf("CASE %s possible=%d\n", name, int(truth.test(t)));
    measure("all", n, t, [&] { return old_subset_sum(a, t); }, [&] { return subset_sum(a, t); },
            [&] { return bits<false>(a, t); });
    measure("exists", n, t, [&] { return old_subset_sum_exists(a, t); }, [&] { return subset_sum_exists(a, t); },
            [&] { return bits<true>(a, t).test(t); });
    measure("max", n, t, [&] { return old_subset_sum_max(a, t); }, [&] { return subset_sum_max(a, t); },
            [&] { return bits<true>(a, t).find_last(); });
    measure("indices", n, t, [&] { return old_subset_sum_indices(a, t); }, [&] { return subset_sum_indices(a, t); },
            [&] { return reference_indices(a, t); });

}

int main() {
    std::mt19937 rng(20261229);
    auto sample = [&](int n, int lo, int hi) {
        Vec v(n);
        for (int& x : v) x = lo + int(rng() % (hi - lo + 1));
        return v;
    };
    std::puts("SS api   N  T  old_us  new_us  reference_us  old/new  reference/new");
    bench("tiny", {3, 5, 7, 11}, 10);
    bench("random", sample(1200, 101, 2400), 700000);
    bench("wide", sample(500, 5000, 40000), 1000000);
    bench("sparse", sample(550, 300001, 400000), 875007);
    bench("repeated", Vec(1000, 500001), 1000000);
    bench("small", sample(4000, 1, 150), 160000);
    Vec v = sample(900, 200, 1900);
    bench("complement", v, std::accumulate(v.begin(), v.end(), 0) - v[3] - v[413]);
    v = sample(650, 20, 650);
    for (int& x : v) x *= 6;
    bench("gcd", v, 600000);
    v = sample(900, 2000, 5000);
    for (int& x : v) x *= 2;
    v.back() = 990001;
    bench("parity-gap", v, 990003);
    bench("near-half", sample(90, 1100, 2900), 90000);
}
