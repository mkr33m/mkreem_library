#include "../DataStructure/DynamicSegtree2D.hpp"

#include <algorithm>
#include <climits>
#include <cstdlib>
#include <iostream>
#include <map>
#include <random>
#include <utility>
#include <vector>

namespace {
void check(bool ok, int line) {
    if (!ok) {
        std::cerr << "dynamic_segtree2d: failed at line " << line << '\n';
        std::abort();
    }
}
#define CHECK(expr) check((expr), __LINE__)

int sum(int a, int b) { return a + b; }
int zero() { return 0; }
int minimum(int a, int b) { return std::min(a, b); }
int inf() { return INT_MAX; }
std::mt19937 rng(140523);

// xs, ys は昇順。最後の値だけは半開区間の右端なので更新しない。
template <auto op, auto e, typename C>
void run(std::vector<C> xs, std::vector<C> ys) {
    DynamicSegtree2D<int, op, e, C> tree(xs.front(), xs.back(), ys.front(), ys.back());
    std::map<std::pair<C, C>, int> a;
    auto fold = [&](C l, C r, C b, C t) {
        int res = e();
        for (const auto& [point, v] : a) {
            const auto [x, y] = point;
            if (l <= x && x < r && b <= y && y < t) res = op(res, v);
        }
        CHECK(tree.prod(l, r, b, t) == res);
        return res;
    };
    auto verify = [&] {
        CHECK(static_cast<std::size_t>(tree.size()) == a.size());
        CHECK(tree.empty() == a.empty());
        CHECK(tree.all_prod() == fold(xs.front(), xs.back(), ys.front(), ys.back()));
    };
    verify();
    for (int step = 0; step < 600; ++step) {
        if (step == 300) {
            tree.clear();
            a.clear();
            verify();
        }
        const C x = step % 3 ? xs[rng() % (xs.size() - 1)] : xs.front();
        const C y = step % 5 ? ys[rng() % (ys.size() - 1)] : ys.front();
        int& v = a.try_emplace({x, y}, e()).first->second;
        CHECK(tree.get(x, y) == v);
        const int z = int(rng() % 201) - 100;
        if (step % 2 == 0 || step % 7 == 0) {
            v = step % 7 ? z : e();
            tree.set(x, y, v);
        } else {
            tree.add(x, y, z);
            v = op(v, z);
        }
        verify();
        CHECK(tree.get(x, y) == v && tree.prod(x, x + 1, y, y + 1) == v);
        C l = xs[rng() % xs.size()], r = xs[rng() % xs.size()];
        C b = ys[rng() % ys.size()], t = ys[rng() % ys.size()];
        if (l > r) std::swap(l, r);
        if (b > t) std::swap(b, t);
        fold(l, r, b, t);
        fold(x, x + 1, ys.front(), ys.back());
        fold(xs.front(), xs.back(), y, y + 1);
    }
}
} // namespace

int main() {
    using Tree = DynamicSegtree2D<int, sum, zero>;
    Tree empty(0, LLONG_MAX);
    CHECK(empty.empty() && empty.prod(0, 0, 0, LLONG_MAX) == 0);
    Tree t(1000000000, 1000000000);
    for (int i = 0; i < 1024; ++i) t.add(i * 900001, i * 700003, i);
    CHECK(t.size() == 1024 && t.all_prod() == 523776);
    CHECK(t.prod(900001, 900001 * 4, 0, 700003 * 3) == 3);
    CHECK(t.get(900001, 700003 * 2) == 0);

    Tree copy = t, assigned(1, 1);
    assigned = t;
    for (int i = 0; i < 3000; ++i) {
        copy.add(i, i, 1);
        assigned.set(i, i, 2);
    }
    CHECK(copy.all_prod() == 526776 && assigned.all_prod() == 529776);
    CHECK(t.all_prod() == 523776);

    run<sum, zero, int>({-1, 0}, {5, 6});
    run<minimum, inf, int>({INT_MIN, -1, 0, INT_MAX - 1, INT_MAX}, {3, 4});
    run<sum, zero, int>({4, 5}, {-8, -7, -5, -1, 0, 1, 3, 5, 7, 9});
    const std::vector<long long> ends = {
        LLONG_MIN, LLONG_MIN + 1, LLONG_MIN + 2, -(1LL << 50), -17, -2, -1,
        0, 1, 2, 17, 1LL << 50, LLONG_MAX - 2, LLONG_MAX - 1, LLONG_MAX
    };
    run<sum, zero>(ends, ends);
    run<minimum, inf>(ends, ends);
    const std::vector<unsigned long long> wide = {
        0, 1, 2, (1ULL << 63) - 1, 1ULL << 63, (1ULL << 63) + 1, ULLONG_MAX - 1, ULLONG_MAX
    };
    run<sum, zero>(wide, wide);
}
