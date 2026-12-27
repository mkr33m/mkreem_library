#include "../Algorithm/OccurrenceIndex.hpp"
#include <algorithm>
#include <array>
#include <climits>
#include <cstdlib>
#include <random>
#include <string>
#include <vector>

static void check(bool ok) { if (!ok) std::abort(); }
static std::mt19937 rng(2481028);
static int pick(int n) { return int(rng() % n); }

template<class Sequence>
static void verify(const Sequence& a, const typename Sequence::value_type& x) {
    const OccurrenceIndex idx(a);
    const int n = int(a.size());
    check(idx.size() == n && idx.empty() == a.empty());
    std::vector<int> hits;
    for (int i = 0; i < n; ++i)
        if (!(x < a[i]) && !(a[i] < x)) hits.push_back(i);
    const auto pos = idx.positions(x);
    const int m = int(hits.size());
    check(idx.count(x) == m && int(pos.size()) == m && pos.empty() == hits.empty());
    check(idx.contains(x) == (m != 0));
    check(idx.rank(INT_MIN, x) == 0 && pos.rank(INT_MIN) == 0);
    check(idx.rank(INT_MAX, x) == m && pos.rank(INT_MAX) == m);
    check(std::equal(pos.begin(), pos.end(), hits.begin(), hits.end()));
    for (int k = 0; k < m; ++k)
        check(pos[k] == hits[k] && idx.kth(x, k) == hits[k] && pos.kth(k) == hits[k]);
    for (int k : {INT_MIN, -1, m, INT_MAX})
        check(idx.kth(x, k) == -1 && pos.kth(k) == -1);

    auto neighbors = [&](int i) {
        int before = -1, after = -1;
        for (int j : hits) {
            if (j <= i) before = j;
            if (j >= i && after == -1) after = j;
        }
        check(idx.prev(i, x) == before && pos.prev(i) == before);
        check(idx.next(i, x) == after && pos.next(i) == after);
    };
    auto interval = [&](int l, int r) {
        int prefix = 0, count = 0;
        for (int j : hits) {
            if (j >= r) break;
            ++prefix;
            if (j < l) continue;
            if (n <= 20 || count == 0 || j + 1 == r)
                check(idx.kth(l, r, x, count) == j && pos.kth(l, r, count) == j);
            ++count;
        }
        check(idx.rank(r, x) == prefix && pos.rank(r) == prefix);
        check(idx.count(l, r, x) == count && pos.count(l, r) == count);
        check(idx.contains(l, r, x) == (count != 0));
        for (int k : {INT_MIN, -1, count, INT_MAX})
            check(idx.kth(l, r, x, k) == -1 && pos.kth(l, r, k) == -1);
    };
    for (int i : {INT_MIN, -1, 0, n - 1, n, INT_MAX}) neighbors(i);
    interval(0, n);
    if (n <= 20) {
        for (int l = 0; l <= n; ++l) {
            neighbors(l);
            for (int r = l; r <= n; ++r) interval(l, r);
        }
    } else {
        for (int i : {0, 1, 63, 64, 65, n - 1, n}) if (i <= n) {
            neighbors(i);
            interval(i, i);
            interval(0, i);
            interval(i, n);
        }
        for (int q = 0; q < 80; ++q) {
            int l = pick(n + 1), r = pick(n + 1);
            neighbors(l);
            if (l > r) std::swap(l, r);
            interval(l, r);
        }
    }
}

struct Key {
    int value, tag;
    bool operator<(const Key& other) const { return value < other.value; }
};

int main() {
    OccurrenceIndex<int> idx;
    check(idx.empty() && idx.next(0, 0) == -1 && idx.count(0, 0, 0) == 0);
    idx.build(std::vector<int>{1, 2, 1});
    const auto saved = idx;
    idx.build(std::vector<int>{INT_MAX, INT_MIN, INT_MAX, 0});
    check(!idx.contains(1) && idx.kth(INT_MAX, 1) == 2 && idx.count(INT_MIN) == 1);
    idx.build(std::vector<int>{});
    check(idx.empty() && idx.count(INT_MAX) == 0 && saved.kth(1, 1) == 2);

    verify(std::vector<int>{}, 0);
    verify(std::array<int, 1>{-1}, -1);
    verify(std::array<int, 5>{0, -1, 3, 0, 1}, 2);
    verify(std::vector<bool>{true, false, false, true}, false);
    verify(std::string("a\0b\0c", 5), '\0');
    std::string bytes;
    for (int i = 0; i < 256; ++i) bytes.push_back(char(i));
    for (char c : bytes) verify(bytes, c);
    verify(std::vector<unsigned char>{255, 1, 0, 255}, 255);
    verify(std::string(4096, 'x'), 'x');
    verify(std::vector<std::string>{"b", "a", "b", ""}, "b");
    verify(std::vector<Key>{{1, 1}, {0, 0}, {1, 2}}, Key{1, 3});
    verify(std::vector<long long>{LLONG_MIN + 2, LLONG_MIN, LLONG_MIN + 2}, LLONG_MAX);
    verify(std::vector<long long>{LLONG_MAX, LLONG_MAX - 1, LLONG_MAX}, LLONG_MAX);
    verify(std::vector<long long>{LLONG_MAX, -1, 0, LLONG_MIN, LLONG_MAX}, LLONG_MIN);
    verify(std::vector<unsigned long long>{ULLONG_MAX, ULLONG_MAX - 1}, 0);

    // 同じスロットに集中させ、探索上限から座標圧縮へ切り替わる場合も確認。
    std::vector<unsigned long long> collisions;
    for (unsigned long long x = 0; collisions.size() < 128; ++x) {
        auto z = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
        z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
        if ((z >> 56) == 255) collisions.push_back(x);
    }
    std::shuffle(collisions.begin(), collisions.end(), rng);
    verify(collisions, 0);
    for (auto x : collisions) verify(collisions, x);

    // 中頻度の値が均等に散る場合・1 区画に偏る場合と頻出値を混在させる。
    std::vector<int> mixed(20000, INT_MIN);
    for (int i = 0; i < 20000; ++i) {
        if (i < 300) mixed[i] = 1;
        else if (i % 101 == 0) mixed[i] = 2;
        else if (i >= 19936) mixed[i] = 3;
    }
    for (int x : {INT_MIN, 1, 2, 3, 4}) verify(mixed, x);

    for (int n = 0; n <= 20; ++n) {
        std::vector<int> a(n);
        for (int trial = 0; trial < 30; ++trial) {
            for (int& x : a) x = pick(7) - 3;
            for (int x = -4; x <= 4; ++x) verify(a, x);
        }
    }
    // 頻出値の閾値をまたぐ前後と、全 64 種が閾値にちょうど達する場合。
    for (int n : {4095, 4096, 4097}) {
        std::vector<int> periodic(n);
        for (int i = 0; i < n; ++i) periodic[i] = i % 64;
        for (int x : {0, 1, 32, 63}) verify(periodic, x);
    }
    for (int n : {63, 64, 65, 1023, 1024, 1025, 65537}) {
        verify(std::vector<int>(n, -5), -5);
        std::vector<int> a(n);
        for (int i = 0; i < n; ++i) a[i] = i % 17 == 0 ? 4 : -2;
        for (int x : {-2, 0, 4}) verify(a, x);
        for (int& x : a) x = pick(4);
        verify(a, 0);
        std::vector<unsigned long long> b(n);
        for (auto& x : b) x = pick(3) ? rng() : ULLONG_MAX;
        for (auto x : {0ULL, ULLONG_MAX, b[n / 2]}) verify(b, x);
        std::sort(b.begin(), b.end());
        verify(b, b.back());
    }
}
