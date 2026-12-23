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

// 既定構築と等値比較のない型。単位元も 0 以外にする。
struct Cell {
    int value;
    explicit Cell(int v) : value(v) {}
    explicit operator int() const { return value; }
};
Cell merge(Cell a, Cell b) { return Cell(a.value + b.value + 5); }
Cell identity() { return Cell(-5); }

template <class S, auto op, auto e>
void overwrite(int h, int w) {
    DualSegtree2D<S, op, e> tree(h, w);
    const auto& view = tree;
    std::vector<std::vector<S>> a(h, std::vector<S>(w, e()));
    auto verify = [&] {
        auto before = view.materialize();
        CHECK(int(before.size()) == h);
        for (int i = 0; i < h; ++i) {
            CHECK(int(before[i].size()) == w);
            for (int j = 0; j < w; ++j) {
                CHECK(int(before[i][j]) == int(a[i][j]));
                CHECK(int(view.get(i, j)) == int(a[i][j]));
                CHECK(int(view(i, j)) == int(a[i][j]));
            }
        }
        auto after = view.materialize();
        for (int i = 0; i < h; ++i)
            for (int j = 0; j < w; ++j) CHECK(int(after[i][j]) == int(a[i][j]));
    };
    auto apply = [&](int t, int b, int l, int r, S v) {
        tree.apply(t, b, l, r, v);
        for (int i = t; i < b; ++i)
            for (int j = l; j < r; ++j) a[i][j] = op(a[i][j], v);
    };
    verify();
    // 奇数長では、葉の兄弟が内部節点になる。行と列の両方で全位置を上書きする。
    for (int i = 0; i < h; ++i) for (int j = 0; j < w; ++j) {
        apply(0, h, 0, w, S(1));
        apply(0, i + 1, j, w, S(3));
        apply(i, h, 0, j + 1, S(7));
        verify();
        tree.set(i, j, S(0));
        a[i][j] = S(0);
        verify();
        tree.set(i, j, S(1));
        tree.apply(i, j, S(2));
        a[i][j] = op(S(1), S(2));
    }
    verify();
    tree.clear();
    for (auto& row : a) std::fill(row.begin(), row.end(), e());
    verify();
}
} // namespace

int main() {
    for (int h : {0, 1, 2, 5, 9})
        for (int w : {0, 1, 3, 8, 13}) {
            overwrite<bool, flip, off>(h, w);
            overwrite<Cell, merge, identity>(h, w);
        }

    for (int h : {0, 1, 2, 3, 4, 5, 8, 11, 17, 32})
        for (int w : {0, 1, 2, 3, 7, 8, 9, 16, 23}) {
            run<add, zero>(h, w);
            run<minimum, inf>(h, w);
        }
    // 列方向の作業領域を複数回使い回し、区切りが内部節点と葉の境目をまたぐ場合。
    for (int w : {15, 16, 17, 1024, 1025, 2049}) run<add, zero>(5, w);
    overwrite<bool, flip, off>(1, 1025);
    overwrite<Cell, merge, identity>(1, 129);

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
