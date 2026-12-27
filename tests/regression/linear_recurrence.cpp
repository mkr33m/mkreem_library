#include "../../Math/LinearRecurrence.hpp"
#include "../../ac-library/atcoder/modint.hpp"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <stdexcept>
#include <vector>

namespace {
using Mint = atcoder::modint998244353;
using U64 = std::uint64_t;
using std::vector;
std::mt19937_64 rng(144229);

#define CHECK(expr) do { if (!(expr)) { \
    std::fprintf(stderr, "linear_recurrence.cpp:%d: %s\n", __LINE__, #expr); \
    std::abort(); \
} } while (false)

template<class F>
void check_invalid(F f) {
    try {
        f();
    } catch (const std::invalid_argument&) {
        return;
    }
    CHECK(false);
}

// 等号判定・除算・複合代入を持たない環。
struct Ring {
    U64 v;
    Ring(U64 x = 0) : v(x) {}
    friend Ring operator+(Ring x, Ring y) { return x.v + y.v; }
    friend Ring operator-(Ring x, Ring y) { return x.v - y.v; }
    friend Ring operator*(Ring x, Ring y) { return x.v * y.v; }
};

template<class T>
vector<T> generate_terms(vector<T> a, const vector<T>& c, int n) {
    for (int i = int(a.size()); i < n; ++i) {
        T x = 0;
        for (int j = 0; j < int(c.size()); ++j) x += c[j] * a[i - j - 1];
        a.push_back(x);
    }
    return a;
}

template<class T>
void compare_direct(int d) {
    vector<T> a(d), c(d);
    for (auto& x : a) x = T(rng());
    for (auto& x : c) x = T(rng());
    const LinearRecurrence<T> f(a, c);
    CHECK(int(f.order()) == d);
    const int n = 3 * d + 73;
    const auto terms = generate_terms(a, c, n);
    vector<T> pref(n + 1);
    for (int i = 0; i < n; ++i) pref[i + 1] = pref[i] + terms[i];
    for (int r : {0, d / 2, d, d + 1, d + 2, 2 * d + 1, n - 1}) {
        CHECK(f.nth(r) == terms[r]);
        CHECK(f.prefix_sum(r) == pref[r]);
        const int l = int(rng() % (r + 1));
        CHECK(f.sum(l, r) == pref[r] - pref[l]);
        const auto w = f.coefficients(r);
        CHECK(w.size() == a.size());
        T x = 0;
        for (int i = 0; i < d; ++i) {
            if (r < d) CHECK(w[i] == T(i == r));
            x += w[i] * a[i];
        }
        CHECK(x == terms[r]);
    }
    for (int k : {0, d / 2, d + 1, 2 * d + 7})
        CHECK(f.terms(k, n - k) == vector<T>(terms.begin() + k, terms.end()));
    if (d >= 3) CHECK(f.terms(1, 2) == vector<T>(a.begin() + 1, a.begin() + 3));
    CHECK(f.terms(n - 1, 1) == vector<T>{terms.back()});
    CHECK(f[n - 1] == terms.back());
    CHECK(linear_recurrence(a, c, n - 1) == terms.back());
}

// NTT に向かない法で、畳み込みの係数が 64 bit に収まらない場合も照合する。
template<class T>
void check_large_product(int d) {
    vector<T> a(d), c(d);
    for (auto& x : a) x = T(T::mod() - 1 - rng() % 1000);
    for (auto& x : c) x = T(T::mod() - 1 - rng() % 1000);
    const LinearRecurrence<T> f(a, c);
    const int k = 2 * d + 41;
    const auto terms = generate_terms(a, c, k + 269);
    CHECK(f.nth(k) == terms[k]);
    CHECK(f.terms(k, 269) == vector<T>(terms.begin() + k, terms.end()));
    T sum = 0;
    for (int i = 0; i < k; ++i) sum += terms[i];
    CHECK(f.prefix_sum(k) == sum);
}

// Q(x) = (1 - x^p) R(x) で密な係数を作ると、任意の周期 p の列が解になる。
template<class T>
void check_periodic(int d) {
    const int p = std::min(7, d);
    vector<T> a(d), q(d + 1);
    for (int i = 0; i < d; ++i) a[i] = i < p ? T(rng()) : a[i - p];
    for (int i = 0; i <= d - p; ++i) {
        const T x = i == 0 ? T(1) : T(rng());
        q[i] += x;
        q[i + p] -= x;
    }
    vector<T> c(d);
    for (int i = 0; i < d; ++i) c[i] = T(0) - q[i + 1];
    const LinearRecurrence<T> f(a, c);
    vector<T> s(p + 1);
    for (int i = 0; i < p; ++i) s[i + 1] = s[i] + a[i];
    auto prefix = [&](U64 n) { return T(n / p) * s[p] + s[n % p]; };
    const U64 l = (U64(1) << 63) + 6, r = UINT64_MAX;
    CHECK(f.nth(l) == a[l % p]);
    CHECK(f[r] == a[r % p]);
    CHECK(f.prefix_sum(r) == prefix(r));
    CHECK(f.sum(l, r) == prefix(r) - prefix(l));
    CHECK(f.sum(r, r) == T(0));
    if (d <= 257) {
        const auto weights = f.coefficients(r);
        CHECK(weights.size() == a.size());
        T x = 0;
        for (int i = 0; i < d; ++i) x += weights[i] * a[i];
        CHECK(x == a[r % p]);
    }
    CHECK(f.terms(r, 0).empty());
    const auto block = f.terms(r - 2, d + 13);
    CHECK(int(block.size()) == d + 13);
    for (int i = 0; i < d + 13; ++i) CHECK(block[i] == a[((r - 2) % p + i) % p]);
}

// 短い GF(2) 列の全候補を調べ、推定した次数が最小であることも検証する。
void check_minimal() {
    using Bit = atcoder::static_modint<2>;
    for (int n = 0; n <= 8; ++n) {
        for (int bits = 0; bits < (1 << n); ++bits) {
            vector<Bit> a(n);
            for (int i = 0; i < n; ++i) a[i] = bits >> i & 1;
            const auto c = berlekamp_massey(a);
            auto fits = [&](const vector<Bit>& coeff) {
                vector<Bit> init(a.begin(), a.begin() + coeff.size());
                return generate_terms(init, coeff, n) == a;
            };
            CHECK(c.size() <= a.size());
            CHECK(fits(c));
            for (int k = 0; k < int(c.size()); ++k) {
                vector<Bit> trial(k);
                for (int mask = 0; mask < (1 << k); ++mask) {
                    for (int i = 0; i < k; ++i) trial[i] = mask >> i & 1;
                    CHECK(!fits(trial));
                }
            }
        }
    }
}

void check_prediction() {
    for (int d : {1, 2, 7, 23, 128}) {
        vector<Mint> a(d), c(d);
        for (auto& x : a) x = rng();
        for (auto& x : c) x = rng();
        if (d % 2 == 0) c.back() = 0;
        const auto terms = generate_terms(a, c, 4 * d + 11);
        const vector<Mint> train(terms.begin(), terms.begin() + 2 * d);
        const auto inferred = berlekamp_massey(train);
        const auto model = LinearRecurrence<Mint>::from_sequence(train);
        CHECK(int(model.order()) == int(inferred.size()));
        CHECK(model[terms.size() - 1] == terms.back());
        CHECK(inferred.size() <= a.size());
        a.resize(inferred.size());
        CHECK(generate_terms(a, inferred, int(terms.size())) == terms);
    }
}
} // namespace

int main() {
    const LinearRecurrence<long long> fib({0, 1}, {1, 1});
    CHECK(fib[10] == 55 && fib.prefix_sum(10) == 88 && fib.sum(3, 7) == 18);
    check_invalid([] { LinearRecurrence<Mint>({1}, {2, 3}); });
    check_invalid([] { linear_recurrence(vector<Mint>{1}, vector<Mint>{}, 0); });
    check_invalid([&] { fib.sum(5, 4); });
    const LinearRecurrence<Ring> f({0, 1}, {1, 1});
    CHECK(f[10].v == 55 && f.prefix_sum(10).v == 88 && f.sum(3, 7).v == 18);
    CHECK(f.terms(10, 3)[2].v == 144 && f.coefficients(10)[1].v == 55);
    const LinearRecurrence<Mint> empty({}, {}), finite({7, 2, 5}, {0, 0, 0});
    CHECK(empty[UINT64_MAX] == 0 && empty.prefix_sum(UINT64_MAX) == 0);
    CHECK(finite[UINT64_MAX] == 0 && finite.prefix_sum(UINT64_MAX) == 14);
    using Dynamic = atcoder::dynamic_modint<17>;
    for (int mod : {1, 8, 1000000006}) {
        Dynamic::set_mod(mod);
        compare_direct<Dynamic>(15);
        check_periodic<Dynamic>(11);
    }
    for (int d = 0; d <= 12; ++d) {
        compare_direct<U64>(d);
        compare_direct<atcoder::modint1000000007>(d);
        compare_direct<Mint>(d);
    }
    for (int d : {31, 64, 127, 128, 129, 255, 256, 257, 513, 769, 1024, 1025})
        compare_direct<Mint>(d);
    for (int d : {1, 2, 7, 63, 128, 257, 1024, 1025}) check_periodic<Mint>(d);
    check_periodic<U64>(19);
    check_periodic<atcoder::modint1000000007>(97);
    check_periodic<atcoder::modint1000000007>(513);
    check_periodic<atcoder::modint1000000007>(1024);
    check_large_product<atcoder::modint1000000007>(2049);
    Dynamic::set_mod(2000000000);
    check_large_product<Dynamic>(1025);
    check_periodic<Dynamic>(1023);
    check_minimal();
    check_prediction();
}
