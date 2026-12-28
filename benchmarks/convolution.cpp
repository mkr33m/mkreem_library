// g++ -std=c++17 -I"$ACL_INCLUDE_DIR" -O3 -DNDEBUG -I. benchmarks/convolution.cpp -o bench
// ./bench [ケース名]    入出力とデータ生成を除く、ウォームアップ後 5 回の中央値。
#include "Math/convolution.hpp"
#include <atcoder/convolution>
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <string>
#include <vector>

using Mint = atcoder::modint998244353;
using Clock = std::chrono::steady_clock;

// この法では ACL を直接使えないため、非負入力に ACL の 3 回の積と CRT を使う。
// このベンチの係数上界 2^18 * (10^9 + 6)^2 は p * q * r より小さい。
static std::vector<int> acl_crt(const std::vector<int>& a, const std::vector<int>& b) {
    constexpr int p = 167772161, q = 469762049, r = 998244353, mod = 1000000007;
    using Q = atcoder::static_modint<q>;
    using R = atcoder::static_modint<r>;
    auto x = atcoder::convolution<p>(a, b);
    auto y = atcoder::convolution<q>(a, b);
    auto z = atcoder::convolution<r>(a, b);
    const Q ip = Q(p).inv();
    const R ipq = R(1LL * p * q).inv();
    for (std::size_t i = 0; i < x.size(); ++i) {
        const auto d = (Q(y[i] - x[i]) * ip).val();
        const long long low = x[i] + 1LL * p * d;
        const auto e = (R(z[i] - low) * ipq).val();
        x[i] = int((low + (1LL * p * q % mod) * e) % mod);
    }
    return x;
}

template<class T, class Product, class Reference>
static void bench(const char* name, const std::vector<T>& a, const std::vector<T>& b,
                  Product product, Reference reference, int repeat = 1) {
    {
        const auto c = product(a, b);
        const auto expected = reference(a, b);
        if (!std::equal(c.begin(), c.end(), expected.begin(), expected.end())) {
            std::fprintf(stderr, "%s: result mismatch\n", name);
            std::exit(1);
        }
    }
    auto time_us = [&](auto multiply) {
        const auto start = Clock::now();
        for (int i = 0; i < repeat; ++i) {
            const auto c = multiply(a, b);
            [[maybe_unused]] volatile T sample = c[(c.size() / 2 + i) % c.size()];
        }
        return std::chrono::duration<double, std::micro>(Clock::now() - start).count() / repeat;
    };
    std::array<double, 5> ours, base;
    for (int i = 0; i < 5; ++i) {
        if (i % 2 == 0) ours[i] = time_us(product);
        base[i] = time_us(reference);
        if (i % 2 == 1) ours[i] = time_us(product);
    }
    std::sort(ours.begin(), ours.end());
    std::sort(base.begin(), base.end());
    std::printf("%s,%zu,%zu,%.3f,%.3f,%.2f\n", name, a.size(), b.size(), ours[2], base[2],
                base[2] / ours[2]);
}

int main(int argc, char** argv) {
    auto select_case = [&](const char* name) { return argc == 1 || std::string(argv[1]) == name; };
    auto product = [](const auto& a, const auto& b) { return ::convolution(a, b); };
    auto acl = [](const auto& a, const auto& b) { return atcoder::convolution(a, b); };
    std::mt19937 rng(1234567);
    auto make = [&](int n, int mod = 998244353) {
        std::vector<int> v(n);
        for (auto& x : v) x = int(rng() % mod);
        return v;
    };
    std::puts("case,n,m,library_us,acl_or_acl_crt_us,speedup");
    constexpr int n = 1 << 18;
    auto test = [&](const char* name, int l, int r, int repeat = 1) {
        const auto a = make(l), b = make(r);
        if (select_case(name)) bench(name, a, b, product, acl, repeat);
    };
    test("small", 32, 32, 1024);
    test("medium", 256, 256, 64);
    test("skew", n, 97);
    test("below", n, n);
    test("above", n + 1, n + 1);
    if (select_case("workspace")) {
        // 領域は使い回し、破壊される入力を戻すコピーは計測に含める。
        std::vector<unsigned> a(2 * n), b(2 * n);
        for (auto& v : a) v = rng() % 998244353;
        for (auto& v : b) v = rng() % 998244353;
        ConvolutionWorkspace<> work(a.size(), b.size());
        auto run = [&](const auto& u, const auto& v) {
            std::copy(u.begin(), u.end(), work.a().begin());
            std::copy(v.begin(), v.end(), work.b().begin());
            return work.multiply_reduced();
        };
        bench("workspace", a, b, run, acl);
    }
    const auto a = make(n), b = make(n);
    if (select_case("square")) bench("square", a, a, product, acl);
    if (select_case("mint")) {
        const std::vector<Mint> x(a.begin(), a.end()), y(b.begin(), b.end());
        bench("mint", x, y, product, acl);
    }
    const auto x = make(n, 1000000007), y = make(n, 1000000007);
    if (select_case("mod1e9+7")) {
        auto arbitrary = [](const auto& u, const auto& v) { return ::convolution<1000000007>(u, v); };
        bench("mod1e9+7", x, y, arbitrary, acl_crt);
    }
    if (select_case("ll")) {
        std::vector<long long> u(n), v(n);
        for (auto& t : u) t = int(rng() % 2000001) - 1000000;
        for (auto& t : v) t = int(rng() % 2000001) - 1000000;
        auto exact = [](const auto& f, const auto& g) { return ::convolution_ll(f, g); };
        bench("ll", u, v, exact, atcoder::convolution_ll);
    }
}
