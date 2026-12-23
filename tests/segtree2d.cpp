#include "../DataStructure/Segtree2D.hpp"
#include "../DataStructure/CompressedSegtree2D.hpp"

#include <algorithm>
#include <climits>
#include <cstdlib>
#include <iostream>
#include <map>
#include <optional>
#include <random>
#include <sstream>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace {
void check(bool ok, int line) {
    if (!ok) {
        std::cerr << "segtree2d: failed at line " << line << '\n';
        std::abort();
    }
}
#define CHECK(expr) check((expr), __LINE__)

std::mt19937 rng(721528);
int pick(int n) { return int(rng() % n); }
int sum(int a, int b) { return a + b; }
int zero() { return 0; }
int maximum(int a, int b) { return std::max(a, b); }
bool small(int v) { return v <= 10; }
int low() { return INT_MIN; }

template<auto op, auto e>
void dense(int h, int w) {
    auto value = [] { return pick(21) - (e() == 0 ? 0 : 10); };
    std::vector<std::vector<int>> a(h, std::vector<int>(w));
    int calls = 0;
    Segtree2D<int, op, e> tree(h, w, [&](int i, int j) {
        CHECK(i * w + j == calls++);
        return a[i][j] = value();
    });
    CHECK(calls == h * w && tree.height() == h && tree.width() == w);
    CHECK(tree.empty() == (h == 0 || w == 0));
    auto fold = [&](int t, int b, int l, int r) {
        int acc = e();
        for (int i = t; i < b; ++i)
            for (int j = l; j < r; ++j) acc = op(acc, a[i][j]);
        return acc;
    };
    for (int step = 0; step < 160; ++step) {
        if (step == 80) {
            tree.clear();
            for (auto& row : a) std::fill(row.begin(), row.end(), e());
        } else if (h && w && step) {
            int i = pick(h), j = pick(w), v = value();
            if (step & 1) {
                tree.set(i, j, v);
                a[i][j] = v;
            } else {
                tree.add(i, j, v);
                a[i][j] = op(a[i][j], v);
            }
            CHECK(tree.get(i, j) == a[i][j]);
        }
        int t = pick(h + 1), b = pick(h + 1), l = pick(w + 1), r = pick(w + 1);
        if (t > b) std::swap(t, b);
        if (l > r) std::swap(l, r);
        if (step % 8 == 0) t = l = 0;
        if (step % 9 == 0) b = h, r = w;
        int expected = fold(t, b, l, r);
        CHECK(tree.prod(t, b, l, r) == expected);
        CHECK(tree.prod(GridRect{t, b, l, r}) == expected);
        CHECK(tree.all_prod() == fold(0, h, 0, w));
        if (t < h) CHECK(tree.row_prod(t, l, r) == fold(t, t + 1, l, r));
        if (l < w) CHECK(tree.col_prod(l, t, b) == fold(t, b, l, l + 1));

        const int limit = step % 3 == 0 ? expected : step % 3 == 1 ? value() : e();
        auto ok = [&](int x) { return x <= limit; };
        int right = l, left = r, bottom = t, top = b;
        while (right < w && ok(fold(t, b, l, right + 1))) ++right;
        while (left > 0 && ok(fold(t, b, left - 1, r))) --left;
        while (bottom < h && ok(fold(t, bottom + 1, l, r))) ++bottom;
        while (top > 0 && ok(fold(top - 1, b, l, r))) --top;
        CHECK(tree.max_right(t, b, l, ok) == right);
        CHECK(tree.min_left(t, b, r, ok) == left);
        CHECK(tree.max_bottom(t, l, r, ok) == bottom);
        CHECK(tree.min_top(b, l, r, ok) == top);
    }
}

template<auto op, auto e>
void sparse(int nx, int ny) {
    using C = long long;
    using Tree = CompressedSegtree2D<int, op, e>;
    auto coord = [](int i, int n) -> C {
        if (i == 0) return LLONG_MIN;
        if (i == n - 1) return LLONG_MAX;
        return (i - n / 2) * 10000000007LL;
    };
    auto value = [] { return pick(21) - (e() == 0 ? 0 : 10); };
    std::map<std::pair<C, C>, int> a;
    std::vector<std::pair<C, C>> coords;
    std::vector<std::tuple<C, C, int>> initial;
    for (int i = 0; i < (nx && ny ? 4 * (nx + ny) : 0); ++i) {
        C x = coord(pick(nx), nx), y = coord(pick(ny), ny);
        int v = value();
        coords.emplace_back(x, y);
        initial.emplace_back(x, y, v);
        int& cell = a.emplace(coords.back(), e()).first->second;
        cell = op(cell, v);
    }
    Tree tree(initial), blank(coords);
    CHECK(int(a.size()) == tree.size() && tree.size() == blank.size());
    CHECK(a.empty() == tree.empty() && blank.all_prod() == e());
    CHECK(!tree.contains(-1, 1) && tree.id(-1, 1) == -1 && tree.get(-1, 1) == e());
    for (const auto& [p, v] : a) {
        auto [x, y] = p;
        int id = tree.id(x, y);
        CHECK(tree.contains(x, y) && id >= 0 && id < tree.size() && tree.point(id) == p);
        CHECK(tree.get(x, y) == v && tree.get(id) == v);
        CHECK(blank.contains(x, y) && blank.get(x, y) == e());
    }
    auto endpoint = [&](int n) {
        return n && pick(2) ? coord(pick(n), n) : (pick(2 * n + 1) - n) * 5000000001LL;
    };
    for (int step = 0; step < 500; ++step) {
        if (step == 250) {
            tree.clear();
            for (auto& item : a) item.second = e();
        } else if (step && !a.empty()) {
            auto p = coords[pick(int(coords.size()))];
            auto [x, y] = p;
            int id = tree.id(x, y), v = value();
            if (step % 4 == 0) tree.set(x, y, v);
            if (step % 4 == 1) tree.add(x, y, v);
            if (step % 4 == 2) tree.set(id, v);
            if (step % 4 == 3) tree.add(id, v);
            a[p] = (step & 1) ? op(a[p], v) : v;
            CHECK(tree.get(id) == a[p] && tree.get(x, y) == a[p]);
        }
        C l = endpoint(nx), r = endpoint(nx), d = endpoint(ny), u = endpoint(ny);
        if (l > r) std::swap(l, r);
        if (d > u) std::swap(d, u);
        int expected = e(), total = e();
        for (const auto& [p, v] : a) {
            auto [x, y] = p;
            if (l <= x && x < r && d <= y && y < u) expected = op(expected, v);
            total = op(total, v);
        }
        CHECK(tree.all_prod() == total && tree.prod(l, r, d, u) == expected);
        const int limit = step % 3 == 0 ? expected : step % 3 == 1 ? value() : e();
        auto ok = [&](int s) { return s <= limit; };
        std::optional<C> forward, backward;
        int acc = e();
        for (const auto& entry : a) {
            const C x = entry.first.first, y = entry.first.second;
            if (l <= x && d <= y && y < u) {
                acc = op(acc, entry.second);
                if (!ok(acc)) { forward = x; break; }
            }
        }
        acc = e();
        for (auto it = a.rbegin(); it != a.rend(); ++it) {
            const C x = it->first.first, y = it->first.second;
            if (x < r && d <= y && y < u) {
                acc = op(acc, it->second);
                if (!ok(acc)) { backward = x; break; }
            }
        }
        CHECK(tree.max_right_x(l, d, u, ok) == forward);
        CHECK(tree.min_left_x(r, d, u, ok) == backward);
    }
}

using C = long long;
using Point = std::pair<C, C>;

void indexed(std::vector<Point> points) {
    std::sort(points.begin(), points.end());
    points.erase(std::unique(points.begin(), points.end()), points.end());
    int n = int(points.size());
    std::vector<std::tuple<C, C, int>> initial;
    std::vector<C> xs, ys;
    for (auto [x, y] : points) {
        initial.emplace_back(x, y, 1);
        initial.emplace_back(x, y, 2);
        // 半開区間の右端に LLONG_MAX 自体は含められない。
        if (y != LLONG_MAX) xs.push_back(x);
        if (x != LLONG_MAX) ys.push_back(y);
    }
    std::sort(ys.begin(), ys.end());
    using Tree = CompressedSegtree2D<int, sum, zero>;
    Tree tree(std::move(initial)), blank(points);
    CHECK(tree.size() == n && tree.all_prod() == 3 * n && blank.all_prod() == 0);
    auto probe = [&](C x, C y) {
        Point p{x, y};
        auto it = std::lower_bound(points.begin(), points.end(), p);
        int id = it != points.end() && *it == p ? int(it - points.begin()) : -1;
        CHECK(tree.id(x, y) == id && blank.id(x, y) == id);
        CHECK(tree.contains(x, y) == (id >= 0));
        CHECK(tree.get(x, y) == (id >= 0 ? 3 : 0));
    };
    for (int i = 0; i < n; ++i) {
        auto [x, y] = points[i];
        CHECK(tree.point(i) == points[i] && tree.get(i) == 3);
        probe(x, y);
        if (y != LLONG_MIN) probe(x, y - 1);
        if (y != LLONG_MAX) probe(x, y + 1);
        if (x != LLONG_MAX) probe(x + 1, y);
        blank.set(x, y, 2);
        blank.add(i, 1);
        CHECK(blank.get(x, y) == 3);
    }
    auto prefix = [&](C v) {
        int x = int(std::lower_bound(xs.begin(), xs.end(), v) - xs.begin());
        int y = int(std::lower_bound(ys.begin(), ys.end(), v) - ys.begin());
        CHECK(tree.prod(LLONG_MIN, v, LLONG_MIN, LLONG_MAX) == 3 * x);
        CHECK(blank.prod(LLONG_MIN, LLONG_MAX, LLONG_MIN, v) == 3 * y);
    };
    for (auto [x, y] : points) {
        prefix(x);
        prefix(y);
        if (y != LLONG_MAX) prefix(y + 1);
    }
    for (int it = 0; it < 80 && n; ++it) {
        C l = points[pick(n)].first, r = points[pick(n)].first;
        C d = points[pick(n)].second, u = points[pick(n)].second;
        if (l > r) std::swap(l, r);
        if (d > u) std::swap(d, u);
        if (it % 3 == 0) u = LLONG_MAX;
        std::vector<C> active;
        for (auto [x, y] : points) if (d <= y && y < u) active.push_back(x);
        int a = int(std::lower_bound(active.begin(), active.end(), l) - active.begin());
        int b = int(std::lower_bound(active.begin(), active.end(), r) - active.begin());
        CHECK(tree.prod(l, r, d, u) == 3 * (b - a));
        int k = it % 2 ? 0 : pick(int(active.size()) + 1);
        auto ok = [k](int s) { return s <= 3 * k; };
        std::optional<C> right, left;
        if (a + k < int(active.size())) right = active[a + k];
        if (b > k) left = active[b - k - 1];
        CHECK(tree.max_right_x(l, d, u, ok) == right);
        CHECK(tree.min_left_x(r, d, u, ok) == left);
    }
}

struct Key {
    int x;
    bool operator<(Key other) const { return x < other.x; }
};

void coordinate_index() {
    indexed({});
    std::vector<Point> same, dense, repeated, single;
    for (int i = -128; i <= 128; ++i) {
        same.emplace_back(i, LLONG_MIN);
        single.emplace_back(7, 17 * i);
        dense.emplace_back(i, -i);
        repeated.emplace_back(i, 2 * ((i + 128) / 2));
    }
    indexed(same);
    indexed(single);
    single.emplace_back(8, 17 * 128); // 最大の y だけが重複する。
    indexed(std::move(single));
    indexed(dense);
    indexed(repeated);
    dense.emplace_back(LLONG_MIN, LLONG_MAX);
    dense.emplace_back(LLONG_MAX, LLONG_MIN);
    indexed(std::move(dense));
    // 密集区間の切り替わり、重複した y、1 行に集中する多数の点。
    for (int k : {63, 64, 65, 257}) {
        std::vector<Point> points;
        for (C base : {LLONG_MIN, -(1LL << 50), 0LL, LLONG_MAX - 10000}) {
            for (int i = 0; i < k; ++i) {
                C v = base + (base == 0 ? i : 17 * i);
                points.emplace_back(v, v);
                points.emplace_back(v, 0);
                points.emplace_back(0, v);
            }
        }
        points.emplace_back(LLONG_MAX, LLONG_MAX);
        indexed(std::move(points));
    }
    using U = unsigned long long;
    constexpr U last = ULLONG_MAX;
    std::vector<std::pair<U, U>> coords{{0, 0}};
    for (int i = 129; i >= 0; --i) coords.emplace_back(last - i, last - i / 2);
    CompressedSegtree2D<int, sum, zero, U> high(coords);
    for (auto [x, y] : coords) high.add(x, y, 1);
    CHECK(high.get(last, last) == 1 && high.prod(last - 64, last, last - 32, last) == 63);
    CHECK(high.max_right_x(last - 64, 0, last, small) == last - 54);

    // 座標には < だけを要求する。整列済み・重複ありの初期値も確認。
    CompressedSegtree2D<int, sum, zero, Key> t(std::vector<std::tuple<Key, Key, int>>{
        {{-2}, {4}, 1}, {{0}, {4}, 2}, {{0}, {4}, 3}, {{0}, {6}, 4}, {{7}, {4}, 5}});
    CHECK(t.size() == 4 && t.id({0}, {4}) == 1 && t.get({0}, {4}) == 5);
    CHECK(t.id({0}, {5}) == -1 && t.prod({-2}, {7}, {4}, {6}) == 6);
    t.add({0}, {4}, 6);
    CHECK(t.max_right_x({-2}, {4}, {7}, small).value().x == 0);
    CHECK(t.min_left_x({8}, {4}, {7}, small).value().x == 0);
}
} // namespace

int main() {
    using Dense = Segtree2D<int, sum, zero>;
    using Sparse = CompressedSegtree2D<int, maximum, low, int>;
    CHECK(Dense().empty() && Dense(2, 3).all_prod() == 0);
    CHECK(Sparse().empty() && Sparse().all_prod() == INT_MIN);
    Dense grid(std::vector<std::string>{"#..", ".##"}, [](char c) { return c == '#'; });
    CHECK(grid.prod(0, 2, 1, 3) == 2 && grid.all_prod() == 3);
    Dense matrix(std::vector<std::vector<int>>{{1, 2}, {3, 4}, {5, 6}});
    CHECK(matrix.prod(1, 3, 0, 1) == 8 && matrix.all_prod() == 21);
    std::istringstream in("1 2 3 4 5 6");
    auto read = Dense::read(3, 2, in);
    Dense mapped(read, [](int x) { return 2 * x; });
    CHECK(mapped(2, 1) == 12 && mapped.prefix(2, 1) == 8);
    CHECK(read.max_bottom<small>(0, 0, 2) == 2 && read.min_top<small>(3, 0, 2) == 3);
    CHECK(read.max_right<small>(0, 3, 0) == 1 && read.min_left<small>(0, 3, 2) == 2);
    CHECK(Dense(0, INT_MAX).all_prod() == 0 && Dense(INT_MAX, 0).empty());
    for (int h : {0, 1, 2, 3, 5, 8, 15, 17, 32, 33}) {
        for (int w : {0, 1, 2, 3, 6, 8, 13, 16, 31}) {
            dense<sum, zero>(h, w);
            dense<maximum, low>(h, w);
        }
        for (int w : {1, 5, 27}) {
            sparse<sum, zero>(h, w);
            sparse<maximum, low>(h, w);
        }
    }
    coordinate_index();
}
