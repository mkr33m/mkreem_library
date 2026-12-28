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

ll check_flow(const Matrix<int>& a) {
    int n = int(a.size()), m = int(a[0].size());
    int s = n + m, t = s + 1;
    MinCostFlow<int, ll> g(t + 1);
    for (int i = 0; i < n; ++i) {
        g.add_edge(s, i, 1, 0);
        for (int j = 0; j < m; ++j) g.add_edge(i, n + j, 1, a[i][j]);
    }
    for (int j = 0; j < m; ++j) g.add_edge(n + j, t, 1, 0);
    auto [f, cost] = g.slope(s, t).back();
    assert(f == n);
    check(a, cost);
    return cost;
}

void check_flow(int n, int m, int range) {
    Matrix<int> a(n, std::vector<int>(m));
    for (auto& row : a) for (auto& x : row) x = rnd(range) - range / 2;
    check_flow(a);
}

void check_column_boundaries() {
    constexpr int low = std::numeric_limits<int>::min(), high = std::numeric_limits<int>::max();
    for (int n : {191, 192, 193, 255, 256, 257}) {
        // 同率の最小値を離して置く。循環シフトで全行の最小値を同時に達成できる。
        Matrix<int> a(n, std::vector<int>(n, high));
        for (int i = 0; i + 1 < n; ++i) {
            a[i][(i + 17) % n] = low;
            a[i][(i + n - 1) % n] = low;
        }
        check(a, ll(n - 1) * low + high);
        a.pop_back();
        check(a, ll(n - 1) * low);
    }
    // ベクトル幅の前後で、安い列を複数の行が取り合う場合を一般の slope と照合する。
    for (int m : {15, 16, 17, 31, 32, 33, 63, 64, 65, 127, 128, 129}) {
        Matrix<int> a(m - m % 2, std::vector<int>(m));
        for (int i = 0; i < int(a.size()); ++i) {
            for (int j = 0; j < m; ++j) {
                int d = (i * j + i + 5 * j) % 7;
                a[i][j] = j % 8 == 0 ? low + d : j % 8 == 7 ? high - d : d - 3;
            }
        }
        check_flow(a);
    }

    // 行・列の入れ替えで最適値は変わらない。末尾列の最小値候補も移動させる。
    std::mt19937 gen(5781);
    Matrix<int> a(257, std::vector<int>(257));
    for (auto& row : a) for (int& x : row) {
        x = int(gen() % 32768) - 32768;
        x += int(gen() % 32768);
    }
    ll best = check_flow(a);
    std::swap(a.front(), a.back());
    for (auto& row : a) std::swap(row[127], row.back());
    check(a, best);

    // 3 行が 2 列を争い、割当済みの行から候補外の列へ移る必要がある。
    constexpr int n = 192;
    Matrix<ll> b(n, std::vector<ll>(n, 100));
    for (int i = 0; i < n; ++i) {
        if (1 <= i && i <= 5) continue;
        b[i][i] = 0;
        for (int k = 1; k <= 12; ++k) b[i][(i + k) % n] = k;
    }
    for (int i = 1; i <= 3; ++i) b[i][1] = b[i][2] = 0;
    for (int i = 4; i <= 5; ++i) b[i][3] = b[i][4] = b[i][5] = 0;
    b[1][5] = 17;
    check(b, 17);
    // 足し引きが相殺される行定数で内部計算を 128 bit に切り替える。
    for (int i = 0; i < n; ++i)
        for (ll& x : b[i]) x += (i % 2 ? 1 : -1) * (1LL << 61);
    check(b, 17);
}

enum class Pattern { Complete, Parallel, Missing, Cross, DuplicateSource, NonUnit, Toll, Extreme };

// flow だけにある割当問題の判定・復元を、一般の slope と照合する。
void check_network(int n, int m, Pattern type) {
    struct Arc { int u, v, cap; ll cost; };
    std::vector<Arc> arcs;
    int s = n + m, t = s + 1;
    for (int i = 0; i < n; ++i) {
        int u = type == Pattern::DuplicateSource && i == 1 ? 0 : i;
        arcs.push_back({s, u, 1 + (type == Pattern::NonUnit && i == 0), 0});
    }
    for (int j = 0; j < m; ++j)
        arcs.push_back({n + j, t, 1, type == Pattern::Toll && j == 0 ? -1000000000 : 0});
    if (type == Pattern::Cross) arcs.push_back({0, 1, 1, -1000000000});
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < m; ++j) {
            ll cost = rnd(201) - 100;
            if (type == Pattern::Extreme) cost = i == 0 ? lo : i == 1 ? hi : 0;
            if (type == Pattern::Parallel) {
                cost += rnd(2) ? 1LL << 57 : -(1LL << 57);
                arcs.push_back({i, n + j, 1, cost + rnd(11) - 5});
            }
            // 欠けた組を別の組の重複で補い、辺数だけでは判定できないようにする。
            int v = type == Pattern::Missing && i == 0 && j == 0 ? 1 : j;
            arcs.push_back({i, n + v, 1 + rnd(5), cost});
        }
    }
    std::vector<int> p(t + 1);
    std::iota(p.begin(), p.end(), 0);
    std::shuffle(p.begin(), p.end(), rng);
    std::shuffle(arcs.begin(), arcs.end(), rng);
    MinCostFlow<int, ll> g(t + 1);
    for (auto e : arcs) g.add_edge(p[e.u], p[e.v], e.cap, e.cost);
    s = p[s];
    t = p[t];
    auto ref = g;
    auto [f, cost] = ref.slope(s, t).back();
    auto verify = [&](int sent, ll value) {
        std::vector<int> b(g.size());
        Wide total = 0;
        for (auto e : g.edges()) {
            assert(0 <= e.flow && e.flow <= e.cap);
            b[e.from] += e.flow;
            b[e.to] -= e.flow;
            total += Wide(e.flow) * e.cost;
        }
        b[s] -= sent;
        b[t] += sent;
        assert(total == value && b == std::vector<int>(g.size()));
    };
    assert(g.flow(s, t) == std::make_pair(f, cost));
    verify(f, cost);
    assert(g.flow(s, t) == std::make_pair(0, 0LL));
    g.reset();
    ref = g;
    int limit = 1 + rnd(std::min(n, m) - 1);
    auto part = ref.slope(s, t, limit).back();
    assert(g.flow(s, t, limit) == part);
    verify(part.first, part.second);
    assert(g.flow(s, t) == std::make_pair(f - part.first, cost - part.second));
    verify(f, cost);
}

void check_ordered() {
    // 始点辺と終点辺の間に行優先で置く。最後の 1 辺だけが int を外れる場合も試す。
    constexpr ll low = std::numeric_limits<int>::min(), high = std::numeric_limits<int>::max();
    for (ll last : {low - 1, low, high, high + 1}) {
        MinCostFlow<int, ll> g(10);
        for (int i = 0; i < 4; ++i) g.add_edge(8, i, 1, 0);
        for (int i = 0; i < 4; ++i)
            for (int j = 0; j < 4; ++j)
                g.add_edge(i, 4 + j, 2, i != j ? high : i == 3 ? last : low);
        for (int j = 0; j < 4; ++j) g.add_edge(4 + j, 9, 1, 0);
        assert(g.flow(8, 9) == std::make_pair(4, 3 * low + last));
        for (int k = 0; k < 16; ++k) assert(g.get_edge(4 + k).flow == (k % 5 == 0));
    }

    // 4 × 5 行列の内部に始点辺がもう 1 本あれば、4 を超えて流せる。
    MinCostFlow<int, ll> g(11);
    for (int i = 0; i < 4; ++i) g.add_edge(9, i, 1, 0);
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 5; ++j) {
            if (i == 2 && j == 2) g.add_edge(9, i, 1, 0);
            else g.add_edge(i, 4 + j, 1, 0);
        }
    }
    for (int j = 0; j < 5; ++j) g.add_edge(4 + j, 10, 1, 0);
    assert(g.flow(9, 10) == std::make_pair(5, 0LL));
}

// 端点の辺を後置する行優先の入力。登録・送流の途中での参照やコピーも調べる。
void check_construction(int n, int m) {
    using Graph = MinCostFlow<int, ll>;
    using Point = std::pair<int, ll>;
    int s = n + m, t = s + 1, count = n * m;
    // 右側の最後の n 列を順に選ぶのが唯一の最適解。
    std::vector<Graph::Edge> expected;
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < m; ++j) {
            bool use = j == m - n + i;
            expected.push_back({i, n + j, 1, use, use ? -3 : 0});
        }
    }
    for (int j = 0; j < m; ++j) {
        if (j < n) expected.push_back({s, j, 1, 1, 0});
        expected.push_back({n + j, t, 1, j >= m - n, 0});
    }
    int full = int(expected.size());
    auto append = [&](Graph& h, int end) {
        for (int k = h.edge_count(); k < end; ++k) {
            auto e = expected[k];
            assert(h.add_edge(e.from, e.to, e.cap, e.cost) == k);
        }
    };
    auto inspect = [&](const Graph& h, int len, bool sent) {
        assert(h.edge_count() == len);
        assert(h.get_edge(len - 1).to == expected[len - 1].to);
        auto all = h.edges();
        assert(int(all.size()) == len);
        for (int k = 0; k < len; ++k) {
            auto ref = expected[k];
            for (auto e : {h.get_edge(k), all[k]}) {
                assert(e.from == ref.from && e.to == ref.to && e.cap == ref.cap && e.cost == ref.cost);
                assert(e.flow == (sent ? ref.flow : 0));
            }
        }
    };
    Graph g(t + 1);
    g.reserve(full);
    append(g, count - 1);
    auto broken = g, mixed = g;
    append(g, full);
    // 最後の 1 辺だけ列を変えると、先頭行と最終行で最安列が衝突する。
    assert(broken.add_edge(n - 1, m, 1, -3) == count - 1);
    append(broken, full);
    assert(broken.flow(s, t) == Point(n, -3LL * (n - 1)));
    assert(broken.get_edge(count - 1).to == m);

    // 最後の行の途中から一般グラフに変え、int に収まらない費用の辺を追加する。
    constexpr ll toll = 1LL << 40;
    inspect(mixed, count - 1, false);
    assert(mixed.add_edge(s, t, 2, toll) == count - 1);
    mixed.add_edge(s, 0, 1, 0);
    mixed.add_edge(m, t, 1, 0);
    assert(mixed.flow(s, t) == Point(3, 2 * toll - 3));
    assert(mixed.get_edge(m - n).flow == 1 && mixed.get_edge(count - 1).flow == 2);

    auto part = g;
    assert(g.flow(s, t, 0) == Point(0, 0));
    assert(g.flow(s, t, n) == Point(n, -3LL * n));
    inspect(g, full, true);
    assert(part.flow(s, t, n - 1) == Point(n - 1, -3LL * (n - 1)));
    assert(part.flow(s, t) == Point(1, -3));
    inspect(part, full, true);
    auto solved = g;
    g.reset();
    inspect(g, full, false);
    inspect(solved, full, true);
    assert((g.slope(s, t) == std::vector<Point>{{0, 0}, {n, -3LL * n}}));
    inspect(g, full, true);
    assert(solved.add_edge(s, t, 2, toll) == full);
    assert(solved.flow(s, t) == Point(2, 2 * toll));
}

template<class Cost>
void check_rollback(Cost c) {
    MinCostFlow<int, Cost> g(10);
    for (int i = 0; i < 4; ++i) {
        g.add_edge(8, i, 1, 0);
        g.add_edge(4 + i, 9, 1, 0);
        for (int j = 0; j < 4; ++j) g.add_edge(i, 4 + j, 1, c);
    }
    try {
        (void)g.flow(8, 9);
        assert(false);
    } catch (const std::overflow_error&) {}
    for (auto e : g.edges()) assert(e.flow == 0);
    assert(g.flow(8, 9, 1) == std::make_pair(1, c));
}

void check_structured() {
    // 最小距離の候補列が複数ある途中で、より短い距離の列が見つかる。
    check(Matrix<int>{{0, -1, 2, -1, 1}, {1, -1, 1, -1, -1},
                      {1, 1, 0, -1, -1}, {2, 2, 1, 0, 0}}, -2);
    // 内部の距離計算を 64 bit から 128 bit に切り替える境界。
    for (ll x : {hi / 8, hi / 8 + 1})
        check(Matrix<ll>{{-x, x, x}, {-x, x, x}, {x, -x, 0}}, -x);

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
    check_column_boundaries();
    check_construction(17, 19);
    check_construction(257, 257);
    check_ordered();
    check_structured();
    for (auto type : {Pattern::Complete, Pattern::Parallel, Pattern::Missing, Pattern::Cross,
                      Pattern::DuplicateSource, Pattern::NonUnit, Pattern::Toll, Pattern::Extreme}) {
        check_network(4, 4, type);
        check_network(5, 13, type);
        check_network(17, 6, type);
        for (int i = 0; i < 32; ++i) check_network(4 + rnd(15), 4 + rnd(15), type);
    }
    check_rollback(hi);
    check_rollback(lo);
    check_rollback(1000000000);
}
