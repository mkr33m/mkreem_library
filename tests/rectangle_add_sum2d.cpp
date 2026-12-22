#include "../DataStructure/RectangleAddSum2D.hpp"

#include <climits>
#include <cstdlib>
#include <iostream>
#include <random>
#include <vector>

namespace {
void check(bool ok, int line) {
    if (!ok) {
        std::cerr << "rectangle_add_sum2d: failed at line " << line << '\n';
        std::abort();
    }
}
#define CHECK(expr) check((expr), __LINE__)

// 小さい法で繰り返し折り返す。整数への暗黙変換や単項マイナスには依存しない。
struct Mod {
    int v = 0;
    Mod() = default;
    explicit Mod(int x) : v((x % 17 + 17) % 17) {}
    Mod operator+(Mod x) const { return Mod(v + x.v); }
    Mod operator-(Mod x) const { return Mod(v - x.v); }
    Mod operator*(Mod x) const { return Mod(v * x.v); }
    bool operator==(Mod x) const { return v == x.v; }
};

template<class T>
void compare(int h, int w) {
    std::mt19937 rng(1009 * h + 997 * w);
    auto pick = [&](int n) { return int(rng() % n); };
    auto value = [&] { return T(pick(2001) - 1000); };
    std::vector<std::vector<T>> a(h, std::vector<T>(w));
    int calls = 0;
    RectangleAddSum2D<T> tree(h, w, [&](int i, int j) {
        CHECK(i * w + j == calls++);
        return a[i][j] = value();
    });
    CHECK(tree.height() == h && tree.width() == w && calls == h * w);
    CHECK(tree.empty() == (h == 0 || w == 0));
    auto sum = [&](int t, int b, int l, int r) {
        T s{};
        for (int i = t; i < b; ++i)
            for (int j = l; j < r; ++j) s = s + a[i][j];
        return s;
    };
    for (int step = 0; step < 400; ++step) {
        int t = pick(h + 1), b = pick(h + 1), l = pick(w + 1), r = pick(w + 1);
        if (t > b) std::swap(t, b);
        if (l > r) std::swap(l, r);
        if (step % 11 == 0) t = l = 0;
        if (step % 13 == 0) b = h, r = w;
        GridRect rect{t, b, l, r};
        CHECK(tree.sum(rect) == sum(t, b, l, r));
        CHECK(tree.prefix(b, r) == sum(0, b, 0, r));
        T v = value();
        if (step == 200) {
            tree.clear();
            for (auto& row : a) std::fill(row.begin(), row.end(), T{});
        } else if (step % 4 < 2) {
            if (step % 4 == 0) tree.add(rect, v);
            else tree.add(t, b, l, r, v);
            for (int i = t; i < b; ++i)
                for (int j = l; j < r; ++j) a[i][j] = a[i][j] + v;
        } else if (h && w) {
            int i = pick(h), j = pick(w);
            CHECK(tree.get(i, j) == a[i][j]);
            if (step & 1) {
                tree.set(i, j, v);
                a[i][j] = v;
            } else {
                tree.add(i, j, v);
                a[i][j] = a[i][j] + v;
            }
            CHECK(tree.get(i, j) == a[i][j]);
        }
        CHECK(tree.sum(t, b, l, r) == sum(t, b, l, r));
        CHECK(tree.total() == sum(0, h, 0, w));
    }
}
} // namespace

int main() {
    CHECK(RectangleAddSum2D<>().total() == 0);
    CHECK(RectangleAddSum2D<>(INT_MAX, 0).empty());
    RectangleAddSum2D<> a(std::vector<std::vector<long long>>{
        {LLONG_MAX, LLONG_MAX, LLONG_MIN}, {LLONG_MIN, LLONG_MIN, LLONG_MAX}});
    CHECK(a.total() == -3 && a.sum(0, 2, 1, 2) == -1);
    a.set(1, 1, LLONG_MAX);
    CHECK(a.get(1, 1) == LLONG_MAX);
    a.add(0, 2, 1, 2, LLONG_MIN);
    CHECK(a.sum(0, 2, 1, 2) == -2 && a.total() == -4);
    RectangleAddSum2D<short> small(4, 5);
    small.add(2, 4, 3, 5, SHRT_MIN);
    CHECK(small.get(3, 4) == SHRT_MIN);
    for (int h : {0, 1, 2, 3, 7, 8, 17, 32}) {
        for (int w : {0, 1, 2, 4, 5, 15, 18}) {
            compare<long long>(h, w);
            compare<Mod>(h, w);
        }
    }
}
