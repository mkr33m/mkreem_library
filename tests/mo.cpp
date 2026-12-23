#include "../Algorithm/Mo.hpp"
#include "../Algorithm/MoWithUpdates.hpp"
#include "../Algorithm/RollbackMo.hpp"
#include "../Algorithm/TreeMo.hpp"
#include <climits>
#include <cstdlib>
#include <deque>
#include <iostream>
#include <memory>
#include <random>
#include <set>
#include <string>

namespace {
void check(bool ok) {
    if (!ok) std::abort();
}

std::mt19937 rng(17320508);
int pick(int n) { return int(rng() % unsigned(n)); }
using Interval = std::pair<int, int>;

Interval interval(int n) {
    int l = pick(n + 1), r = pick(n + 1);
    if (l > r) std::swap(l, r);
    return {l, r};
}

void check_mo(int n, int count, MoOrder order, int width, bool skip) {
    std::deque<int> window;
    long long moves = 0;
    auto al = [&](int i) {
        check(0 <= i && i < n && (window.empty() || i + 1 == window.front()));
        window.push_front(i);
        ++moves;
    };
    auto ar = [&](int i) {
        check(0 <= i && i < n && (window.empty() || i == window.back() + 1));
        window.push_back(i);
        ++moves;
    };
    auto dl = [&](int i) {
        check(!window.empty() && window.front() == i);
        window.pop_front();
        ++moves;
    };
    auto dr = [&](int i) {
        check(!window.empty() && window.back() == i);
        window.pop_back();
        ++moves;
    };
    Mo mo(n, al, ar, dl, dr);
    Mo batch(n, [&](int l, int r) { check(l < r); while (r > l) al(--r); },
                [&](int l, int r) { check(l < r); while (l < r) ar(l++); },
                [&](int l, int r) { check(l < r); while (l < r) dl(l++); },
                [&](int l, int r) { check(l < r); while (r > l) dr(--r); });
    auto configure = [&](auto& x) {
        check(x.empty() && x.get_order().empty() && x.get_move_count() == 0);
        x.reserve(count);
        x.set_order(order);
        x.set_block_size(width);
        x.set_move_cost(2, 3);
        x.set_move_cost(0, 7, 2, 1);
        x.set_start_from_first(skip);
    };
    configure(mo);
    configure(batch);
    std::vector<Interval> qs;
    for (int i = 0; i < count; ++i) {
        if (i == count / 2) mo.build();
        auto q = i % 4 ? interval(n) : Interval{n, n};
        qs.push_back(q);
        mo.add_query(q.first, q.second);
        batch.add_query(q.first, q.second);
    }
    mo.build();
    const auto ids = mo.get_order();
    check(ids == batch.get_order() && int(ids.size()) == count);
    std::set<Interval> seen;
    Interval prev{-1, -1};
    for (int id : ids) {
        if (qs[id] != prev) check(seen.insert(qs[id]).second);
        prev = qs[id];
    }
    const auto expected = mo.get_move_count();
    for (int k : {0, 1, 2, 4, 8}) {
        std::vector<int> hits(count);
        moves = 0;
        int index = 0;
        auto output = [&](int id) {
            check(ids[index++] == id && ++hits[id] == 1);
            auto [l, r] = qs[id];
            check(int(window.size()) == r - l);
            for (int j = l; j < r; ++j) check(window[j - l] == j);
        };
        if (k == 0) batch.solve_batch(output);
        if (k == 1) mo.solve_unrolled<1>(output);
        if (k == 2) mo.solve_unrolled<2>(output);
        if (k == 4) mo.solve_unrolled<4>(output);
        if (k == 8) mo.solve_unrolled<8>(output);
        check(index == count && expected == moves);
        if (k == 0) batch.reset_batch();
        else mo.reset();
        check(window.empty());
    }
    mo.clear();
    check(mo.empty() && mo.get_order().empty());
    mo.add_query(0, n);
    check(mo.solve_all([&] { return int(window.size()); }) == std::vector<int>{n});
    mo.reset();
    mo.reset();
    check(window.empty());
}

void check_api() {
    int sum = 0;
    auto add = [&](int i) { sum += i; };
    auto del = [&](int i) { sum -= i; };
    Mo<decltype(add), decltype(del)> legacy(10, add, del);
    legacy.add_query(3, 6);
    legacy.solve([&](int id) { check(id == 0 && sum == 12); });
    check(sum == 12);
    legacy.reset();
    check(sum == 0);
    Mo mo(10, [&, p = std::make_unique<int>(1)](int i) { sum += i * *p; }, del);
    mo.add_query(4, 8);
    mo.add_query(1, 3);
    struct Answer {
        const int value;
        explicit Answer(int v) : value(v) {}
    };
    auto ans = mo.solve_all([&] { return Answer(sum); });
    check(ans[0].value == 22 && ans[1].value == 3);
    mo.reset();
    auto ptr = mo.solve_all([&] { return std::make_unique<int>(sum); });
    check(*ptr[0] == 22 && *ptr[1] == 3);
    mo.reset();
    mo.set_order(MoOrder::Snake);
    mo.set_block_size(10);
    check(mo.get_order() == std::vector<int>({1, 0}));
    mo.set_start_from_first(true);
    check(mo.get_move_count() == 10);
    mo.set_move_cost(0, 0);
    mo.set_order(MoOrder::Hilbert);
    mo.add_query(1, 3);
    check(mo.get_order().size() == 3);
    Mo huge(INT_MAX, add, del);
    huge.add_query(INT_MAX, INT_MAX);
    check(huge.get_move_count() == 2LL * INT_MAX);
    huge.set_start_from_first(true);
    check(huge.get_move_count() == 0);
    huge.add_query(INT_MAX - 2, INT_MAX);
    huge.add_query(0, 0);
    huge.set_block_size(INT_MAX);
    huge.set_order(MoOrder::Snake);
    check(huge.get_order() == std::vector<int>({2, 1, 0}));
}

void check_skewed_sample() {
    // 標本だけを見るとすべて同じ点。全体では幅 1 にすると右端が激しく動く。
    const int n = 100000, m = 8192;
    Mo mo(n, [](int) {}, [](int) {});
    for (int i = 0; i < m; ++i) {
        if (i % 16 == 8) mo.add_query(0, 0);
        else mo.add_query(i, (i & 1) ? n : i);
    }
    check(mo.get_move_count() <= 4.0 * n * std::sqrt(m) + m);
}

void check_keys() {
    for (int depth = 0; depth <= 6; ++depth) {
        const int n = 1 << depth;
        std::vector<Interval> points(n * n, {-1, -1});
        for (int i = 0; i < n; ++i) for (int j = 0; j < n; ++j) {
            auto key = mo_detail::hilbert(i, j, depth);
            check(key < points.size() && points[key].first == -1);
            points[key] = {i, j};
        }
        for (int k = 1; k < n * n; ++k)
            check(std::abs(points[k].first - points[k-1].first)
                + std::abs(points[k].second - points[k-1].second) == 1);
    }
    for (int n : {1, 17, 200000, INT_MAX}) {
        Mo mo(n, [](int) {}, [](int) {});
        std::vector<Interval> qs;
        for (int i = 0; i < 8192; ++i) {
            int x = int(rng() % (unsigned(n) + 1)), y = int(rng() % (unsigned(n) + 1));
            if (x > y) std::swap(x, y);
            if (i % 11 == 0) x = y = n;
            qs.emplace_back(x, y);
            mo.add_query(x, y);
        }
        for (int width : {1, 13, INT_MAX}) {
            mo.set_block_size(width);
            for (MoOrder kind : {MoOrder::Snake, MoOrder::Hilbert, MoOrder::Morton}) {
                mo.set_order(kind);
                auto ids = mo.get_order();
                mo_detail::Ordering key(kind, width, mo_detail::bits(n));
                auto get = [&](int id) { return key.key({qs[id].first, qs[id].second}); };
                check(std::is_sorted(ids.begin(), ids.end(), [&](int i, int j) { return get(i) < get(j); }));
                if (kind == MoOrder::Snake) {
                    check(std::is_sorted(ids.begin(), ids.end(), [&](int i, int j) {
                        auto [x, y] = qs[i];
                        auto [u, v] = qs[j];
                        if (x / width != u / width) return x < u;
                        if (y != v) return (x / width & 1) ? y > v : y < v;
                        return x < u;
                    }));
                }
                std::sort(ids.begin(), ids.end());
                for (int i = 0; i < mo.size(); ++i) check(ids[i] == i);
            }
        }
    }
}

void check_rollback(int n, int width, RollbackMode mode) {
    bool add = mode == RollbackMode::Add;
    std::vector<int> log, state(n, !add);
    RollbackMo mo(n, [&](int i) {
        check(0 <= i && i < n && state[i] != add);
        state[i] = add;
        log.push_back(i);
    }, [&] { return log.size(); }, [&](std::size_t saved) {
        while (log.size() > saved) {
            state[log.back()] = !add;
            log.pop_back();
        }
    }, mode);
    mo.set_block_size(width);
    mo.reserve(50);
    check(mo.empty());
    mo.solve([](int) { check(false); });
    std::vector<std::vector<int>> expected;
    for (int k = 0; k < 50; ++k) {
        auto [l, r] = k == 0 ? Interval{n, n} : interval(n);
        mo.add_query(l, r);
        expected.emplace_back(n);
        std::fill(expected.back().begin() + l, expected.back().begin() + r, 1);
    }
    for (int rep = 0; rep < 2; ++rep) {
        check(mo.solve_all([&] { return state; }) == expected);
        check(log.empty() && state == std::vector<int>(n, !add));
    }
    mo.clear();
    check(mo.empty());
}

void check_updates(int n, int width) {
    std::vector<int> a(n), state(n, -1);
    for (int& x : a) x = pick(10);
    MoWithUpdates mo(a, [&](int i, int x) {
        check(0 <= i && i < n && state[i] == -1);
        state[i] = x;
    }, [&](int i, int x) {
        check(0 <= i && i < n && state[i] == x);
        state[i] = -1;
    });
    mo.set_block_size(width);
    mo.reserve(120, 120);
    if (n) {
        mo.add_update(0, 42);
        mo.solve([](int) { check(false); });
        mo.clear();
    }
    std::vector<std::vector<int>> expected;
    for (int k = 0; k < 120; ++k) {
        if (n && pick(2)) {
            int i = pick(2) ? pick(n) : 0;
            mo.add_update(i, a[i] = pick(10));
        } else {
            auto [l, r] = interval(n);
            mo.add_query(l, r);
            expected.emplace_back(n, -1);
            std::copy(a.begin() + l, a.begin() + r, expected.back().begin() + l);
        }
    }
    for (int rep = 0; rep < 2; ++rep) {
        check(mo.solve_all([&] { return state; }) == expected);
        check(state == std::vector<int>(n, -1));
    }
    mo.clear();
    check(mo.empty());
}

void check_tree(int n, MoOrder order) {
    Tree<long long> tree(n, pick(n));
    std::vector<std::vector<std::pair<int, int>>> adj(n);
    for (int i = 1; i < n; ++i) {
        int p = pick(i);
        tree.add_edge(i, p, pick(100));
        adj[p].emplace_back(i, i - 1);
        adj[i].emplace_back(p, i - 1);
    }
    tree.build();
    for (auto mode : {TreeMoMode::Vertex, TreeMoMode::Edge}) {
        bool vertex = mode == TreeMoMode::Vertex;
        std::vector<int> state(n - !vertex);
        TreeMo mo(tree, [&](int i) {
            check(0 <= i && i < int(state.size()) && state[i] == 0);
            state[i] = 1;
        }, [&](int i) {
            check(0 <= i && i < int(state.size()) && state[i] == 1);
            state[i] = 0;
        }, mode);
        mo.set_order(order);
        mo.reserve(n * n);
        std::vector<std::vector<int>> expected;
        for (int u = 0; u < n; ++u) {
            auto dfs = [&](auto&& self, int v, int p, std::vector<int> path) -> void {
                if (vertex) path[v] = 1;
                mo.add_query(u, v);
                expected.push_back(path);
                for (auto [to, id] : adj[v]) if (to != p) {
                    if (!vertex) path[id] = 1;
                    self(self, to, v, path);
                    if (!vertex) path[id] = 0;
                }
            };
            dfs(dfs, u, -1, state);
        }
        mo.build();
        check(int(mo.get_order().size()) == mo.size());
        for (int rep = 0; rep < 2; ++rep) {
            check(mo.solve_all([&] { return state; }) == expected);
            check(std::count(state.begin(), state.end(), 1) == 0);
        }
        mo.clear();
        check(mo.empty());
    }
}

void check_hilbert() {
    for (int depth = 0; depth <= 31; ++depth) {
        for (int t = 0; t < 1000; ++t) {
            unsigned x = rng() & ((1u << depth) - 1);
            unsigned y = rng() & ((1u << depth) - 1);
            auto got = mo_detail::hilbert(x, y, depth);
            std::uint64_t key = 0;
            for (int i = depth - 1; i >= 0; --i) {
                unsigned a = (x >> i) & 1, b = (y >> i) & 1;
                key = key * 4 + ((3 * a) ^ b);
                if (!b) {
                    if (a) { x = ~x; y = ~y; }
                    std::swap(x, y);
                }
            }
            check(got == key);
        }
    }
}

void check_plans() {
    const int n = 100000;
    Mo line(n, [](int) {}, [](int) {});
    for (int i = 0; i <= n; ++i) line.add_query(i, i);
    check(line.get_move_count() == 2 * n);
    std::vector<Interval> qs;
    for (int i = 0; i < 100; ++i) {
        auto [l, r] = interval(n);
        qs.emplace_back(l, r);
    }
    long long sum = 0;
    Mo values(n, [&](int i) { sum += i; }, [&](int i) { sum -= i; });
    for (int j = 0; j < 100; ++j) for (auto [l, r] : qs) {
        values.add_query(l, r);
    }
    check(values.get_move_count() <= 4LL * n * 10 + 100);
    std::vector<int> hits(values.size());
    values.solve([&](int id) {
        auto [l, r] = qs[id % 100];
        check(++hits[id] == 1 && sum == 1LL * (l + r - 1) * (r - l) / 2);
    });
    check(std::count(hits.begin(), hits.end(), 1) == values.size());
}

template<class T>
void check_static(const std::vector<T>& a, const std::vector<Interval>& qs) {
    auto inv = mo_range_inversions(a, qs);
    auto distinct = mo_range_distinct(a, qs);
    check(inv.size() == qs.size() && distinct.size() == qs.size());
    for (int id = 0; id < int(qs.size()); ++id) {
        auto [l, r] = qs[id];
        long long count = 0;
        for (int i = l; i < r; ++i)
            for (int j = i + 1; j < r; ++j) count += a[j] < a[i];
        check(inv[id] == count);
        check(distinct[id] == int(std::set<T>(a.begin() + l, a.begin() + r).size()));
    }
}

void check_static_queries() {
    check_static<int>({}, {});
    check_static<int>({}, {{0, 0}});
    check_static<long long>({LLONG_MAX, 0, LLONG_MIN, 0}, {{1, 4}, {0, 4}, {0, 1}});
    check_static<bool>({1, 0, 0, 1}, {{0, 2}, {0, 4}, {3, 4}});
    check_static<unsigned>({UINT_MAX, 0, UINT_MAX, 1}, {{0, 4}, {1, 4}});
    check_static<std::string>({"a", "a", "b"}, {{0, 3}, {0, 0}});
    for (int n = 1; n <= 40; ++n) {
        std::vector<int> a(n);
        for (int& x : a) x = pick(9) - 4;
        a[0] = INT_MAX;
        a.back() = INT_MIN;
        std::vector<Interval> qs;
        for (int l = 0; l <= n; ++l) for (int r = l; r <= n; ++r) qs.emplace_back(l, r);
        std::shuffle(qs.begin(), qs.end(), rng);
        check_static(a, qs);
    }
    // 長さだけでは決まらない問い合わせを 256 件前後用意し、64 ビット境界をまたぐ。
    for (int q : {255, 256, 4096}) {
        std::vector<int> a(192);
        std::iota(a.begin(), a.end(), 0);
        for (int i = 1; i < 192; i += 3) a[i] = a[i - 1];
        std::vector<Interval> qs;
        for (int i = 0; i < q; ++i) {
            int l = pick(136);
            qs.emplace_back(l, l + 2 + pick(55));
        }
        check_static(a, qs);
    }
    const int n = 100000;
    std::vector<int> a(n);
    std::iota(a.rbegin(), a.rend(), -n / 2);
    std::vector<Interval> qs{{0, n}, {n, n}, {1, n}, {0, n}};
    auto ans = mo_range_inversions(a, qs);
    check(ans[0] == 1LL * n * (n - 1) / 2 && ans[1] == 0);
    check(ans[2] == ans[0] - (n - 1) && ans[3] == ans[0]);
    check(mo_range_distinct(a, qs) == std::vector<int>({n, 0, n - 1, n}));
}

void check_rollback_batch() {
    for (auto mode : {RollbackMode::Add, RollbackMode::Delete}) {
        const int sign = mode == RollbackMode::Add ? 1 : -1;
        for (int width : {0, 1, 7, INT_MAX}) {
            constexpr int n = 53;
            std::vector<int> active(n, sign < 0), log;
            auto initial = active;
            RollbackMo mo(n, [&](int l, int r) {
                check(0 <= l && l < r && r <= n);
                for (int i = l; i < r; ++i) {
                    check(active[i] == (sign < 0));
                    active[i] += sign;
                    log.push_back(i);
                }
            }, [&] { return log.size(); }, [&](std::size_t k) {
                while (log.size() > k) {
                    active[log.back()] -= sign;
                    log.pop_back();
                }
            }, mode);
            mo.set_block_size(width);
            std::vector<Interval> qs;
            for (int i = 0; i < 5000; ++i) {
                auto [l, r] = interval(n);
                if (i % 2) r = n;
                mo.add_query(l, r);
                qs.emplace_back(l, r);
            }
            for (int rep = 0; rep < 2; ++rep) {
                std::vector<int> hits(mo.size());
                mo.solve_batch([&](int id) {
                    check(++hits[id] == 1);
                    auto [l, r] = qs[id];
                    for (int j = 0; j < n; ++j) check(active[j] == (l <= j && j < r));
                });
                check(std::count(hits.begin(), hits.end(), 1) == mo.size());
                check(log.empty() && active == initial);
            }
        }
    }
}

void check_tree_skips() {
    constexpr int n = 1025;
    for (auto mode : {TreeMoMode::Vertex, TreeMoMode::Edge}) {
        const bool vertex = mode == TreeMoMode::Vertex;
        int calls = 0;
        std::set<int> active;
        auto add = [&](int id) { ++calls; check(active.insert(id).second); };
        auto del = [&](int id) { ++calls; check(active.erase(id) == 1); };
        // 元の木が破棄されても使用可能。星の中間にある葉はすべて相殺される。
        auto star = [&] {
            Tree<int> tree(n, n - 1);
            for (int i = 0; i < n - 1; ++i) tree.add_directed_edge(n - 1, n - 2 - i);
            tree.build();
            return TreeMo(tree, add, del, mode);
        }();
        star.add_query(n - 2, 1);
        std::set<int> expected = vertex ? std::set<int>{1, n - 2, n - 1} : std::set<int>{0, n - 3};
        star.solve([&](int id) { check(id == 0 && active == expected); });
        check(active.empty() && calls <= 8);

        // 根からの一本道では頂点番号と辺 ID の並びが逆になる。
        Tree<int> tree(n, n - 1);
        for (int i = n - 1; i > 0; --i) tree.add_edge(i, i - 1);
        tree.build();
        TreeMo chain(tree, add, del, mode);
        chain.add_query(3, 8);
        chain.add_query(n - 1, n - 1);
        chain.add_query(0, n - 1);
        chain.solve([&](int id) {
            std::set<int> target;
            const int l = id == 0 ? 3 : id == 1 ? n - 1 : 0;
            const int r = id == 0 ? 8 : n - 1;
            for (int v = l; v < r; ++v) target.insert(vertex ? v : n - 2 - v);
            if (vertex) target.insert(r);
            check(active == target);
        });
        check(active.empty());
    }
}

void check_update_order() {
    // 先頭の代入だけが有効。時刻の異なる照会がなく、通常の Mo を使える。
    int sum = 0;
    MoWithUpdates same(std::vector<int>{1, 2, 3}, [&](int, int x) { sum += x; },
                       [&](int, int x) { sum -= x; });
    same.add_update(1, 4);
    same.add_update(1, 9);
    same.add_query(0, 3);
    same.add_query(1, 2);
    same.add_query(3, 3);
    same.add_update(1, 42);
    for (int width : {0, INT_MAX}) {
        same.set_block_size(width);
        check(same.solve_all([&] { return sum; }) == std::vector<int>({13, 9, 0}));
        check(sum == 0);
    }

    for (bool fixed_left : {false, true}) {
        std::vector<int> a(97), expected;
        MoWithUpdates fixed(a, [&](int, int x) { sum += x; }, [&](int, int x) { sum -= x; });
        for (int k = 0; k < 1000; ++k) {
            int i = pick(97);
            fixed.add_update(i, a[i] = pick(100));
            int l = fixed_left ? 0 : pick(98), r = fixed_left ? pick(98) : 97;
            fixed.add_query(l, r);
            expected.push_back(std::accumulate(a.begin() + l, a.begin() + r, 0));
        }
        check(fixed.solve_all([&] { return sum; }) == expected && sum == 0);
    }

    // 幅 1 ならセル数は 257^2。疎な比較ソートと基数ソートの切り替え前後を確認する。
    for (int count : {4095, 4096}) {
        constexpr int n = 256;
        std::vector<int> a(n), active(n, -1), expected;
        MoWithUpdates mo(a, [&](int i, int x) {
            check(active[i] == -1);
            active[i] = x;
            sum += x;
        }, [&](int i, int x) {
            check(active[i] == x);
            active[i] = -1;
            sum -= x;
        });
        for (int k = 0; k < count; ++k) {
            if (k % 64 == 0) {
                const int i = (k / 64 * 17) % n;
                mo.add_update(i, a[i] = k + 1);
            }
            int l = k * 19 % (n + 1), r = k * 73 % (n + 1);
            if (l > r) std::swap(l, r);
            mo.add_query(l, r);
            int want = 0;
            for (int i = l; i < r; ++i) want += a[i];
            expected.push_back(want);
        }
        for (int width : {1, 0, INT_MAX}) {
            mo.set_block_size(width);
            check(mo.solve_all([&] { return sum; }) == expected);
            check(sum == 0 && active == std::vector<int>(n, -1));
        }
    }
}
} // namespace

int main() {
    check_api();
    check_keys();
    check_skewed_sample();
    Tree<int> empty(0);
    TreeMo no_queries(empty, [](int) {}, [](int) {});
    no_queries.solve([](int) { check(false); });
    int ones = 0;
    MoWithUpdates binary(std::vector<bool>{true, false}, [&](int, bool x) { ones += x; },
                         [&](int, bool x) { ones -= x; });
    binary.add_query(0, 2);
    binary.add_update(1, true);
    binary.add_query(1, 2);
    check(binary.solve_all([&] { return ones; }) == std::vector<int>({1, 1}));
    for (auto kind : {MoOrder::Auto, MoOrder::Snake, MoOrder::Hilbert, MoOrder::Morton}) {
        check_mo(0, 0, kind, 0, false);
        check_mo(0, 4, kind, 1, true);
        check_mo(31, 7000, kind, 0, true);
        for (int i = 0; i < 50; ++i) {
            int n = pick(48), width = i % 3 ? pick(60) : 0;
            check_mo(n, pick(180), kind, width, i % 2);
            check_tree(1 + pick(20), kind);
            check_updates(n, width);
            check_rollback(n, width, RollbackMode::Add);
            check_rollback(n, width, RollbackMode::Delete);
        }
    }
    check_hilbert();
    check_plans();
    check_static_queries();
    check_rollback_batch();
    check_update_order();
    check_tree_skips();
    std::cout << "Mo regression tests passed\n";
}
