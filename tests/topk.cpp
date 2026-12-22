#include "../DataStructure/TopkSumStructure.hpp"
#include <algorithm>
#include <climits>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <numeric>
#include <random>
#include <type_traits>
#include <vector>

namespace {
using V = std::vector<int>;

void check_at(int line, bool ok) {
    if (!ok) {
        std::cerr << "TopkSumStructure regression failed at line " << line << '\n';
        std::abort();
    }
}

#define check(...) check_at(__LINE__, (__VA_ARGS__))

template <class S>
void check_selected(const S& s, const V& sorted, int k) {
    int n = int(sorted.size()), m = std::min(k, n);
    check(int(s.size()) == n && s.empty() == sorted.empty());
    check(s.get_k() == k && s.full() == (n >= k));
    check(int(s.selected_size()) == m);
    check(s.sum() == std::accumulate(sorted.begin(), sorted.begin() + m, 0LL));
    if (m) check(s.kth() == sorted[m - 1]);
}

template <class S, class Compare>
void check_dynamic(const S& s, V a, int k, Compare comp) {
    std::sort(a.begin(), a.end(), comp);
    check_selected(s, a, k);
    int n = int(a.size()), m = std::min(k, n);
    check(int(s.rest_size()) == n - m);
    check(a.size() <= s.storage_size() && s.storage_size() <= 2 * a.size() + 64);
    check(s.sum_rest() == std::accumulate(a.begin() + m, a.end(), 0LL));
    check(s.sum_all() == std::accumulate(a.begin(), a.end(), 0LL));
    if (m < n) check(s.next() == a[m]);
    for (int x : {INT_MIN, -1, 0, 1, INT_MAX})
        check(s.would_select(x) == (n < k || (m && comp(x, a[m - 1]))));
    if (m) check(s.would_select(a[m - 1]) == (n < k));
}

void check_median(const MedianSum<int, long long>& s, V a) {
    check(int(s.size()) == int(a.size()) && s.empty() == a.empty());
    long long expected = 0;
    if (!a.empty()) {
        std::sort(a.begin(), a.end());
        long long med = a[(a.size() - 1) / 2];
        check(s.median() == med && s.upper_median() == a[a.size() / 2]);
        for (int x : a) expected += std::abs(med - x);
    }
    check(s.abs_sum() == expected);
}

int random_value(std::mt19937& rng) {
    int x = int(rng() % 19) - 9;
    if (x == -9) return INT_MIN;
    if (x == 9) return INT_MAX;
    return x;
}

template <class S, class Compare>
void random_updates(Compare comp) {
    std::mt19937 rng(4271);
    V a{INT_MAX, INT_MIN, INT_MIN, INT_MAX, 0, 0};
    int k = 3;
    S s(a, k);
    MedianSum<int, long long> med(a);
    s.reserve(100);
    check_dynamic(s, a, k, comp);
    check_median(med, a);
    for (int step = 0; step < 20000; ++step) {
        int op = int(rng() % 12), x = random_value(rng);
        if (step % 1000 == 0) {
            s.clear();
            med.clear();
            a.clear();
            check(!s.try_erase(x) && !med.try_erase(x));
        } else if (step % 379 == 0) {
            a.resize(rng() % 75);
            for (int& v : a) v = random_value(rng);
            s.build(a);
            med = MedianSum<int, long long>(a);
        } else if (step % 113 == 0) {
            s.compact();
            check(s.storage_size() == a.size());
        } else if (op < 3 || a.empty()) {
            s.insert(x);
            med.insert(x);
            a.push_back(x);
        } else if (op < 5) {
            int i = int(rng() % a.size());
            s.erase(a[i]);
            med.erase(a[i]);
            a.erase(a.begin() + i);
        } else if (op < 7) {
            auto it = std::find(a.begin(), a.end(), x);
            check(s.try_erase(x) == (it != a.end()));
            check(med.try_erase(x) == (it != a.end()));
            if (it != a.end()) a.erase(it);
        } else if (op < 10) {
            int& old = a[rng() % a.size()];
            s.replace(old, x);
            med.replace(old, x);
            old = x;
        } else {
            int next_k = int(rng() % (a.size() + 5));
            if (op == 10) s.set_k(next_k);
            else s.add_k(next_k - k);
            k = next_k;
        }
        check_dynamic(s, a, k, comp);
        check_median(med, a);
    }
}

template <class S, class Compare>
void insertion_only(Compare comp) {
    std::mt19937 rng(1832);
    for (int k : {0, 1, 2, 17, 99, 100, 101}) {
        S s(k);
        V a;
        check_selected(s, a, k);
        for (int i = 0; i < 100; ++i) {
            int x = random_value(rng);
            s.insert(x);
            a.push_back(x);
            V sorted = a;
            std::sort(sorted.begin(), sorted.end(), comp);
            check_selected(s, sorted, k);
            S bulk(a, k);
            check_selected(bulk, sorted, k);
            bulk.insert(x);
            sorted.insert(std::lower_bound(sorted.begin(), sorted.end(), x, comp), x);
            check_selected(bulk, sorted, k);
        }
        s.clear();
        check_selected(s, {}, k);
        s.insert(-5);
        check_selected(s, {-5}, k);
    }
}

void pending_deletions() {
    // k の変更で削除済みの値が左右それぞれの先頭に露出する。
    MinTopkSum<int> s(3);
    for (int x : {1, 2, 3}) s.insert(x);
    s.erase(2);
    s.set_k(1);
    check_dynamic(s, {1, 3}, 1, std::less<int>());
    s.set_k(0);
    s.insert(2);
    s.erase(2);
    s.set_k(1);
    check_dynamic(s, {1, 3}, 1, std::less<int>());

    s.build({1, 2, 2, 3});
    s.erase(3);
    check(!s.try_erase(3));
    s.erase(2);
    check(s.try_erase(2));
    check(!s.try_erase(2));
    check_dynamic(s, {1}, 1, std::less<int>());

    // 境界から遠い値だけを連続して削除し、重複も含めて検査する。
    for (int sign : {-1, 1}) {
        V a(65);
        for (int i = 0; i < 65; ++i) a[i] = sign * (i / 3);
        s.set_k(32);
        s.build(a);
        for (int i = 0; i < 10000; ++i) {
            int x = sign * ((i + 65) / 3);
            s.erase(a[i % 65]);
            check(s.storage_size() <= 2 * (a.size() - 1) + 64);
            s.insert(x);
            check(s.storage_size() <= 2 * a.size() + 64);
            a[i % 65] = x;
            if (i % 257 == 0) check_dynamic(s, a, 32, std::less<int>());
        }
        s.compact();
        check(s.storage_size() == a.size());
        for (int k : {32, 0, 66, 1, 65}) {
            s.set_k(k);
            check_dynamic(s, a, k, std::less<int>());
        }
        for (int x : a) s.erase(x);
        check_dynamic(s, {}, 65, std::less<int>());
    }
}

struct OddFirst {
    bool operator()(int x, int y) const {
        if ((x % 2 != 0) != (y % 2 != 0)) return x % 2 != 0;
        return x < y;
    }
};

struct EvenFirst {
    bool operator()(int x, int y) const { return OddFirst()(y, x); }
};

void compaction_cases() {
    // 同じバケットに入る別々の値を生成し、衝突時のソートも通す。
    using U = unsigned long long;
    std::vector<U> keys;
    for (U x = 0; keys.size() < 256; ++x)
        if ((x * 0x9e3779b97f4a7c15ULL) >> 56 == 0) keys.push_back(x);
    MinTopkSum<U> s(keys, 256);
    for (int i = 0; i < 128; ++i) s.erase(keys[i]);
    s.compact();
    check(s.storage_size() == 128);
    check(s.sum() == std::accumulate(keys.begin() + 128, keys.end(), 0ULL));
    for (int i = 0; i < 256; ++i) check(s.contains(keys[i]) == (i >= 128));

    MinTopkSum<int> d({1, 2, 2, 2, 3}, 3);
    check(d.count(2) == 3);
    d.erase(1);
    d.replace(3, 2);
    check(!d.contains(1) && d.count(2) == 4 && d.count(3) == 0);
    d.compact();
    check(d.count(2) == 4 && d.storage_size() == 4);

    MinTopkSum<int> lo(1);
    lo.insert(INT_MAX);
    lo.insert(1);
    check(lo.sum() == 1 && lo.sum_rest() == INT_MAX);
    MaxTopkSum<int> hi(1);
    hi.insert(INT_MIN);
    hi.insert(-1);
    check(hi.sum() == -1 && hi.sum_rest() == INT_MIN);
}

void different_widths() {
    // 求める和だけは int に収まる。要素型への整数昇格で符号付きの和を作らない。
    MinTopkSum<long long, int> a(1);
    a.insert(1);
    a.insert(LLONG_MAX);
    check(a.sum() == 1);
    a.set_k(0);
    a.replace(LLONG_MAX, LLONG_MIN);
    a.erase(LLONG_MIN);
    check(a.sum_all() == 1);
    StaticMinTopkSum<long long, int> b(2);
    b.insert(-LLONG_MAX);
    b.insert(LLONG_MAX);
    check(b.sum() == 0);
    MedianSum<long long, int> c({LLONG_MAX});
    check(c.median() == LLONG_MAX && c.abs_sum() == 0);
    MaxTopkSum<bool, int> bits({true, true, false}, 2);
    check(bits.kth() && !bits.next() && bits.sum() == 2);
    bits.erase(true);
    bits.insert(false);
    bits.compact();
    check(!bits.kth() && bits.sum() == 1);
}

void compatibility() {
    static_assert(std::is_same_v<MinTopkSum<int>, TopkSumStructure<int>>);
    static_assert(std::is_same_v<decltype(MaxTopkSum<int>(1).sum()), int>);
    static_assert(std::is_same_v<decltype(MinTopkSum<int, long long>(0).sum()), long long>);
    TopkSumStructure<int, OddFirst, EvenFirst> s(3);
    for (int x : {0, 1, 0, 5, -3, -2, 5}) s.insert(x);
    s.erase(1);
    s.replace(0, -7);
    check_dynamic(s, {0, -7, 5, -3, -2, 5}, 3, OddFirst());
    s.set_k(5);
    check_dynamic(s, {0, -7, 5, -3, -2, 5}, 5, OddFirst());

    MedianSum<int, long long> med;
    check_median(med, {});
    med.insert(INT_MAX);
    med.insert(INT_MIN);
    check_median(med, {INT_MIN, INT_MAX});
}
} // namespace

int main() {
    compatibility();
    compaction_cases();
    different_widths();
    pending_deletions();
    random_updates<MinTopkSum<int, long long>>(std::less<int>());
    random_updates<MaxTopkSum<int, long long>>(std::greater<int>());
    insertion_only<StaticMinTopkSum<int, long long>>(std::less<int>());
    insertion_only<StaticMaxTopkSum<int, long long>>(std::greater<int>());
}
