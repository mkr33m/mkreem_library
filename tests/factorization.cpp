#include "../Math/enum_divisors.hpp"
#include "../Math/osa_k.hpp"
#include "../Math/prime_factorize_map.hpp"
#include "../Math/prime_factorize_vector.hpp"
#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <initializer_list>
#include <iostream>
#include <limits>
#include <random>
#include <stdexcept>

#define CHECK(...) do { if (!(__VA_ARGS__)) { \
    std::cerr << "check failed on line " << __LINE__ << ": " << #__VA_ARGS__ << '\n'; \
    std::abort(); \
} } while (false)

namespace {
using U = std::uint64_t;
using Powers = std::vector<std::pair<U, int>>;

Powers trial(U n) {
    Powers factors;
    for (U p = 2; p * p <= n; ++p) {
        if (n % p) continue;
        int e = 0;
        do { ++e; n /= p; } while (n % p == 0);
        factors.emplace_back(p, e);
    }
    if (n != 1) factors.emplace_back(n, 1);
    return factors;
}

void check_small(int n, osa_k& table) {
    const auto expected = trial(n);
    // BinomAnyMod も使う単独の素数判定。小さい n は表引きや試し割りで分解を終えるため別に確認する。
    CHECK(factorization_detail::is_prime(n) == (expected.size() == 1 && expected[0].second == 1));
    const auto factors = prime_factorize_vector(n);
    CHECK(factors == std::vector<std::pair<int, int>>(expected.begin(), expected.end()));
    CHECK(prime_factorize_map(n) == std::map<int, int>(factors.begin(), factors.end()));
    std::vector<int> divisors;
    for (int d = 1; d <= n / d; ++d) {
        if (n % d) continue;
        divisors.push_back(d);
        if (d != n / d) divisors.push_back(n / d);
    }
    std::sort(divisors.begin(), divisors.end());
    CHECK(enum_divisors(n) == divisors);
    if (n <= 100000) {
        std::vector<std::pair<long long, long long>> pf(factors.begin(), factors.end());
        CHECK(table.prime_factorize(n) == pf);
        std::vector<long long> dfs;
        table.dfs(pf, dfs);
        CHECK(table.enum_divisors_unsorted(n) == dfs);
        CHECK(table.enum_divisors(n) == std::vector<long long>(divisors.begin(), divisors.end()));
    }
}

void check_large(U n, const Powers& expected) {
    CHECK(prime_factorize_vector(n) == expected);
    CHECK(prime_factorize_map(n) == std::map<U, int>(expected.begin(), expected.end()));
    std::size_t count = 1;
    U rest = n;
    for (auto [p, e] : expected) {
        count *= e + 1;
        while (e--) {
            CHECK(rest % p == 0);
            rest /= p;
        }
    }
    CHECK(rest == 1);
    auto d = enum_divisors(n);
    CHECK(d.size() == count);
    for (std::size_t i = 0; i < count; ++i) {
        CHECK(d[i] && n % d[i] == 0);
        CHECK(i == 0 || d[i - 1] < d[i]);
        CHECK(d[count - 1 - i] == n / d[i]);
    }
}

template<class E, class F>
void expect_error(F run) {
    try {
        run();
    } catch (const E&) {
        return;
    }
    CHECK(false);
}

// 既存の要素を上書きし、確保済みの領域に収まる限りその領域を使う。
template<class T>
void check_reuse(std::initializer_list<T> values) {
    std::vector<std::pair<T, int>> pf(3, {T(9), 9});
    std::vector<T> divs(7, T(9));
    pf.reserve(32);
    divs.reserve(512);
    const auto* pf_data = pf.data();
    const auto* divs_data = divs.data();
    const auto pf_capacity = pf.capacity(), divs_capacity = divs.capacity();
    for (T n : values) {
        prime_factorize_into(n, pf);
        enum_divisors_into(n, divs);
        CHECK(pf == prime_factorize_vector(n));
        CHECK(divs == enum_divisors(n));
        CHECK(pf.capacity() == pf_capacity && (pf.empty() || pf.data() == pf_data));
        CHECK(divs.capacity() == divs_capacity && (divs.empty() || divs.data() == divs_data));
    }
}

void check_output_buffers() {
    check_reuse<std::int8_t>({60, 1, -12, 0, -128, 127, 36});
    check_reuse<std::uint8_t>({255, 1, 0, 36, 128, 255});
    check_reuse<int>({720720, 0, 1, -1, std::numeric_limits<int>::min(), 1441440, 12});
    check_reuse<U>({U(1) << 63, 1, 0, std::numeric_limits<U>::max(), 30});
#if defined(__SIZEOF_INT128__)
    check_reuse<__int128_t>({__int128_t(1) << 100, -12, 1, 0, 60});
    check_reuse<__uint128_t>({__uint128_t(1) << 100, 1, 0, 36});
#endif
    std::vector<std::pair<int, int>> pf;
    std::vector<int> divs;
    prime_factorize_into(60, pf);
    enum_divisors_into(60, divs);
    CHECK(pf == std::vector<std::pair<int, int>>{{2, 2}, {3, 1}, {5, 1}});
    CHECK(divs == std::vector<int>({1, 2, 3, 4, 5, 6, 10, 12, 15, 20, 30, 60}));
    prime_factorize_into(1, pf);
    enum_divisors_into(1, divs);
    CHECK(pf.empty() && divs == std::vector<int>{1});
    for (int n : {0, -12}) {
        prime_factorize_into(n, pf);
        enum_divisors_into(n, divs);
        CHECK(pf == std::vector<std::pair<int, int>>{{n, 1}} && divs.empty());
    }
}

void check_table_buffers() {
    using ll = long long;
    std::vector<std::pair<ll, ll>> pf;
    std::vector<ll> divs;
    osa_k table(720720);
    table.prime_factorize_into(60, pf);
    table.enum_divisors_unsorted_into(60, divs);
    CHECK(pf == std::vector<std::pair<ll, ll>>{{2, 2}, {3, 1}, {5, 1}});
    CHECK(divs == std::vector<ll>({1, 5, 3, 15, 2, 10, 6, 30, 4, 20, 12, 60}));
    pf.reserve(32);
    divs.reserve(512);
    const auto* pf_data = pf.data();
    const auto* divs_data = divs.data();
    for (int n : {720720, 1, 60, 2, 59049, 720720}) {
        table.prime_factorize_into(n, pf);
        CHECK(pf == table.prime_factorize(n));
        CHECK(pf.empty() || pf.data() == pf_data);
        table.enum_divisors_into(n, divs);
        CHECK(divs == enum_divisors(ll(n)) && divs.data() == divs_data);
        std::vector<ll> dfs;
        table.dfs(pf, dfs);
        table.enum_divisors_unsorted_into(n, divs);
        CHECK(divs == dfs && divs.data() == divs_data);
    }

    for (ll n : {-1LL, ll(std::numeric_limits<int>::max()), std::numeric_limits<ll>::max()})
        expect_error<std::length_error>([&] { (void)osa_k(n); });
    osa_k empty(0);
    CHECK(empty.primes_up_to(0).empty());
    expect_error<std::out_of_range>([&] { empty.prime_factorize(1); });
    for (int n : {-1, 720721})
        expect_error<std::out_of_range>([&] { table.primes_up_to(n); });
    for (ll n : {std::numeric_limits<ll>::min(), -1LL, 0LL, 720721LL,
                 (1LL << 32) + 1, std::numeric_limits<ll>::max()}) {
        expect_error<std::out_of_range>([&] { table.prime_factorize(n); });
        expect_error<std::out_of_range>([&] { table.prime_factorize_into(n, pf); });
        expect_error<std::out_of_range>([&] { table.enum_divisors(n); });
        expect_error<std::out_of_range>([&] { table.enum_divisors_into(n, divs); });
        expect_error<std::out_of_range>([&] { table.enum_divisors_unsorted(n); });
        expect_error<std::out_of_range>([&] { table.enum_divisors_unsorted_into(n, divs); });
    }
}

void check_boundaries() {
    CHECK(enum_divisors(0U).empty() && enum_divisors(-1).empty());
    CHECK(prime_factorize_vector(0) == std::vector<std::pair<int, int>>{{0, 1}});
    CHECK(prime_factorize_map(-12LL) == std::map<long long, int>{{-12, 1}});
    CHECK(enum_divisors(12) == std::vector<int>({1, 2, 3, 4, 6, 12}));
    CHECK(enum_divisors(std::uint8_t(36)) == std::vector<std::uint8_t>({1, 2, 3, 4, 6, 9, 12, 18, 36}));
    CHECK(prime_factorize_vector(std::int16_t(32767)) ==
          std::vector<std::pair<std::int16_t, int>>{{7,1},{31,1},{151,1}});
    CHECK(prime_factorize_vector(std::numeric_limits<std::uint32_t>::max()) ==
          std::vector<std::pair<std::uint32_t, int>>{{3,1},{5,1},{17,1},{257,1},{65537,1}});
    CHECK(enum_divisors(std::uint32_t(4293001441U)) ==
          std::vector<std::uint32_t>({1, 65521, 4293001441U}));
    CHECK(prime_factorize_vector(std::numeric_limits<long long>::max()) ==
          std::vector<std::pair<long long, int>>{{7,2},{73,1},{127,1},{337,1},{92737,1},{649657,1}});
    check_large(1, {});
    // 約数の個数が順に 255, 256, 258 個となり、半分の作業領域が 127, 128, 129 個になる。
    check_large(65536ULL * 81 * 25, {{2,16},{3,4},{5,2}});
    check_large(128ULL * 2187 * 125, {{2,7},{3,7},{5,3}});
    check_large((U(1) << 42) * 9 * 5, {{2,42},{3,2},{5,1}});
    // さらに 7 を追加すると、64 bit 用の固定長配列の境界を挟む。
    check_large(65536ULL * 81 * 25 * 7, {{2,16},{3,4},{5,2},{7,1}});
    check_large(128ULL * 2187 * 125 * 7, {{2,7},{3,7},{5,3},{7,1}});
    check_large((U(1) << 42) * 9 * 5 * 7, {{2,42},{3,2},{5,1},{7,1}});
    // 最後の素数冪のブロック数が奇数・偶数の両方を確認。
    check_large(128ULL * 2187 * 25, {{2,7},{3,7},{5,2}});
    check_large(256ULL * 2187 * 25, {{2,8},{3,7},{5,2}});
    check_large(256ULL * 2187 * 25 * 7, {{2,8},{3,7},{5,2},{7,1}});
    check_large(256ULL * 2187 * 125, {{2,8},{3,7},{5,3}});
    check_large(256ULL * 2187 * 3125, {{2,8},{3,7},{5,5}});
    // double_block が長さ 2048 の列をマージする場合。
    check_large(7420738134810ULL, {{2,1},{3,1},{5,1},{7,1},{11,1},{13,1},{17,1},{19,1},
                {23,1},{29,1},{31,1},{37,1}});
    // 片方の長さが 2835, 3645, 4050 のとき、4 等分後に 3, 1, 2 個余る。
    for (int e : {6, 8, 9})
        check_large((U(1) << e) * 81 * 25 * 49 * 121 * 169 * 17,
                    {{2,e},{3,4},{5,2},{7,2},{11,2},{13,2},{17,1}});
    // 32 bit の強擬素数と、2^32 の前後で素数・合成数を確認。
    check_large(3215031751ULL, {{151,1},{751,1},{28351,1}});
    check_large(4294967291ULL, {{4294967291ULL,1}});
    check_large(U(1) << 32, {{2,32}});
    check_large((U(1) << 32) + 1, {{641,1},{6700417,1}});
    check_large(4294967311ULL, {{4294967311ULL,1}});
    check_large(4295098369ULL, {{65537,2}});
    // 平方差の探索回数、p-1 法・ECM、遅延正規化の切り替えを挟む素数の積。
    for (U q : {1570697, 1570729}) check_large(700001 * q, {{700001,1},{q,1}});
    for (U q : {8796001, 8796049}) check_large(4000037 * q, {{4000037,1},{q,1}});
    for (U q : {1647030701, 1647030719}) check_large(700000001 * q, {{700000001,1},{q,1}});
    check_large(1152921504606846883ULL, {{1152921504606846883ULL,1}});
    check_large(998244353ULL * 1000000007, {{998244353,1},{1000000007,1}});
    check_large(961748941ULL * 982451653, {{961748941,1},{982451653,1}});
    check_large(1000000000000000000ULL, {{2,18},{5,18}});
    check_large(999381247093216751ULL, {{999665081,1},{999716071,1}});
    check_large(1000000007ULL * 1000000009ULL, {{1000000007,1},{1000000009,1}});
    check_large(U(1) << 63, {{2,63}});
    check_large(12157665459056928801ULL, {{3,40}});
    check_large(341550071728321ULL, {{10670053,1},{32010157,1}});
    check_large(3825123056546413051ULL, {{149491,1},{747451,1},{34233211,1}});
    check_large(18446744073709551557ULL, {{18446744073709551557ULL,1}});
    check_large(4294967291ULL * 4294967291ULL, {{4294967291ULL,2}});
    check_large(4294967291ULL * 4294967279ULL, {{4294967279ULL,1},{4294967291ULL,1}});
    check_large(4294967291ULL * 2147483647ULL, {{2147483647ULL,1},{4294967291ULL,1}});
    check_large(std::numeric_limits<U>::max(),
                {{3,1},{5,1},{17,1},{257,1},{641,1},{65537,1},{6700417,1}});
    check_large(614889782588491410ULL, {{2,1},{3,1},{5,1},{7,1},{11,1},{13,1},{17,1},{19,1},
                {23,1},{29,1},{31,1},{37,1},{41,1},{43,1},{47,1}});
    check_large(897612484786617600ULL,
                {{2,8},{3,4},{5,2},{7,2},{11,1},{13,1},{17,1},{19,1},{23,1},{29,1},{31,1},{37,1}});
#if defined(__SIZEOF_INT128__)
    CHECK(prime_factorize_vector(__int128_t(1) << 100) ==
          std::vector<std::pair<__int128_t, int>>{{2,100}});
    const auto wide = enum_divisors(__uint128_t(1) << 100);
    CHECK(wide.size() == 101);
    for (int i = 0; i <= 100; ++i) CHECK(wide[i] == (__uint128_t(1) << i));
#endif
}
} // namespace

int main() {
    check_boundaries();
    check_output_buffers();
    check_table_buffers();
    osa_k table(100000);
    for (int i = 1; i <= 100000; ++i) check_small(i, table);
    // 2^20 を挟み、試し割りの最後の素数とその次の素数の平方も調べる。
    for (int n : {131 * 7993, 131 * 8009, 1021 * 1021, 1031 * 1031, 1048573, 1048583})
        check_small(n, table);
    osa_k bigger(1500000);
    for (int n : {720720, 831600, 1441440, 1500000}) {
        const auto d = bigger.enum_divisors(n);
        CHECK(d == enum_divisors(static_cast<long long>(n)));
        auto unordered = bigger.enum_divisors_unsorted(n);
        std::sort(unordered.begin(), unordered.end());
        CHECK(d == unordered);
    }
    CHECK(bigger.prime_factorize(1031 * 1031) ==
          std::vector<std::pair<long long, long long>>{{1031,2}});
    std::mt19937_64 rng(20261216);
    for (int i = 0; i < 2000; ++i) check_small(1 + rng() % 1000000000, table);
    for (int i = 0; i < 500; ++i) {
        U a = 1 + rng() % 4000000000ULL, b = 1 + rng() % 4000000000ULL;
        std::map<U, int> expected;
        for (auto [p, e] : trial(a)) expected[p] += e;
        for (auto [p, e] : trial(b)) expected[p] += e;
        check_large(a * b, Powers(expected.begin(), expected.end()));
    }
#if defined(__SIZEOF_INT128__)
    // 4n に近い値の積でも結果が 2n 未満で、R = 2^64 を掛け戻すと通常の積になる。
    for (int i = 0; i < 10000; ++i) {
        const U limit = (U(1) << 60) - 1;
        const U n = i == 0 ? limit : (rng() & limit) | 3;
        const U a = i == 0 ? 4 * n - 1 : rng() % (4 * n);
        const U b = i == 0 ? 4 * n - 1 : rng() % (4 * n);
        factorization_detail::LazyMontgomery m(n);
        const U x = a % (2 * n), y = b % (2 * n);
        CHECK(m.sum(x, y) < 4 * n && m.sum(x, y) % n == (x + y) % n);
        CHECK(m.diff(x, y) < 4 * n && m.diff(x, y) % n == (x + 2 * n - y) % n);
        const U c = m.mul(a, b);
        CHECK(c < 2 * n && m.norm(c) == c % n);
        CHECK(__uint128_t(c) * m.one % n == __uint128_t(a) * b % n);
    }
    for (int i = 0; i < 50000; ++i) {
        const U n = rng() | 3, a = rng() % n, b = rng() % n;
        factorization_detail::Montgomery m(n);
        CHECK(m.sum(a, b) == (__uint128_t(a) + b) % n);
        CHECK(m.diff(a, b) == (__uint128_t(a) + n - b) % n);
        CHECK(m.mul(m.mul(a, m.r2), b) == __uint128_t(a) * b % n);
    }
#endif
    std::cout << "Factorization and divisor tests passed\n";
}
