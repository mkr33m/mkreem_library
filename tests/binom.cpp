#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <random>
#include <stdexcept>
#include <vector>
#include <atcoder/modint>
#include "../Math/BinomMod.hpp"
#include "../Math/BinomMod_ll.hpp"
#include "../Math/BinomAnyMod.hpp"

#define CHECK(...) do { if (!(__VA_ARGS__)) { \
    std::cerr << "check failed on line " << __LINE__ << ": " << #__VA_ARGS__ << '\n'; \
    std::abort(); \
} } while (false)

namespace {
constexpr ll max_ll = std::numeric_limits<ll>::max();
using Mint = atcoder::modint998244353;

template<class Exception, class F>
void check_throws(F f) {
    try {
        f();
    } catch (const Exception&) {
        return;
    }
    CHECK(false);
}

void check_exact() {
    const Binom a;
    CHECK(a.max_n() == 0 && a(0, 0) == 1);
    for (int n = 0; n <= 66; ++n) {
        for (int k = -1; k <= n + 1; ++k) {
            CHECK(a(n, k) == binom_exact(n, k));
            CHECK(a.val(n, k) == a(n, n - k));
        }
    }
    CHECK(a.max_n() == 66 && a(66, 33) == 7219428434016265740LL);
    CHECK(a(-1, 0) == 0 && a(67, -1) == 0);
    CHECK(!try_binom_exact(67, 33) && !try_binom_exact(max_ll, 2));
    CHECK(a.comb_large(max_ll, max_ll - 1) == max_ll);
    CHECK(binom_exact(1000000, 2) == 499999500000LL);
    CHECK(binom_exact(max_ll, 0) == 1 && binom_exact(-1, -1) == 0);
    CHECK(a.perm(100, 2) == 9900 && a.fact(20) == 2432902008176640000LL);
    CHECK(a.derangement(20) == 895014631192902121LL);
    check_throws<std::invalid_argument>([] { Binom(-1); });
    check_throws<std::overflow_error>([] { Binom(67); });
    check_throws<std::overflow_error>([] { binom_exact(67, 33); });
    check_throws<std::overflow_error>([&] { a.fact(21); });
    check_throws<std::overflow_error>([&] { a.derangement(21); });
    check_throws<std::overflow_error>([&] { a.multinomial({20, 20, 20}); });
    check_throws<std::overflow_error>([&] { a.lattice_paths(max_ll, 1); });
    check_throws<std::overflow_error>([&] { a.hom_large(max_ll, 2); });
}

template<class C>
void check_counting(const C& c) {
    CHECK(c.val(5, 2) == 10 && c.comb(4, 6) == 0 && c(-1, 0) == 0);
    CHECK(c(0, 0) == 1 && c.perm(5, 6) == 0 && c.perm(-1, 0) == 0);
    CHECK(c.hom(0, 0) == 1 && c.hom(0, 3) == 0 && c.hom(3, 2) == 6);
    CHECK(c.falling(5, 2) == 20 && c.rising(5, 2) == 30 && c.rising(0, 0) == 1);
    CHECK(c.multinomial({2, 3, 1}) == 60 && c.multinomial({}) == 1);
    CHECK(c.multinomial({0, -1}) == 0 && c.multinomial({0, 0}) == 1);
    CHECK(c.lattice_paths(3, 2) == 10 && c.lattice_paths(-1, 1) == 0);
    CHECK(c.derangement(0) == 1 && c.derangement(4) == 9 && c.derangement(1) == 0);
    CHECK(c.positive_compositions(0, 0) == 1 && c.positive_compositions(1, 0) == 0);
    CHECK(c.stars_and_bars(0, 0) == 1 && c.stars_and_bars(1, 0) == 0);
    CHECK(c.column(0, -1).empty() && c.row(-1).empty());
    CHECK(c.column(2, 4) == decltype(c.column(2, 4))({0, 0, 1, 3, 6}));
    CHECK(c.row(4) == decltype(c.row(4))({1, 4, 6, 4, 1}));
    ll votes[11][11]{}, positive[11][11]{}, weak[11][11]{};
    votes[0][0] = positive[0][0] = weak[0][0] = 1;
    for (int i = 0; i <= 10; ++i) {
        for (int j = 0; j <= 10; ++j) {
            if (i >= j && i) votes[i][j] = votes[i - 1][j] + (j ? votes[i][j - 1] : 0);
            if (j) {
                for (int k = 0; k <= i; ++k) {
                    weak[i][j] += weak[i - k][j - 1];
                    if (k) positive[i][j] += positive[i - k][j - 1];
                }
            }
            CHECK(c.ballot(i, j) == votes[i][j]);
            CHECK(c.positive_compositions(i, j) == positive[i][j]);
            CHECK(c.stars_and_bars(i, j) == weak[i][j]);
            CHECK(c.hom_large(j, i) == weak[i][j]);
            CHECK(c.perm_large(i, j) == c.perm(i, j));
        }
        CHECK(c.catalan(i) == votes[i][i]);
    }
}

// mod() のない既存の型でも乗算と inv() だけで val を使用可能。
struct Opaque {
    Mint x;
    explicit Opaque(ll v) : x(v) {}
    Opaque operator*(Opaque y) const { return Opaque((x * y.x).val()); }
    Opaque inv() const { return Opaque(x.inv().val()); }
};

void check_factorials() {
    const BinomModLL a;
    const BinomMod<Mint> b;
    CHECK(a.max_n() == 0 && b.max_n() == 0);
    CHECK(BinomMod<Opaque>(10).val(10, 3).x == 120);
    int growths = 0;
    Mint fact = 1;
    for (int i = 1; i <= 10000; ++i) {
        int before = a.max_n();
        a.ensure(i);
        growths += a.max_n() != before;
        fact *= i;
        CHECK(a.max_n() >= i && a.fact(i) == fact.val() && b.fact(i) == fact);
        CHECK(fact * b.inv_fact(i) == 1 && a.inv_fact(i) == b.inv_fact(i).val());
        CHECK(a.inv(i) * i % a.mod() == 1 && b.inv(i) * i == 1);
        int k = i / 3;
        CHECK(a(i, k) == b(i, k).val() && b.inv_comb(i, k) * b(i, k) == 1);
        CHECK(a.inv_comb(i, k) * a(i, k) % a.mod() == 1);
        CHECK(a.comb_large(i, std::min(i, 7)) == a(i, std::min(i, 7)));
    }
    CHECK(growths < 20);
    CHECK(b.comb_large(1000000000000000000LL, 5) == 846429405);
    CHECK(a.comb_large(max_ll, 1) == max_ll % a.mod());
    CHECK(a.comb_large(max_ll, max_ll) == 1 && a.comb_large(max_ll, -1) == 0);
    const BinomModLL small(3, 25);
    CHECK(small(4, 2) == 6 && small.max_n() == 4);
    check_throws<std::domain_error>([&] { small.ensure(5); });
    CHECK(small(4, 2) == 6 && small.comb_large(7, 3) == 10);
    CHECK(small.perm_large(6, 2) == 5 && small.derangement(6) == 15);
    check_throws<std::domain_error>([&] { small.inv(0); });
    check_throws<std::domain_error>([&] { small.inv_comb(2, 3); });
    check_throws<std::invalid_argument>([] { BinomModLL(0, 1); });
    check_throws<std::invalid_argument>([] { BinomModLL(-1); });
    check_throws<std::length_error>([&] { a.ensure(max_ll); });
    using Dynamic = atcoder::dynamic_modint<54>;
    Dynamic::set_mod(49);
    const BinomMod<Dynamic> d(4);
    CHECK(d(6, 2) == 15);
    check_throws<std::domain_error>([&] { d.ensure(7); });
    Dynamic::set_mod(13);
    check_throws<std::logic_error>([&] { d(4, 2); });
    for (ll m : {4294967291LL, 4294967311LL, 2305843009213693951LL, 9223372036854775783LL}) {
        BinomModLL c(66, m);
        for (int n = 0; n <= 66; ++n)
            for (int k = 0; k <= n; ++k)
                CHECK(c(n, k) == binom_exact(n, k) % m);
    }
}

void check_arbitrary() {
    CHECK(factorial_valuation(10, 2) == 8 && factorial_valuation(10, 5) == 2);
    CHECK(factorial_valuation(max_ll, 2) == max_ll - 63);
    check_throws<std::invalid_argument>([] { factorial_valuation(9, 1); });
    check_throws<std::invalid_argument>([] { BinomAnyMod(0); });
    check_throws<std::invalid_argument>([] { BinomPrimePower(15, 1); });
    check_throws<std::invalid_argument>([] { BinomPrimePower(2, 0); });
    check_throws<std::overflow_error>([] { BinomPrimePower(2, 63); });
    for (int m = 1; m <= 256; ++m) {
        const BinomAnyMod c(m), direct(m, 0);
        CHECK(c(-1, 0) == 0 && c.val(2, -1) == 0 && c(2, 3) == 0);
        std::vector<ll> row(81);
        row[0] = 1 % m;
        for (int n = 0; n <= 80; ++n) {
            for (int k = 0; k <= n; ++k) {
                CHECK(c(n, k) == row[k]);
                CHECK(direct(n, k) == row[k]);
            }
            for (int k = n + 1; k <= 80 && k > 0; --k) row[k] = (row[k] + row[k - 1]) % m;
        }
    }
    std::mt19937_64 rng(20261213);
    for (int p : {2, 3, 5, 7, 13, 29, 101, 1009}) {
        BinomModLL c(0, p);
        BinomPrimePower pp(p, 1);
        for (int i = 0; i < 1000; ++i) {
            ll n = ll(rng() >> 1), k = ll(rng() % (n + 1ULL));
            CHECK(c.lucas(n, k) == pp(n, k));
            CHECK(c.lucas(n, k) == c.lucas(n, n - k));
        }
    }
    for (ll m : {8LL, 27LL, 49LL, 720720LL, 524288LL, 999983LL, 1000000LL,
                 1000000007LL * 1000000009LL, 1LL << 62, max_ll}) {
        BinomAnyMod c(m), direct(m, 0);
        for (int i = 0; i < 1000; ++i) {
            ll n = max_ll - ll(rng() % 1000000), k = ll(rng() % 80);
            CHECK(c(n, k) == direct(n, k));
            CHECK(c(n, n - k) == c(n, k));
            CHECK(c(n, k) == (__int128(c(n - 1, k - 1)) + c(n - 1, k)) % m);
        }
        CHECK(c(max_ll, 2) == (__int128(max_ll) * (max_ll - 1) / 2) % m);
    }
    CHECK(BinomAnyMod(1000000007LL * 1000000009LL)(1000000000000000000LL, 5) == 988142659918905455LL);
    CHECK(BinomAnyMod(8)(6, 2) == 7);
    CHECK(BinomPrimePower(2, 3).val(100, 2) == 6);
}
} // namespace

int main() {
    check_exact();
    check_counting(Binom());
    check_counting(BinomMod<Mint>());
    check_counting(BinomModLL());
    check_factorials();
    check_arbitrary();
    std::cout << "Binom tests passed\n";
}
