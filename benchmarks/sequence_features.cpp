// g++ -std=c++17 -Iac-library -O3 -DNDEBUG benchmarks/sequence_features.cpp -o bench && ./bench
#include "../DataStructure/ImplicitTreap.hpp"
#include "../DataStructure/SWAG.hpp"
#include <atcoder/modint>
#include <algorithm>
#include <chrono>
#include <iostream>
#include <random>
#include <stdexcept>
#include <vector>

namespace {
using Clock = std::chrono::steady_clock;
using Mint = atcoder::modint998244353;
struct Affine { Mint a, b; };
Mint add(Mint x, Mint y) { return x + y; }
Mint zero() { return 0; }
Mint mapping(Affine f, Mint x, int len) { return f.a * x + f.b * len; }
Affine compose(Affine f, Affine g) { return {f.a * g.a, f.a * g.b + f.b}; }
Affine id() { return {1, 0}; }
struct Query { int type, l, r, x; };

double ms(Clock::time_point start, Clock::time_point stop) {
    return std::chrono::duration<double, std::milli>(stop - start).count();
}

template<bool Commutative>
Mint run_treap(const std::vector<Mint>& a, const std::vector<Query>& input) {
    const auto start = Clock::now();
    ImplicitTreap<Mint, add, zero, Affine, mapping, compose, id, Commutative> seq(a, 45912);
    const auto built = Clock::now();
    seq.reserve(int(a.size() + input.size()));
    const auto ready = Clock::now();
    Mint result = 0;
    for (auto [t, l, r, x] : input) {
        if (t == 0) seq.insert(l, Mint(x));
        else if (t == 1) seq.erase(l);
        else if (t == 2) seq.reverse(l, r);
        else if (t == 3) seq.apply(l, r, {r, x});
        else result += seq.prod(l, r);
    }
    result += seq.all_prod();
    const auto end = Clock::now();
    std::cout << "treap " << (Commutative ? "commutative" : "general")
              << " build " << ms(start, built) << " ms, operations " << ms(ready, end)
              << " ms, checksum " << result.val() << '\n';
    return result;
}

template<class Q>
Mint run_queue(const char* name) {
    Q q;
    Mint result = 0;
    const auto start = Clock::now();
    constexpr int n = 1000000;
    for (int i = 0; i < n; ++i) q.push_back({i, i + 1});
    for (int i = 0; i < n; ++i) {
        result += q.prod().b;
        q.pop_front();
    }
    const auto end = Clock::now();
    std::cout << name << " operations " << ms(start, end)
              << " ms, checksum " << result.val() << '\n';
    return result;
}
} // namespace

int main() {
    std::mt19937 rng(2847554);
    std::vector<Mint> values(200000);
    for (auto& v : values) v = rng();
    int n = int(values.size());
    std::vector<Query> input;
    for (int i = 0; i < 200000; ++i) {
        int t = int(rng() % 5), l = int(rng() % n), r = int(rng() % n);
        if (l > r) std::swap(l, r);
        input.push_back({t, l, r + 1, int(rng() % 998244353)});
        if (t == 0) ++n;
        if (t == 1) --n;
    }
    for (int i = 0; i < 3; ++i) {
        const auto a = run_treap<false>(values, input);
        const auto b = run_treap<true>(values, input);
        if (a != b) throw std::runtime_error("treap mismatch");
        const auto c = run_queue<SWAG<Affine, compose, id>>("SWAG");
        const auto d = run_queue<DequeAggregation<Affine, compose, id>>("deque");
        if (c != d) throw std::runtime_error("queue mismatch");
    }
}
