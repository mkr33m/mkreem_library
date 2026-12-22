#include "../DataStructure/DualSegtree2D.hpp"

#include <algorithm>
#include <climits>
#include <cstdlib>
#include <iostream>
#include <random>
#include <string>
#include <vector>

namespace {
void check(bool ok, int line) {
    if (!ok) {
        std::cerr << "dual_segtree2d: failed at line " << line << '\n';
        std::abort();
    }
}
#define CHECK(expr) check((expr), __LINE__)

int add(int a, int b) { return a + b; }
int zero() { return 0; }
int minimum(int a, int b) { return std::min(a, b); }
int inf() { return INT_MAX; }
bool flip(bool a, bool b) { return a != b; }
bool off() { return false; }

std::mt19937 rng(789347);
int pick(int n) { return int(rng() % n); }

template <auto op, auto e>
void run(int h, int w) {
    std::vector<std::vector<int>> a(h, std::vector<int>(w));
    int calls = 0;
    DualSegtree2D<int, op, e> tree(h, w, [&](int i, int j) {
        CHECK(calls++ == i * w + j);
        return a[i][j] = pick(100);
    });
    CHECK(calls == h * w && tree.height() == h && tree.width() == w);
    CHECK(tree.empty() == (!h || !w));
    CHECK(tree.materialize() == a);
    for (int step = 0; step < 200; ++step) {
        const int v = pick(201) - 100;
        if (step == 100) {
            tree.clear();
            for (auto& row : a) std::fill(row.begin(), row.end(), e());
        } else if (!tree.empty() && step % 4 == 1) {
            const int i = pick(h), j = pick(w);
            if (step % 8 == 1) {
                tree.set(i, j, v);
                a[i][j] = v;
            } else {
                tree.apply(i, j, v);
                a[i][j] = op(a[i][j], v);
            }
            CHECK(tree.get(i, j) == a[i][j]);
        } else {
            int t = pick(h + 1), b = pick(h + 1), l = pick(w + 1), r = pick(w + 1);
            if (t > b) std::swap(t, b);
            if (l > r) std::swap(l, r);
            if (step % 6 == 0) t = 0, b = h;
            if (step % 8 == 0) l = 0, r = w;
            if (step & 1) tree.apply(GridRect::from_corners(t, l, b, r), v);
            else tree.apply(t, b, l, r, v);
            for (int i = t; i < b; ++i)
                for (int j = l; j < r; ++j) a[i][j] = op(a[i][j], v);
        }
        if (step % 10 == 0 || step == 199) {
            CHECK(tree.materialize() == a);
            for (int i = 0; i < h; ++i)
                for (int j = 0; j < w; ++j) CHECK(tree(i, j) == a[i][j]);
        }
    }
}
} // namespace

int main() {
    for (int h : {0, 1, 2, 3, 4, 5, 8, 11, 17, 32})
        for (int w : {0, 1, 2, 3, 7, 8, 9, 16, 23}) {
            run<add, zero>(h, w);
            run<minimum, inf>(h, w);
        }

    using Tree = DualSegtree2D<int, add, zero>;
    CHECK(Tree().materialize().empty());
    CHECK(Tree(INT_MAX, 0).empty());
    CHECK(Tree(0, INT_MAX).materialize().empty());
    Tree t(std::vector<std::vector<short>>{{1, 2}, {3, 4}});
    t.apply(GridRect::from_1based(1, 1, 2, 2), 10);
    t.set(0, 0, -1);
    CHECK(t.materialize() == std::vector<std::vector<int>>({{-1, 12}, {13, 14}}));
    DualSegtree2D<bool, flip, off> b(std::vector<std::string>{"..#", "#.."}, [](char c) { return c == '#'; });
    b.apply(0, 2, 0, 3, true);
    b.set(1, 1, false);
    CHECK(b.materialize() == std::vector<std::vector<bool>>({{true, true, false}, {false, false, true}}));
    CHECK(!b(1, 1) && b(1, 2));
}
