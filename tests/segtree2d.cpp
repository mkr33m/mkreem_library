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
}
