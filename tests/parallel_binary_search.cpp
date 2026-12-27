#include "../Algorithm/parallel_binary_search.hpp"
#include "../DataStructure/RollbackUnionFind.hpp"
#include "../DataStructure/UnionFind.hpp"
#include <algorithm>
#include <climits>
#include <cstdlib>
#include <numeric>
#include <random>
#include <stdexcept>
#include <utility>
#include <vector>

static std::mt19937 rng(180002);
static int pick(int n) { return int(rng() % n); }
static void check(bool ok) { if (!ok) std::abort(); }

static void dimensions(int m, int q) {
    // 空の問い合わせや不正な引数では入力側の状態に触れない。
    auto unused = [](auto...) -> int { std::abort(); };
    for (bool rollback : {false, true}) {
        try {
            auto ans = rollback
                ? parallel_binary_search_rollback(m, q, unused, unused, unused, unused)
                : parallel_binary_search(m, q, unused, unused, unused);
            check(0 <= m && m < INT_MAX && q == 0 && ans.empty());
        } catch (const std::invalid_argument&) {
            check(m < 0 || m == INT_MAX || q < 0);
        }
    }
}

// 判定結果が t >= target[id] となる問題。巨大な時刻でも更新は区間単位で済む。
static void thresholds(int m, const std::vector<int>& target) {
    const int q = int(target.size());
    int depth = 0;
    for (int n = m + 1; n; n >>= 1) ++depth;  // ceil(log2(m + 2))
    for (bool rollback : {false, true}) {
        std::vector<int> calls(q);
        int time = rollback ? 0 : -1, rounds = 0;
        auto reset = [&] {
            time = 0;
            check(++rounds <= depth);
        };
        auto apply = [&](int l, int r) {
            check(time == l && 0 <= l && l < r && r <= m);
            time = r;
        };
        auto test = [&](int id, int t) {
            check(0 <= id && id < q && 0 <= t && t <= m && time == t);
            check(++calls[id] <= depth);
            return t >= target[id];
        };
        struct Token { int value; };
        auto save = [&] { return Token{time}; };
        auto restore = [&](Token s) {
            check(0 <= s.value && s.value <= time);
            time = s.value;
        };
        auto ans = rollback
            ? parallel_binary_search_rollback(m, q, apply, test, save, restore)
            : parallel_binary_search(m, q, reset, apply, test);
        check(ans == target);
        if (rollback) check(time == 0);
    }
}

// 初期状態にも辺を持たせ、全頂点対の初連結時刻を成分ラベルの塗り替えで求める。
static void edges(int n, int m) {
    std::vector<std::pair<int, int>> edge(m);
    for (auto& e : edge) e = {pick(n), pick(n)};
    std::vector<int> color(n), expected(n * n, m + 1);
    std::iota(color.begin(), color.end(), 0);
    color[n - 1] = color[0];
    for (int t = 0; t <= m; ++t) {
        if (t) {
            auto [u, v] = edge[t - 1];
            int from = color[u], to = color[v];
            std::replace(color.begin(), color.end(), from, to);
        }
        for (int i = 0; i < n * n; ++i)
            if (color[i / n] == color[i % n] && expected[i] > t) expected[i] = t;
    }
    UnionFind uf(n);
    auto reset = [&] { uf.reset(); uf.merge(0, n - 1); };
    auto apply = [&](int i) { uf.merge(edge[i].first, edge[i].second); };
    auto test = [&](int id) { return uf.same(id / n, id % n); };
    check(parallel_binary_search(m, n * n, reset, apply, test) == expected);

    RollbackUnionFind history(n);
    history.merge(0, n - 1);
    const auto base = history.snapshot();
    auto add = [&](int i) {
        check(0 <= i && i < m && history.snapshot() == base + i);
        history.merge(edge[i].first, edge[i].second);
    };
    auto same = [&](int id) { return history.same(id / n, id % n); };
    auto save = [&] { return history.snapshot(); };
    auto restore = [&](std::size_t s) { history.rollback(s); };
    check(parallel_binary_search_rollback(m, n * n, add, same, save, restore) == expected);
    check(history.snapshot() == base && history.same(0, n - 1));
    check(history.component_count() == std::max(1, n - 1));
}

static void cumulative(int n, int m, int q) {
    struct Update { int x; long long delta; };
    struct Query { int l, r; long long limit; };
    std::vector<Update> updates(m);
    std::vector<Query> queries(q);
    for (auto& u : updates) u = {pick(n), pick(6) * 1000000000LL};
    std::vector<int> expected(q, m + 1);
    for (int id = 0; id < q; ++id) {
        auto& [l, r, limit] = queries[id];
        l = pick(n + 1);
        r = l + pick(n + 1 - l);
        limit = pick(m + 1) * 500000000LL;
        long long sum = 0;
        for (int t = 0; t <= m; ++t) {
            if (sum >= limit) {
                expected[id] = t;
                break;
            }
            if (t < m && l <= updates[t].x && updates[t].x < r) sum += updates[t].delta;
        }
    }
    std::vector<long long> values(n);
    int time = -1;
    auto reset = [&] {
        std::fill(values.begin(), values.end(), 0);
        time = 0;
    };
    auto apply = [&](int i) {
        check(0 <= i && i < m && i == time++);
        values[updates[i].x] += updates[i].delta;
    };
    auto test = [&](int id, int t) {
        check(time == t);
        auto [l, r, limit] = queries[id];
        return std::accumulate(values.begin() + l, values.begin() + r, 0LL) >= limit;
    };
    check(parallel_binary_search(m, q, reset, apply, test) == expected);
}

int main() {
    dimensions(0, 0);
    dimensions(INT_MAX - 1, 0);
    dimensions(-1, 2);
    dimensions(INT_MAX, 1);
    dimensions(3, -1);
    thresholds(INT_MAX - 1, {INT_MAX, 0, INT_MAX - 1, INT_MAX / 2, 1, INT_MAX - 2});
    for (int m = 0; m <= 257; ++m) {
        std::vector<int> target(m + 2);
        std::iota(target.begin(), target.end(), 0);
        std::shuffle(target.begin(), target.end(), rng);
        thresholds(m, target);
        thresholds(m, std::vector<int>(64, pick(m + 2)));
        thresholds(m, {pick(m + 2)});
    }
    for (int i = 0; i < 500; ++i) {
        edges(1 + pick(12), pick(51));
        cumulative(1 + pick(20), pick(70), pick(80));
    }
}
