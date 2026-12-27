#include "../Others/Monoid.hpp"

#include <climits>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <random>

namespace {
using namespace monoid;
using ll = long long;
using F = Affine<ll>;

void check(bool ok, int line) {
    if (!ok) {
        std::cerr << "monoid.cpp:" << line << " failed\n";
        std::abort();
    }
}
#define CHECK(...) check((__VA_ARGS__), __LINE__)

// EulerTour_Monoid と同じ関数ポインタ型で呼び出す。
template<class S, S (*op)(S, S), S (*e)()>
void laws(S x, S y, S z) {
    CHECK(op(e(), x) == x && op(x, e()) == x);
    CHECK(op(op(x, y), z) == op(x, op(y, z)));
}

template<class M>
void laws(typename M::S x, typename M::S y, typename M::S z) {
    laws<typename M::S, M::op, M::e>(x, y, z);
}

template<class T>
void check_lcm_overflow(T x, T y) {
    try {
        (void)Lcm<T>::op(x, y);
        CHECK(false);
    } catch (const std::overflow_error&) {}
}

void boundaries() {
    static_assert(Sum<int>::op(40, 2) == 42 && Product<int>::op(6, 7) == 42);
    static_assert(Min<int>::op(8, -4) == -4 && Max<int>::op(8, -4) == 8);
    static_assert(Gcd<int>::op(0, 0) == 0 && Lcm<int>::op(0, 0) == 0);
    static_assert(Gcd<int>::op(14, 6) == 2 && Lcm<int>::op(14, 6) == 42);
    static_assert(Min<ll>::e() == LLONG_MAX && Max<ll>::e() == LLONG_MIN);
    static_assert(BitAnd<unsigned>::e() == UINT_MAX && BitAnd<bool>::e());
    static_assert(BitAnd<std::uint8_t>::e() == 255 && BitAnd<int>::e() == -1);
    static_assert(BitAnd<int>::op(13, 6) == 4 && BitOr<int>::op(13, 6) == 15);
    static_assert(BitXor<int>::op(13, 6) == 11);
    static_assert(MinCount<int>::op({}, {INT_MAX, 2}).count == 2);
    static_assert(Argmax<ll>::op({LLONG_MIN, 2}, {}).index == 2);
    static_assert(F::op({2, 3}, {5, 1})(4) == 56 && F::op({5, 1}, {2, 3})(4) == 45);
    static_assert(MaxSubarray<int>::op({}, MaxSubarray<int>::leaf(INT_MIN)).best == INT_MIN);

    const double inf = std::numeric_limits<double>::infinity();
    CHECK(Min<double>::e() == inf && Max<double>::e() == -inf);
    laws<Min<double>>(inf, -inf, -1.0);
    laws<Max<double>>(-inf, inf, 1.0);
    laws<Argmin<int>>({INT_MAX, INT_MAX}, {}, {INT_MAX, 0});
    laws<Argmax<int>>({INT_MIN, 0}, {INT_MIN, 9}, {});
    laws<MaxCount<int>>({INT_MIN, 4}, {}, {INT_MIN, 9});
    laws<MinCount<int>>({INT_MAX, 4}, {}, {INT_MAX, 9});
    CHECK(MinCount<int, ll>::op({3, INT_MAX}, {3, 2}).count == ll(INT_MAX) + 2);
    CHECK(Argmin<int>::op({2, 9}, {2, 1}).index == 1);
    CHECK(Argmax<int>::op({2, 9}, {2, 1}).index == 1);
    CHECK(Lcm<ll>::op(LLONG_MAX, LLONG_MAX) == LLONG_MAX);
    CHECK(Lcm<unsigned>::op(UINT_MAX, 0) == 0);
    check_lcm_overflow(LLONG_MAX, 2LL);
    check_lcm_overflow(UINT_MAX, 2u);
    check_lcm_overflow<std::uint8_t>(16, 17);
    laws<MaxSubarray<ll>>(MaxSubarray<ll>::leaf(LLONG_MIN), {}, {});
    laws<MaxSubarray<ll>>(MaxSubarray<ll>::leaf(LLONG_MAX), {}, {});
    CHECK(MaxSubarray<ll>::op(MaxSubarray<ll>::leaf(-9), MaxSubarray<ll>::leaf(-4)).best == -4);
    CHECK(MaxSubarray<ll, true>::leaf(-9).best == 0);
    CHECK(MaxSubarray<int>::e().empty && !MaxSubarray<int>::leaf(0).empty);
    CHECK(make_leaves<Argmin<int>>(std::vector<int>{}).empty());
}

template<class M>
typename M::S fold(const std::vector<typename M::S>& v, int l, int r) {
    auto s = M::e();
    for (int i = l; i < r; ++i) s = M::op(s, v[i]);
    return s;
}

template<class M>
typename M::S parts(const std::vector<int>& a, int l, int r) {
    const auto leaves = make_leaves<M>(a);
    auto x = fold<M>(leaves, 0, l), y = fold<M>(leaves, l, r);
    auto z = fold<M>(leaves, r, static_cast<int>(a.size()));
    laws<M>(x, y, z);
    return M::op(M::op(x, y), z);
}

template<bool AllowEmpty>
void subarray(const std::vector<int>& a, int l, int r) {
    using M = MaxSubarray<ll, AllowEmpty>;
    const auto s = parts<M>(a, l, r);
    if (a.empty()) {
        CHECK(s == M::e() && s.empty && s.sum == 0 && s.best == 0);
        return;
    }
    const int n = static_cast<int>(a.size());
    ll best = AllowEmpty ? 0 : LLONG_MIN, pref = best, suff = best;
    for (int i = 0; i < n; ++i) {
        ll sum = 0;
        for (int j = i; j < n; ++j) {
            sum += a[j];
            best = std::max(best, sum);
            if (i == 0) pref = std::max(pref, sum);
            if (j == n - 1) suff = std::max(suff, sum);
        }
    }
    CHECK(!s.empty && s.sum == std::accumulate(a.begin(), a.end(), 0LL));
    CHECK(s.pref == pref && s.suff == suff && s.best == best);
}

void random_tests() {
    std::mt19937 rng(7311);
    auto small = [&] { return int(rng() % 13) - 6; };
    for (int it = 0; it < 10000; ++it) {
        int x = small(), y = small(), z = small();
        laws<Sum<int>>(x, y, z);
        laws<Product<int>>(x, y, z);
        laws<Min<int>>(x, y, z);
        laws<Max<int>>(x, y, z);
        laws<Gcd<int>>(x + 6, y + 6, z + 6);
        laws<Lcm<int>>(x + 6, y + 6, z + 6);
        laws<BitAnd<unsigned>>(rng(), rng(), rng());
        laws<BitOr<int>>(x, y, z);
        laws<BitXor<int>>(x, y, z);
        F f{x, small()}, g{y, small()}, h{z, small()};
        laws<F>(f, g, h);
        const int t = small();
        CHECK(F::op(F::op(f, g), h)(t) == h(g(f(t))));

        const int n = rng() % 31;
        std::vector<int> a(n);
        for (int& v : a) v = small();
        int l = rng() % (n + 1), r = rng() % (n + 1);
        if (l > r) std::swap(l, r);
        subarray<false>(a, l, r);
        subarray<true>(a, l, r);
        const auto mn = parts<MinCount<int>>(a, l, r);
        const auto mx = parts<MaxCount<int>>(a, l, r);
        const auto lo = parts<Argmin<int>>(a, l, r);
        const auto hi = parts<Argmax<int>>(a, l, r);
        if (a.empty()) {
            CHECK(mn.count == 0 && mx.count == 0 && lo.index == -1 && hi.index == -1);
            continue;
        }
        auto i = std::min_element(a.begin(), a.end()), j = std::max_element(a.begin(), a.end());
        CHECK(mn.value == *i && mn.count == std::count(a.begin(), a.end(), *i));
        CHECK(mx.value == *j && mx.count == std::count(a.begin(), a.end(), *j));
        CHECK(lo.value == *i && lo.index == i - a.begin());
        CHECK(hi.value == *j && hi.index == j - a.begin());
    }
}
} // namespace

int main() {
    boundaries();
    random_tests();
}
