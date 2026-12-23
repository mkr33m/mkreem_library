#include "../Math/bitwise_convolution.hpp"
#include "../Math/divisor_transform.hpp"
#include "../Math/set_power_series.hpp"
#include "../Others/Ops.hpp"
#include <atcoder/modint>
#include <cassert>
#include <climits>
#include <iostream>
#include <numeric>
#include <random>

using Mint = atcoder::modint998244353;
template <typename T> using Vec = std::vector<T>;
std::mt19937 rng(20261212);

template <typename E, typename F>
void rejects(F run) {
    try {
        run();
    } catch (const E&) {
        return;
    }
    assert(false);
}

template <typename T>
Vec<T> random_vector(int n) {
    Vec<T> a(n);
    for (auto& x : a) x = int(rng() % 11) - 5;
    return a;
}

template <typename T>
void check_transforms(int n) {
    auto a = random_vector<T>(n);
    Vec<T> z(n), m(n), u(n), v(n), h(n);
    auto ranked = ranked_zeta_transform(a);
    for (int i = 0; i < n; ++i) {
        Vec<T> row(ranked.size());
        for (int j = 0; j < n; ++j) {
            T signed_term = __builtin_parity(i ^ j) ? T(0) - a[j] : a[j];
            if ((i & j) == j) {
                z[i] += a[j];
                m[i] += signed_term;
                row[__builtin_popcount(j)] += a[j];
            }
            if ((i & j) == i) {
                u[i] += a[j];
                v[i] += signed_term;
            }
            h[i] += __builtin_parity(i & j) ? T(0) - a[j] : a[j];
        }
        for (std::size_t k = 0; k < row.size(); ++k) assert(row[k] == ranked[k][i]);
    }
    assert(ranked_mobius_transform(ranked) == a);
    Vec<T> b = a, c = a, d = a, e = a, w = a;
    subset_zeta_transform(b);
    subset_mobius_transform(c);
    superset_zeta_transform(d);
    superset_mobius_transform(e);
    walsh_hadamard_transform(w);
    assert(b == z && c == m && d == u && e == v && w == h);
    subset_mobius_transform(b);
    subset_zeta_transform(c);
    superset_mobius_transform(d);
    superset_zeta_transform(e);
    inverse_walsh_hadamard_transform(w);
    assert(b == a && c == a && d == a && e == a && w == a);
}

template <typename T>
void check_large() {
    const int n = 1 << 16;
    Vec<T> a = random_vector<T>(n);
    if constexpr (zeta_detail::is_mint<T> || std::is_unsigned_v<T>)
        for (auto& x : a) x = T(rng());
    auto b = a, c = a, d = a, x = a, y = a, w = a;
    for (int h = 1; h < n; h *= 2) {
        for (int i = 0; i < n; ++i) if (!(i & h)) {
            x[i + h] += x[i];
            y[i] += y[i + h];
            const auto t = w[i];
            w[i] += w[i + h];
            w[i + h] = t - w[i + h];
        }
    }
    subset_zeta_transform(b);
    superset_zeta_transform(c);
    walsh_hadamard_transform(d);
    assert(b == x && c == y && d == w);
    subset_mobius_transform(b);
    superset_mobius_transform(c);
    assert(b == a && c == a);
}

// 下位ビットからの段融合と独立に、上位ビットから 1 段ずつ計算する。
// ゼータ変換を通さない入力でもメビウス変換を直接照合する。
template <typename T>
void check_blocks(int n) {
    auto a = random_vector<T>(n);
    if constexpr (std::is_unsigned_v<T> || zeta_detail::is_mint<T>) {
        for (auto& x : a) {
            const auto hi = rng();
            x = T((static_cast<unsigned long long>(hi) << 32) | rng());
        }
        a.front() = 0;
        a.back() = T(-1);
    } else if constexpr (sizeof(T) == 8) {
        for (auto& x : a) x *= (1LL << 33) + 1;
    }
    for (bool upper : {false, true}) {
        for (bool inverse : {false, true}) {
            auto actual = a, expected = a;
            for (int h = n / 2; h; h /= 2) {
                for (int i = 0; i < n; ++i) {
                    if (bool(i & h) == upper) continue;
                    if (inverse) expected[i] -= expected[i ^ h];
                    else expected[i] += expected[i ^ h];
                }
            }
            if (upper) {
                if (inverse) superset_mobius_transform(actual);
                else superset_zeta_transform(actual);
            } else {
                if (inverse) subset_mobius_transform(actual);
                else subset_zeta_transform(actual);
            }
            assert(actual == expected);
        }
    }

    // 一方を疎にすればブロックをまたぐ畳み込みも線形時間で直接検算できる。
    Vec<T> b(n), by_or(n), by_and(n);
    for (int j : {0, n / 3, n / 2, n - 1}) {
        if constexpr (zeta_detail::is_mint<T>) b[j] = T(rng());
        else b[j] = j & 1 ? T(-3) : T(2);
        for (int i = 0; i < n; ++i) {
            by_or[i | j] += a[i] * b[j];
            by_and[i & j] += a[i] * b[j];
        }
    }
    assert(or_convolution(a, b) == by_or);
    assert(and_convolution(a, b) == by_and);
}

template <typename T, typename Combine>
Vec<T> naive(const Vec<T>& a, const Vec<T>& b, Combine combine) {
    int n = int(a.size());
    Vec<T> c(n);
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < n; ++j) {
            const int k = combine(i, j);
            if (0 <= k && k < n) c[k] += a[i] * b[j];
        }
    return c;
}

int disjoint(int i, int j) { return i & j ? -1 : i | j; }

template <typename T>
void check_convolutions(int n) {
    auto a = random_vector<T>(n), b = random_vector<T>(n);
    assert(or_convolution(a, b) == naive(a, b, std::bit_or<int>{}));
    assert(and_convolution(a, b) == naive(a, b, std::bit_and<int>{}));
    assert(xor_convolution(a, b) == naive(a, b, std::bit_xor<int>{}));
    assert(subset_convolution(a, b) == naive(a, b, disjoint));
    Vec<T> x(n), y(n), z(n);
    x[0] = y[n - 1] = z[0] = 1;
    for (int k = 0; k <= 4; ++k) {
        assert(or_convolution_pow(a, k) == x);
        assert(and_convolution_pow(a, k) == y);
        assert(xor_convolution_pow(a, k) == z);
        if (k == 4) break;
        x = naive(x, a, std::bit_or<int>{});
        y = naive(y, a, std::bit_and<int>{});
        z = naive(z, a, std::bit_xor<int>{});
    }
}

template <typename T>
void check_series(int n) {
    auto f = random_vector<T>(n);
    f[0] = 0;
    // 最小要素を含むブロックを列挙する独立な O(3^n) の分割 DP。
    Vec<T> g(n);
    g[0] = 1;
    for (int s = 1; s < n; ++s)
        for (int t = s; t; t = (t - 1) & s)
            if (t & (s & -s)) g[s] += f[t] * g[s ^ t];
    assert(set_power_series_exp(f) == g);
    assert(set_power_series_log(g) == f);
    f[0] = -1;
    auto inv = set_power_series_inv(f);
    Vec<T> one(n);
    one[0] = 1;
    assert(naive(f, inv, disjoint) == one);
    assert(set_power_series_mul(f, inv) == one);
}

void check_divisors(int n, const osa_k& table) {
    auto a = random_vector<long long>(n + 1), b = random_vector<long long>(n + 1);
    auto x = a, y = a;
    divisor_zeta_transform(x, &table);
    multiple_zeta_transform(y);
    assert(x[0] == a[0] && y[0] == a[0]);
    Vec<long long> gcd(n + 1), lcm(n + 1);
    for (int i = 1; i <= n; ++i) {
        long long d = 0, m = 0;
        for (int j = 1; j <= n; ++j) {
            if (i % j == 0) d += a[j];
            if (j % i == 0) m += a[j];
            gcd[std::gcd(i, j)] += a[i] * b[j];
            const int k = std::lcm(i, j);
            if (k <= n) lcm[k] += a[i] * b[j];
        }
        assert(x[i] == d && y[i] == m);
    }
    divisor_mobius_transform(x);
    multiple_mobius_transform(y, &table);
    assert(x == a && y == a);
    assert(gcd_convolution(a, b, &table) == gcd);
    assert(lcm_convolution(a, b) == lcm);
}

struct Value { int x; };
Value operator+(Value a, Value b) { return {a.x + b.x}; }
Value operator-(Value a, Value b) { return {a.x - b.x}; }

void check_edges() {
    Vec<Value> v = {Value{1}, Value{3}};
    void (*original)(Vec<Value>&) = subset_zeta_transform<Value>;
    original(v);
    assert(v[1].x == 4);
    subset_mobius_transform(v);
    assert(v[1].x == 3);
    Vec<int> a{3, -1, 7, 4}, b = a, c = a;
    subset_zeta_transform(a, [](int u, int w) { return std::max(u, w); });
    assert(a == Vec<int>({3, 3, 7, 7}));
    superset_zeta_transform(b, MinMaxOps<int>::add);
    assert(b == Vec<int>({-1, -1, 4, 4}));
    for (bool upper : {false, true}) {
        auto d = c;
        if (upper) {
            superset_zeta_transform(d, XorAndOps<int>::add);
            superset_mobius_transform(d, XorAndOps<int>::sub);
        } else {
            subset_zeta_transform(d, XorAndOps<int>::add);
            subset_mobius_transform(d, XorAndOps<int>::sub);
        }
        assert(d == c);
    }
    Vec<bool> bits{false, true, false, false};
    subset_zeta_transform(bits, BoolOps::add);
    assert(bits == Vec<bool>({false, true, false, true}));
    Vec<long long> wide{LLONG_MIN, LLONG_MIN};
    inverse_walsh_hadamard_transform(wide);
    assert(wide[0] == LLONG_MIN && wide[1] == 0);
    assert(xor_convolution_pow(Vec<int>{0, 1}, LLONG_MAX) == Vec<int>({0, 1}));
    assert(osa_k(10).primes_up_to(10) == Vec<int>({2, 3, 5, 7}));
    assert(osa_k(1).primes_up_to(1).empty());
    Vec<int> empty, bad(3), odd{0, 1};
    multiple_zeta_transform(empty);
    assert(gcd_convolution(empty, empty).empty());
    rejects<std::out_of_range>([] { osa_k(3).primes_up_to(4); });
    rejects<std::invalid_argument>([&] { subset_zeta_transform(empty); });
    rejects<std::invalid_argument>([&] { superset_mobius_transform(bad); });
    rejects<std::invalid_argument>([&] { subset_convolution(c, odd); });
    rejects<std::invalid_argument>([&] { and_convolution(c, odd); });
    rejects<std::invalid_argument>([&] { and_convolution(empty, empty); });
    rejects<std::invalid_argument>([&] { or_convolution(bad, bad); });
    rejects<std::invalid_argument>([] { and_convolution(Vec<Mint>(65), Vec<Mint>(65)); });
    rejects<std::invalid_argument>([&] { or_convolution_pow(c, -1); });
    rejects<std::invalid_argument>([&] { lcm_convolution(c, odd); });
    rejects<std::invalid_argument>([] { ranked_mobius_transform<int>({Vec<int>(2), Vec<int>(1)}); });
    rejects<std::domain_error>([&] { inverse_walsh_hadamard_transform(odd); });
    rejects<std::domain_error>([] {
        Vec<atcoder::static_modint<2>> a(2);
        inverse_walsh_hadamard_transform(a);
    });
    rejects<std::domain_error>([&] { set_power_series_exp(c); });
    rejects<std::domain_error>([&] { set_power_series_log(c); });
    rejects<std::domain_error>([&] { set_power_series_inv(c); });
    rejects<std::domain_error>([] { set_power_series_inv(Vec<atcoder::static_modint<6>>{2}); });
}

// 逆変換で入力を作り、ゼータ変換後のすべての点で積を直接照合する。
template <typename M>
void check_products() {
    Vec<M> a(1 << 15), b(a.size());
    for (int i = 0; i < int(a.size()); ++i) {
        a[i] = rng();
        b[i] = rng();
    }
    for (int i = 0; i < 64; ++i) {
        a[i] = M(-1 - i / 8);
        b[i] = M(-1 - i % 8);
    }
    auto expected = a;
    for (int i = 0; i < int(a.size()); ++i) expected[i] *= b[i];
    superset_mobius_transform(a);
    superset_mobius_transform(b);
    auto c = and_convolution(a, b);
    superset_zeta_transform(c);
    assert(c == expected);
}

int main() {
    check_edges();
    check_products<Mint>();
    check_products<atcoder::modint1000000007>();
    for (int n = 1; n <= 128; n *= 2) {
        for (int t = 0; t < 12; ++t) {
            check_transforms<int>(n);
            check_transforms<Mint>(n);
            check_convolutions<long long>(n);
            check_convolutions<Mint>(n);
            check_series<long long>(n);
            check_series<Mint>(n);
            check_series<atcoder::static_modint<2>>(n);
        }
    }
    osa_k table(256);
    for (int n = 0; n <= 128; ++n) check_divisors(n, table);
    check_large<int>();
    check_large<unsigned>();
    check_large<long long>();
    check_large<unsigned long long>();
    check_large<Mint>();
    check_large<atcoder::static_modint<2147483647>>();
    check_large<atcoder::static_modint<1>>();
    check_large<double>();
    check_convolutions<atcoder::static_modint<2147483647>>(256);
    for (int bits = 5; bits <= 15; ++bits) {
        check_blocks<int>(1 << bits);
        check_blocks<long long>(1 << bits);
        check_blocks<Mint>(1 << bits);
    }
    check_blocks<unsigned long long>(1 << 15);
    check_blocks<atcoder::static_modint<2147483647>>(1 << 14);
    check_blocks<atcoder::modint1000000007>(1 << 16);
    check_blocks<Mint>(1 << 16);
    check_blocks<long long>(1 << 17);
    check_blocks<Mint>(1 << 18);
    Vec<Mint> f(1 << 10, 1);
    auto product = subset_convolution(f, f);
    for (int i = 0; i < int(f.size()); ++i) assert(product[i] == (1 << __builtin_popcount(i)));
    std::cout << "Zeta, bitwise, subset, set series and divisor tests passed.\n";
}
