#include "../Math/quotient_range.hpp"
#include <algorithm>
#include <climits>
#include <cstdlib>
#include <iostream>
#include <random>
#include <type_traits>

namespace {
using I = long long;
using Interval = std::pair<I, I>;
using Block = std::tuple<I, I, I>;

void check(bool ok, int line) {
    if (!ok) {
        std::cerr << "quotient_table.cpp:" << line << '\n';
        std::abort();
    }
}
#define CHECK(...) check((__VA_ARGS__), __LINE__)

template <class E, class F>
bool throws(F f) {
    try {
        f();
    } catch (const E&) {
        return true;
    }
    return false;
}

// i を一つずつ増やして、区間・商・出現位置を独立に構築する。
void exhaustive(I n, std::vector<Block>& out) {
    std::vector<Block> blocks;
    std::vector<Interval> intervals(n + 2, {1, 1});
    std::vector<I> values;
    for (I i = 1; i <= n; ++i) {
        const I q = n / i;
        if (values.empty() || values.back() != q) {
            values.push_back(q);
            blocks.emplace_back(q, i, i);
            intervals[q].first = i;
        }
        std::get<2>(blocks.back()) = i;
        intervals[q].second = i + 1;
    }
    std::reverse(values.begin(), values.end());
    quotient_range(n, out);
    CHECK(out == blocks);
    CHECK(quotient_range(n) == blocks);
    CHECK(quotient_values(n) == values);
    const I count = static_cast<I>(values.size());
    CHECK(quotient_count(n) == count);
    QuotientTable qt(n);
    QuotientArray<I> dp(n, -1);
    CHECK(qt.size() == count && dp.size() == count);
    CHECK(throws<std::out_of_range>([&] { (void)qt[-1]; }));
    CHECK(throws<std::out_of_range>([&] { (void)kth_quotient(n, count); }));
    CHECK(throws<std::out_of_range>([&] { (void)qt.width(count); }));
    CHECK(throws<std::out_of_range>([&] { (void)dp[0]; }));
    CHECK(throws<std::out_of_range>([&] { (void)dp.at(n + 1); }));
    for (I pass = 0; pass < 2; ++pass) {
        if (pass) {
            qt.cache();
            qt.cache();
            dp.fill(-1);
        }
        for (I k = 0; k < count; ++k) {
            const I q = values[k];
            CHECK(qt[k] == q && kth_quotient(n, k) == q);
            CHECK(dp.table()[k] == q && dp[q] == -1);
            dp[q] = k;
            const auto& cdp = dp;
            CHECK(cdp.by_index(k) == k && cdp.at(q) == k);
            dp.by_index(k) = n;
            CHECK(cdp[q] == n);
            const auto [p, l, r] = blocks[k];
            CHECK(qt[count - 1 - k] == p && qt.width(k) == r - l + 1);
        }
        for (I q = -1; q <= n + 1; ++q) {
            const auto [l, r] = q < 0 ? Interval{1, 1} : intervals[q];
            const I lo = std::lower_bound(values.begin(), values.end(), q) - values.begin();
            const I hi = std::upper_bound(values.begin(), values.end(), q) - values.begin();
            CHECK(qt.lower_bound(q) == lo && qt.upper_bound(q) == hi);
            CHECK(qt.contains(q) == (l < r) && contains_quotient(n, q) == (l < r));
            CHECK(qt.index(q) == (l < r ? lo : -1));
            CHECK(quotient_index(n, q) == qt.index(q));
            CHECK(qt.interval(q) == Interval{l, r});
            CHECK(quotient_interval(n, q) == Interval{l, r});
            CHECK(qt.freq(q) == r - l);
        }
    }
}

template <class T>
void legacy(T n) {
    const auto blocks = quotient_range(n);
    static_assert(std::is_same_v<decltype(blocks), const std::vector<std::tuple<T, T, T>>>);
    I next = 1;
    for (auto [q, l, r] : blocks) {
        CHECK(static_cast<I>(l) == next && l <= r);
        CHECK(q == n / l && r == n / q);
        next = static_cast<I>(r) + 1;
    }
    CHECK(next == static_cast<I>(n) + 1);
}

// 64 bit 上限付近は列挙せず、区間両端と前後の商から極大性を判定する。
void large(I n, I q) {
    QuotientTable qt(n);
    const I i = n / q;
    const I j = static_cast<I>(n / (__int128_t(q) + 1));
    CHECK(qt.freq(q) == i - j && qt.contains(q) == (i > j));
    const I k = qt.index(q);
    CHECK(qt.lower_bound(q) == qt.size() - i || !i || i > q);
    CHECK(qt.upper_bound(q) - qt.lower_bound(q) == (i > j));
    if (i == j) {
        CHECK(k == -1 && qt.interval(q) == Interval{1, 1});
        return;
    }
    CHECK(k == qt.lower_bound(q) && qt[k] == q);
    CHECK(qt.width(qt.size() - 1 - k) == i - j);
    if (i == LLONG_MAX) {
        CHECK(throws<std::overflow_error>([&] { (void)qt.interval(q); }));
    } else {
        CHECK(qt.interval(q) == Interval{j + 1, i + 1});
    }
    if (k > 0) CHECK(qt[k - 1] == n / (i + 1));
    if (k + 1 < qt.size()) CHECK(qt[k + 1] == n / j);
}
} // namespace

int main() {
    std::vector<Block> out;
    for (I n = 0; n <= 1024; ++n) exhaustive(n, out);
    const auto capacity = out.capacity();
    quotient_range(-1LL, out);
    CHECK(out.empty() && out.capacity() == capacity);
    CHECK(quotient_range(LLONG_MIN).empty());
    legacy<signed char>(SCHAR_MAX);
    legacy<unsigned char>(UCHAR_MAX);
    legacy<short>(SHRT_MAX);
    legacy<unsigned short>(USHRT_MAX);
    legacy<int>(INT_MAX);
    legacy<unsigned>(UINT_MAX);
    legacy<unsigned long long>(1000001);
    legacy<__int128_t>(50000);
    legacy<__uint128_t>(50001);
    CHECK(throws<std::length_error>([] { (void)quotient_range(~__uint128_t(0)); }));
    QuotientArray<bool> flags(10);
    flags[5] = true;
    CHECK(flags[5] && !flags[3]);
    CHECK(throws<std::out_of_range>([&] { flags[4] = true; }));
    QuotientTable max_table(LLONG_MAX);
    CHECK(max_table.size() == 6074000998LL);
    CHECK(max_table.lower_bound(LLONG_MIN) == 0);
    CHECK(max_table.upper_bound(LLONG_MIN) == 0);
    CHECK(max_table.upper_bound(LLONG_MAX) == max_table.size());
    CHECK(max_table.index(LLONG_MIN) == -1);
    for (I n : {LLONG_MAX, LLONG_MAX - 1, 3037000499LL * 3037000499LL,
                3037000499LL * 3037000500LL - 1, 3037000499LL * 3037000500LL}) {
        for (I q : {1LL, 2LL, 3037000498LL, 3037000499LL, 3037000500LL,
                    n / 2, n - 1, n, LLONG_MAX}) large(n, q);
    }
    std::mt19937_64 rng(20261222);
    for (int t = 0; t < 10000; ++t) {
        const I n = 1 + rng() % LLONG_MAX;
        large(n, 1 + rng() % n);
        large(n, 1 + rng() % 4000000000LL);
        large(n, n / (1 + rng() % n));
    }
}
