#include "../DataStructure/Segtree.hpp"
#include "../Algorithm/Doubling.hpp"
#include "../Algorithm/TwoPointers.hpp"
#include "../DataStructure/ImplicitTreap.hpp"
#include "../DataStructure/SWAG.hpp"
#include "../Graph/EulerTour_Monoid.hpp"
#include <algorithm>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <type_traits>
#include <vector>

#define CHECK(...) do { if (!(__VA_ARGS__)) { std::fprintf(stderr, "line %d: %s\n", __LINE__, #__VA_ARGS__); std::abort(); } } while (false)

using I = long long;
using F = monoid::Affine<unsigned>;
static_assert(std::is_same_v<MinSegtree<I>, Segtree<I, monoid::Min<I>::op, monoid::Min<I>::e>>);

void boundaries() {
    CHECK(ArgmaxSegtree<int>().all_prod().index == -1);
    ArgminSegtree<int> t(5);
    CHECK(t.all_prod().index == -1);
    t.set(4, INT_MAX);
    t.set(2, INT_MAX);
    CHECK(t.all_prod().index == 2);
    t.set(2, monoid::Argmin<int>::e());
    CHECK(t.all_prod().index == 4);
    MaxCountSegtree<int, I> count(2);
    count.set(1, INT_MIN);
    CHECK(count.all_prod().count == 1);
    count.set(0, INT_MIN);
    CHECK(count.all_prod().count == 2);
    const std::vector<int> a{9, 3, 3, 6};
    CHECK(MinSegtree<int>(a).prod(0, 2) == 3);
    CHECK(SumSegtree<int>(a).all_prod() == 21);
    CHECK(ProductSegtree<int>(a).all_prod() == 486);
    CHECK(GcdSegtree<int>(a).all_prod() == 3);
    CHECK(LcmSegtree<int>(a).all_prod() == 18);
    CHECK(AndSegtree<int>(a).all_prod() == 0);
    CHECK(OrSegtree<int>(a).all_prod() == 15);
    CHECK(XorSegtree<int>(a).all_prod() == 15);
    int calls = 0;
    SumSegtree<I> generated(9, [&](int i) { CHECK(i == calls++); return i * i; });
    CHECK(calls == 9 && generated.all_prod() == 204);
    CHECK(SumSegtree<int>(0, [](int) { std::abort(); return 1; }).all_prod() == 0);
    CHECK(ArgminSegtree<int>(monoid::make_leaves<monoid::Argmin<int>>(a)).all_prod().index == 1);
}

void lcm_overflow() {
    // 葉、途中の節点、根で失敗した更新のいずれも旧値を維持する。
    const std::vector<int> a{1, 1, 1, 1, 1, 1, 1, 2};
    LcmSegtree<int> t(a);
    for (int i = 0; i < 8; ++i) {
        for (bool replace : {true, false}) {
            try {
                if (replace) t.set(i, i == 7 ? 2 : INT_MAX);
                else t.add(i, INT_MAX);
                CHECK(replace && i == 7);
            } catch (const std::overflow_error&) {
                CHECK(!replace || i != 7);
            }
            for (int l = 0; l <= 8; ++l) for (int r = l; r <= 8; ++r)
                CHECK(t.prod(l, r) == (r == 8 && l != r ? 2 : 1));
        }
    }
    t.set(3, 3);
    t.add(1, 5);
    CHECK(t.all_prod() == 30);
}

void ranges(std::mt19937& rng) {
    for (int n : {0, 1, 2, 3, 7, 8, 9, 31, 32, 33, 127, 128, 129}) {
        std::vector<int> a(n);
        auto value = [&]() { return int(rng() % 13) - 8; };
        for (int& v : a) v = value();
        MinCountSegtree<int> lo(a);
        MaxCountSegtree<int> hi(a);
        ArgminSegtree<int> left_min(a);
        ArgmaxSegtree<int> left_max(a);
        MaxSubarraySegtree<I> best(a);
        MaxSubarraySegtree<I, true> best0(a);
        MaxSegtree<int> mx(a);
        for (int q = 0; q < 2500; ++q) {
            if (n && q % 3 == 0) {
                int i = int(rng() % n), x = a[i] = value();
                lo.set(i, x); hi.set(i, x); left_min.set(i, x); left_max.set(i, x);
                best.set(i, x); best0.set(i, x); mx.set(i, x);
            }
            int l = int(rng() % (n + 1)), r = int(rng() % (n + 1));
            if (l > r) std::swap(l, r);
            const int threshold = value();
            auto below = [&](int x) { return x < threshold; };
            int x = l, y = r;
            while (x < n && below(a[x])) ++x;
            while (y > 0 && below(a[y - 1])) --y;
            CHECK(mx.max_right(l, below) == x && mx.min_left(r, below) == y);
            const auto first = a.begin() + l, last = a.begin() + r;
            const auto p = std::min_element(first, last), s = std::max_element(first, last);
            CHECK(left_min.prod(l, r).index == (l == r ? -1 : p - a.begin()));
            CHECK(left_max.prod(l, r).index == (l == r ? -1 : s - a.begin()));
            CHECK(lo.prod(l, r).count == (l == r ? 0 : std::count(first, last, *p)));
            CHECK(hi.prod(l, r).count == (l == r ? 0 : std::count(first, last, *s)));
            I answer = l == r ? 0 : LLONG_MIN;
            for (int i = l; i < r; ++i) {
                I sum = 0;
                for (int j = i; j < r; ++j) answer = std::max(answer, sum += a[j]);
            }
            CHECK(best.prod(l, r).empty == (l == r));
            CHECK(best.prod(l, r).best == answer);
            CHECK(best0.prod(l, r).best == std::max(0LL, answer));
        }
    }
}

void composition(std::mt19937& rng) {
    // unsigned の剰余演算で、左→右と右→左を含む非可換な積を検査する。
    constexpr int n = 67;
    std::vector<int> next(n);
    std::vector<F> f(n);
    Tree<int> tree(n);
    for (int i = 0; i < n; ++i) {
        next[i] = (i + 1) % n;
        f[i] = {unsigned(rng()) | 1u, unsigned(rng())};
        if (i) tree.add_edge(i - 1, i);
    }
    tree.build();
    AffineSegtree<unsigned> seg(f);
    Doubling<F, F::op, F::e> db(next, f, n);
    EulerTour_Monoid<F, F::op, F::e> et(tree, f);
    ImplicitTreap<F, F::op, F::e> treap(f, 123);
    SWAG<F, F::op, F::e> window;
    for (int l = 0; l <= n; ++l) {
        window.clear();
        unsigned v = 17;
        for (int r = l; r <= n; ++r) {
            CHECK(seg.prod(l, r)(17) == v);
            CHECK(window.prod()(17) == v);
            CHECK(treap.prod(l, r)(17) == v);
            if (l < n) CHECK(db.prod(l, r - l)(17) == v);
            if (l < r) {
                CHECK(et.path_prod_vertex(l, r - 1)(17) == v);
                unsigned rev = 17;
                for (int i = r; i-- > l;) rev = f[i](rev);
                CHECK(et.path_prod_vertex(r - 1, l)(17) == rev);
                CHECK(treap.prod_reverse(l, r)(17) == rev);
            }
            if (r == n) break;
            v = f[r](v);
            window.push(f[r]);
        }
        for (int i = l; i < n; ++i) {
            window.pop();
            CHECK(window.prod() == seg.prod(i + 1, n));
        }
    }
}

void window_with_swag() {
    using M = monoid::Gcd<int>;
    SWAG<M::S, M::op, M::e> q;
    std::vector<int> a{6, 10, 15, 7, 21};
    const auto r = max_right_all(int(a.size()),
        [&](int i) { return M::op(q.prod(), a[i]) > 1; },
        [&](int i) { q.push(a[i]); },
        [&](int) { q.pop(); });
    CHECK(q.empty() && r == std::vector<int>({2, 3, 3, 5, 5}));
}

int main() {
    std::mt19937 rng(109867);
    boundaries();
    lcm_overflow();
    ranges(rng);
    composition(rng);
    window_with_swag();
}
