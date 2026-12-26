// g++ -std=c++17 -O3 -DNDEBUG -I. tests/perf_BorderTree.cpp -o border
// ./border          接頭辞と接尾辞を直接比較して上下限の問い合わせを検査
// ./border --bench  構築と入力生成を除き、問い合わせごとに計測
#include "String/BorderTree.hpp"
#include <chrono>
#include <climits>
#include <cstdint>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace {
void check(std::string_view s) {
    BorderTree tree(s);
    for (int i = 0; i <= int(s.size()); ++i) {
        std::vector<int> borders;
        for (int k = 1; k < i; ++k)
            if (s.substr(0, k) == s.substr(i - k, k)) borders.push_back(k);
        auto test = [&](int x) {
            int lo = 0, hi = 0;
            for (int k : borders) {
                if (k <= x) lo = k;
                if (!hi && k >= x) hi = k;
            }
            if (tree.max_border_leq(i, x) != lo || tree.min_border_geq(i, x) != hi)
                throw std::logic_error("border bound mismatch");
        };
        for (int x = -1; x <= i + 1; ++x) test(x);
        test(INT_MIN);
        test(INT_MAX);
    }
}

void regression() {
    check("");
    check(std::string(257, 'x'));
    // 最小周期 5。長さ 5 未満には等差数列に乗らない border 3 がある。
    check("abaababaaba");
    std::mt19937 rng(83275);
    for (int t = 0; t < 400; ++t) {
        int p = 1 + rng() % 32;
        std::string s(p, '\0');
        for (char& c : s) c = char(rng() % 3);
        const int n = p * (2 + rng() % 5) + rng() % p;
        for (int i = p; i < n; ++i) s += s[i - p];
        if (t % 2) ++s[rng() % n];
        check(s);
    }
}

void benchmark(const char* name, const std::string& s, int q) {
    using Clock = std::chrono::steady_clock;
    using Ms = std::chrono::duration<double, std::milli>;
    const int n = int(s.size());
    BorderTree tree(s);
    std::mt19937 rng(83275);
    std::vector<std::pair<int, int>> queries(q);
    for (std::string_view mode : {"uniform", "small"}) {
        for (auto& [i, x] : queries) {
            i = 1 + rng() % n;
            x = 1 + rng() % (mode == "uniform" ? i : 8);
        }
        std::uint64_t lo = 0, hi = 0;
        auto start = Clock::now();
        for (auto [i, x] : queries) lo += tree.max_border_leq(i, x);
        auto mid = Clock::now();
        for (auto [i, x] : queries) hi += tree.min_border_geq(i, x);
        auto end = Clock::now();
        std::cout << name << ' ' << mode << " q=" << q << " leq_ms=" << Ms(mid - start).count()
                  << " geq_ms=" << Ms(end - mid).count() << " sums=" << lo << ',' << hi << '\n';
    }
    std::uint64_t sum = 0;
    auto start = Clock::now();
    for (int i = n; i > 0; --i) sum += tree.max_border_leq(i, i / 2);
    auto end = Clock::now();
    std::cout << name << " half leq_ms=" << Ms(end - start).count() << " sum=" << sum << '\n';
}
} // namespace

int main(int argc, char** argv) {
    if (argc == 1) {
        regression();
    } else if (argc == 2 && std::string_view(argv[1]) == "--bench") {
        const int n = 200000;
        std::mt19937 rng(32471);
        std::string s(n, 'a');
        for (char& c : s) c = char('a' + rng() % 26);
        benchmark("letters", s, 2000000);
        for (char& c : s) c = char('a' + rng() % 2);
        benchmark("binary", s, 2000000);
        for (int i = 0; i < n; ++i) s[i] = "abacaba"[i % 7];
        benchmark("period7", s, 400000);
        for (int i = 4096; i < n; i += 4097) s[i] = '#';
        benchmark("interrupted", s, 400000);
        benchmark("unary", std::string(n, 'a'), 400000);
    } else return 1;
}
