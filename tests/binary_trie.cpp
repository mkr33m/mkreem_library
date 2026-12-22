#include "../DataStructure/BinaryTrie.hpp"
#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <optional>
#include <random>
#include <stdexcept>
#include <utility>
#include <vector>

namespace {
using namespace std;
using U = uint64_t;
#define CHECK(...) do { if (!(__VA_ARGS__)) { cerr << __LINE__ << '\n'; abort(); } } while (false)
mt19937_64 rng(0x6274726965ULL);

// 重複も別の頂点とした完全グラフで Prim 法を実行する。
template<class T>
__uint128_t prim(vector<T> a) {
    __uint128_t cost = 0;
    vector<U> dist(a.size(), UINT64_MAX);
    for (size_t i = 1; i < a.size(); ++i) {
        size_t next = i;
        for (size_t j = i; j < a.size(); ++j) {
            dist[j] = min(dist[j], U(a[j] ^ a[i - 1]));
            if (dist[j] < dist[next]) next = j;
        }
        cost += dist[next];
        swap(a[i], a[next]);
        swap(dist[i], dist[next]);
    }
    return cost;
}

template<class T, int B, bool P>
void compare(const BinaryTrie<T, B, P>& t, vector<T> a, T mask) {
    constexpr U limit = UINT64_MAX >> (64 - B);
    const int n = int(a.size());
    CHECK(t.size() == n && t.empty() == a.empty());
    for (T& x : a) x ^= mask;
    sort(a.begin(), a.end());
    CHECK(t.to_vector(mask) == a);
    vector<pair<T, int>> runs;
    for (T x : a) {
        if (runs.empty() || runs.back().first != x) runs.emplace_back(x, 0);
        ++runs.back().second;
    }
    CHECK(t.items(mask) == runs && t.distinct_size() == int(runs.size()));
    if (n) {
        CHECK(t.min(mask) == a.front() && t.max(mask) == a.back());
        CHECK(t.min_xor(mask) == a.front() && t.max_xor(mask) == a.back());
        CHECK(t.argmin_xor(mask) == T(a.front() ^ mask));
        CHECK(t.argmax_xor(mask) == T(a.back() ^ mask));
        int k = rng() % n;
        CHECK(t.kth_smallest(k, mask) == a[k]);
        CHECK(t.kth_largest(k, mask) == a[n - 1 - k]);
        int j = rng() % runs.size();
        CHECK(t.kth_distinct(j, mask) == runs[j].first);
        CHECK(t.count(T(runs[j].first ^ mask)) == runs[j].second);
    }
    T x = T(rng() & limit);
    CHECK(t.contains(x) == binary_search(a.begin(), a.end(), T(x ^ mask)));
    CHECK(t.count(x) == count(a.begin(), a.end(), T(x ^ mask)));
    auto at = [&](int i) -> optional<T> {
        if (0 <= i && i < n) return a[i];
        return nullopt;
    };
    auto bounds = [&](auto q) {
        int lo = 0, hi = 0, distinct = 0;
        for (T y : a) {
            lo += __int128(y) < __int128(q);
            hi += __int128(y) <= __int128(q);
        }
        for (auto r : runs) distinct += __int128(r.first) < __int128(q);
        CHECK(t.count_less(q, mask) == lo && t.count_less_equal(q, mask) == hi);
        CHECK(t.count_greater(q, mask) == n - hi && t.count_greater_equal(q, mask) == n - lo);
        CHECK(t.distinct_less(q, mask) == distinct);
        CHECK(t.lower_bound(q, mask) == at(lo) && t.upper_bound(q, mask) == at(hi));
        CHECK(t.prev(q, mask) == at(lo - 1) && t.floor(q, mask) == at(hi - 1));
        return lo;
    };
    bounds(-1);
    bounds(UINT64_MAX);
    CHECK(!t.contains(-1) && t.count(-1) == 0);
    if constexpr (B < 64) {
        bounds(limit + 1);
        CHECK(!t.contains(limit + 1) && t.count(limit + 1) == 0);
    }
    U l = x, r = n ? U(a[rng() % n]) : 0;
    if (l > r) swap(l, r);
    CHECK(t.count_range(l, r, mask) == bounds(r) - bounds(l));
    CHECK(t.count_range(-2, 0, mask) == 0);

    // 一括 XOR や検索マスクはどの 2 頂点間の重みも変えない。
    U low = limit, high = 0;
    long long less = 0, inside = 0;
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < i; ++j) {
            U w = U(a[i] ^ a[j]);
            low = min(low, w);
            high = max(high, w);
            less += w < r;
            inside += l <= w && w < r;
        }
    }
    if (n >= 2) CHECK(t.min_pair_xor() == T(low) && t.max_pair_xor() == T(high));
    CHECK(t.count_pairs_less(r) == less && t.count_pairs_range(l, r) == inside);
    CHECK(t.xor_mst_cost() == prim(a));

    // 欠番を昇順に並べたときの k 番目を、存在する値の分だけずらす。
    const U last = limit - min(limit, U(runs.size()));
    for (U k : {U(0), U(rng() & limit), last, UINT64_MAX}) {
        __uint128_t y = k;
        for (auto r0 : runs) y += U(r0.first) <= y;
        optional<T> want;
        if (y <= limit) want = T(y);
        CHECK(t.kth_missing(k, mask) == want);
        if (k == 0) CHECK(t.mex(mask) == U(y));
    }
}

template<class T, int B, bool P>
void random_updates() {
    BinaryTrie<T, B, P> t;
    vector<T> a;
    constexpr U limit = UINT64_MAX >> (64 - B);
    t.reserve(16);
    for (int i = 0; i < 4500; ++i) {
        T x = T(rng() & limit), mask = T(rng() & limit);
        if (!a.empty() && rng() % 2) x = a[rng() % a.size()];
        const int c = 1 + rng() % 4;
        const int old = int(count(a.begin(), a.end(), x));
        int op = a.size() > 64 ? 5 : int(rng() % 12);
        if (op < 3) {
            CHECK(t.insert(x, c) == old + c);
            a.insert(a.end(), c, x);
        } else if (op == 3) {
            CHECK(t.insert_unique(x) == (old == 0));
            if (!old) a.push_back(x);
        } else if (op <= 5) {
            int removed = op == 4 ? min(c, old) : old;
            CHECK((op == 4 ? t.erase(x, c) : t.erase_all(x)) == removed);
            while (removed--) a.erase(find(a.begin(), a.end(), x));
        } else if (op < 8) {
            t.xor_all(mask);
            for (T& y : a) y ^= mask;
        } else if (op < 11 && !a.empty()) {
            if (op != 8) mask = 0;
            sort(a.begin(), a.end(), [&](T y, T z) { return (y ^ mask) < (z ^ mask); });
            int k = op == 8 ? rng() % a.size() : op == 9 ? 0 : a.size() - 1;
            T got = op == 8 ? t.pop_kth(k, mask) : op == 9 ? t.pop_min() : t.pop_max();
            CHECK(got == T(a[k] ^ mask));
            a.erase(a.begin() + k);
        } else if (rng() % 2) {
            t.build(a);
        } else {
            sort(a.begin(), a.end());
            t.build_sorted(a);
        }
        compare(t, a, i % 3 ? T(rng() & limit) : T(0));
        if (i % 509 == 508) {
            t.clear();
            a.clear();
            compare(t, a, mask);
        }
    }
}
} // namespace

int main() {
    random_updates<int, 5, true>();
    random_updates<uint8_t, 8, false>();
    random_updates<U, 64, true>();

    BinaryTrie<int, 5, true> full;
    for (int i = 0; i < 32; ++i) full.insert(i, 2);
    CHECK(full.mex() == 32 && !full.kth_missing(0) && full.min_pair_xor() == 0);
    for (int i = 0; i < 32; ++i) {
        CHECK(full.erase(i) == 1 && full.mex() == 32);
        CHECK(full.erase(i) == 1 && full.mex(31) == uint64_t(31 - i));
        CHECK(full.kth_missing(0, 31) == 31 - i && !full.kth_missing(1, 31));
        full.insert(i, 2);
    }

    // 深さ 64 の鎖、最上位ビットの分岐、同じ節点の繰り返し削除・再利用。
    std::vector<U> a{0, UINT64_MAX};
    for (int i = 0; i < 64; ++i) a.push_back(U(1) << i);
    BinaryTrie<U, 64, true> deep(a);
    auto copy = deep;
    const auto bytes = deep.memory_bytes();
    for (U x : a) {
        CHECK(deep.erase(x) == 1 && !deep.contains(x));
        CHECK(deep.insert_unique(x));
        CHECK(deep.memory_bytes() == bytes);
        compare(deep, a, x);
    }
    deep.clear();
    compare(copy, a, UINT64_MAX);
    deep.insert(0);
    deep.insert(UINT64_MAX);
    CHECK(deep.min_pair_xor() == UINT64_MAX);
    CHECK(deep.max_pair_xor() == UINT64_MAX && deep.xor_mst_cost() == UINT64_MAX);
    CHECK(deep.count_pairs_less(UINT64_MAX) == 0);
    CHECK(deep.count_pairs_range(UINT64_MAX, __uint128_t(1) << 64) == 1);
    CHECK(copy.xor_mst_cost() > UINT64_MAX);
    CHECK(deep.count_range(-1, __uint128_t(1) << 64) == 2);
    CHECK(!deep.contains(-1) && !deep.contains(__uint128_t(1) << 64));
    CHECK(deep.count_range(UINT64_MAX, 0) == 0);
    BinaryTrie<> large;
    CHECK(large.insert(7, INT32_MAX - 1) == INT32_MAX - 1);
    CHECK(large.insert(2) == 1 && large.kth_smallest(INT32_MAX - 1) == 7);
    const long long same = 1LL * (INT32_MAX - 1) * (INT32_MAX - 2) / 2;
    CHECK(large.count_pairs_less(1) == same && large.count_pairs_range(-1, 6) == same + INT32_MAX - 1);
    CHECK(large.min_pair_xor() == 0 && large.max_pair_xor() == 5 && large.xor_mst_cost() == 5);
    CHECK(!large.insert_unique(2));
    try {
        large.insert(3);
        CHECK(false);
    } catch (const std::length_error&) {
        CHECK(large.size() == INT32_MAX && !large.contains(3));
    }
    CHECK(large.count_less(1ULL << 32) == INT32_MAX && large.erase_all(7) == INT32_MAX - 1);
}
