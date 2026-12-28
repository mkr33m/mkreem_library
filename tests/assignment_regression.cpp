#include "Graph/Assignment.hpp"
#include "Graph/MinCostFlow.hpp"
#include <algorithm>
#include <cassert>
#include <limits>
#include <numeric>
#include <random>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

namespace {
using ll = long long;
using Wide = __int128;
template<class T>
using Matrix = std::vector<std::vector<T>>;
constexpr ll lo = std::numeric_limits<ll>::min(), hi = std::numeric_limits<ll>::max();
std::mt19937 rng(68429);
int rnd(int n) { return int(rng() % n); }

template<class T>
void check(const Matrix<T>& a, Wide best) {
    static_assert(std::is_same_v<decltype(min_cost_assignment(a)), std::pair<ll, std::vector<int>>>);
    if (best < lo || best > hi) {
        try {
            (void)min_cost_assignment(a);
            assert(false);
        } catch (const std::overflow_error&) {}
        return;
    }
    auto [cost, cols] = min_cost_assignment(a);
    assert(cost == best && cols.size() == a.size());
    std::vector<bool> used(a.empty() ? 0 : a[0].size());
    Wide actual = 0;
    for (int i = 0; i < int(a.size()); ++i) {
        int j = cols[i];
        assert(0 <= j && j < int(a[i].size()) && !used[j]);
        used[j] = true;
        actual += a[i][j];
    }
    assert(actual == best);
}

void check_invalid(const Matrix<int>& a) {
    try {
        (void)min_cost_assignment(a);
        assert(false);
    } catch (const std::invalid_argument&) {}
}

void check_brute() {
    int n = 1 + rnd(7), m = n + rnd(9 - n);
    Matrix<ll> a(n, std::vector<ll>(m));
    int mode = rnd(3);
    for (auto& row : a) for (ll& x : row) {
        if (mode == 0) x = rnd(5) - 2;
        if (mode == 1) x = rnd(2000001) - 1000000;
        if (mode == 2) x = rnd(2) ? lo + rnd(10) : hi - rnd(10);
    }
    Wide best = Wide(1) << 100;
    auto dfs = [&](auto&& self, int i, int used, Wide cost) -> void {
        if (i == n) {
            best = std::min(best, cost);
            return;
        }
        for (int j = 0; j < m; ++j) {
            if (!(used >> j & 1)) self(self, i + 1, used | (1 << j), cost + a[i][j]);
        }
    };
    dfs(dfs, 0, 0, 0);
    check(a, best);
}

void check_flow(int n, int m, int range) {
    int s = n + m, t = s + 1;
    MinCostFlow<int, ll> g(t + 1);
    Matrix<int> a(n, std::vector<int>(m));
    for (int i = 0; i < n; ++i) {
        g.add_edge(s, i, 1, 0);
        for (int j = 0; j < m; ++j) {
            a[i][j] = rnd(range) - range / 2;
            g.add_edge(i, n + j, 1, a[i][j]);
        }
    }
    for (int j = 0; j < m; ++j) g.add_edge(n + j, t, 1, 0);
    auto [f, cost] = g.flow(s, t);
    assert(f == n);
    check(a, cost);
}

void check_structured() {
    // Monge 行列では対角、符号反転後は逆対角が最適。
    constexpr int n = 200;
    Matrix<int> a(n, std::vector<int>(n));
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j) a[i][j] = (i - j) * (i - j);
    }
    check(a, 0);
    for (auto& row : a) for (int& x : row) x = -x;
    ll best = 0;
    for (int i = 0; i < n; ++i) best += a[i][n - i - 1];
    check(a, best);
    check(Matrix<int>(n, std::vector<int>(n + 1, -7)), -7 * n);

    // 行・列の加算分は全置換で一定。ランダムな置換に沿って余分な費用を 0 にする。
    constexpr int k = 512;
    std::vector<int> perm(k);
    std::iota(perm.begin(), perm.end(), 0);
    std::shuffle(perm.begin(), perm.end(), rng);
    Matrix<ll> large(k, std::vector<ll>(k));
    for (int i = 0; i < k; ++i) {
        for (int j = 0; j < k; ++j) {
            large[i][j] = ll(i - j) * 1000000000000LL + (perm[i] == j ? 0 : rnd(1000000));
        }
    }
    check(large, 0);
}
} // namespace

int main() {
    check(Matrix<int>{}, 0);
    check_invalid({{}});
    check_invalid({{1}, {2}});
    check_invalid({{1, 2, 3}, {4, 5}});
    check(Matrix<signed char>{{2, -7, -7, 6}}, -7);
    check(Matrix<short>{{0, 1, 2}, {0, 5, 5}}, 1);
    check(Matrix<ll>{{lo}}, lo);
    check(Matrix<ll>{{hi}}, hi);
    check(Matrix<ll>{{lo, hi}, {lo, hi}}, -1);
    check(Matrix<ll>{{lo, lo}, {lo, lo}}, Wide(lo) * 2);
    check(Matrix<ll>{{hi, hi}, {hi, hi}}, Wide(hi) * 2);
    check(Matrix<ll>{{lo, lo, lo}, {-1, -1, -1}, {hi, hi, hi}}, -2);
    for (int i = 0; i < 1000; ++i) check_brute();
    for (int i = 0; i < 32; ++i) {
        int n = 12 + rnd(56);
        check_flow(n, n + rnd(44), i % 2 ? 5 : 2000000001);
    }
    check_flow(100, 100, 1000000);
    check_structured();
}
