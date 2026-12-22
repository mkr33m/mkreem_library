#include "../DataStructure/RangeSet.hpp"

#include <algorithm>
#include <array>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <optional>
#include <random>
#include <set>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

namespace {
void check_at(bool ok, const char* expr, int line) {
    if (!ok) {
        std::fprintf(stderr, "rangeset.cpp:%d: %s\n", line, expr);
        std::abort();
    }
}
#define CHECK(expr) check_at((expr), #expr, __LINE__)

constexpr int n = 24;
using Bits = std::array<bool, 2 * n>;
using Interval = std::pair<int, int>;
using Intervals = std::vector<Interval>;

Intervals runs(const Bits& a, int l = -n, int r = n, bool value = true) {
    Intervals result;
    for (int i = l; i < r; ) {
        int j = i + 1;
        while (j < r && a[j + n] == a[i + n]) ++j;
        if (a[i + n] == value) result.emplace_back(i, j);
        i = j;
    }
    return result;
}

template<class S>
void verify(const S& s, const Bits& a, int l, int r, int x) {
    auto expected = runs(a);
    CHECK(s.to_vector() == expected);
    CHECK(s.size() == int(expected.size()));
    CHECK(s.empty() == expected.empty());
    int longest = 0;
    std::optional<Interval> point, range;
    for (auto [u, v] : expected) {
        longest = std::max(longest, v - u);
        if (u <= x && x < v) point.emplace(u, v);
        if (u <= l && l < r && r <= v) range.emplace(u, v);
    }
    CHECK(s.max_length() == longest);
    CHECK(s.interval_count() == expected.size());
    CHECK(s.total_length() == s.sum_all() && s.contains(l, r) == s.covered(l, r));
    CHECK(s.mex() == s.kth_mex(0));
    if (!point) CHECK(s.covered_by(x) == Interval(-INT_MAX / 2, -INT_MAX / 2));
    CHECK(s.contains(x) == bool(point) && s.contained(x) == bool(point));
    CHECK(s.find_interval(x) == point && s.find_interval(l, r) == range);
    if (point) CHECK(s.covered_by(x) == *point);
    if (range) CHECK(s.covered_by(l, r) == *range);
    int cnt = int(std::count(a.begin() + (l + n), a.begin() + (r + n), true));
    CHECK(s.count(l, r) == cnt && s.intersects(l, r) == (cnt > 0));
    CHECK(s.covered(l, r) == (cnt == r - l));
    CHECK(s.intersection(l, r) == runs(a, l, r));
    CHECK(s.gaps(l, r) == runs(a, l, r, false));
    CHECK(s.complement(l, r).to_vector() == runs(a, l, r, false));

    int total = 0, rank = 0, missing = 0;
    std::optional<int> first, last, ge, gt, le, lt;
    for (int i = -n; i < n; ++i) {
        if (!a[i + n]) {
            if (i >= 0) CHECK(s.kth_mex(missing++) == i);
            continue;
        }
        CHECK(s.kth(total++) == i);
        rank += i < x;
        if (!first) first = i;
        last = i;
        if (i >= x && !ge) ge = i;
        if (i > x && !gt) gt = i;
        if (i <= x) le = i;
        if (i < x) lt = i;
    }
    CHECK(s.sum_all() == total && !s.kth(total) && s.rank(x) == rank);
    CHECK(s.kth_mex(missing) == n);
    CHECK(s.min() == first && s.max() == last);
    CHECK(s.next_ge(x) == ge && s.next_gt(x) == gt);
    CHECK(s.prev_le(x) == le && s.prev_lt(x) == lt);
    CHECK(s.mex(x) == (point ? point->second : x));
    CHECK(s.prev_mex(x) == (point ? point->first - 1 : x));
}

template<class S>
void check_sets(const S& s, const Bits& a, std::mt19937& rng) {
    Bits uni{}, both{}, diff{}, sym{};
    std::vector<int> points;
    for (int i = 0; i < 2 * n; ++i) {
        bool b = rng() % 2;
        if (b) points.push_back(i - n);
        uni[i] = a[i] || b;
        both[i] = a[i] && b;
        diff[i] = a[i] && !b;
        sym[i] = a[i] != b;
    }
    S t;
    t.build_sorted(points);
    CHECK((s | t).to_vector() == runs(uni));
    CHECK((s & t).to_vector() == runs(both));
    CHECK((s - t).to_vector() == runs(diff));
    CHECK((s ^ t).to_vector() == runs(sym));
    S copy(s);
    copy |= t;
    verify(copy, uni, -n, n, 0);
    copy = s;
    copy &= t;
    verify(copy, both, -n, n, 0);
    copy = s;
    copy -= t;
    verify(copy, diff, -n, n, 0);
    copy = s;
    copy ^= t;
    verify(copy, sym, -n, n, 0);
    copy ^= copy;
    CHECK(copy.empty() && s.to_vector() == runs(a));
}

template<class S>
void randomized() {
    std::mt19937 rng(687591);
    S s;
    Bits a{};
    for (int step = 0; step < 4000; ++step) {
        auto endpoint = [&] { return int(rng() % (2 * n + 1)) - n; };
        int l = endpoint(), r = endpoint(), x = int(rng() % (2 * n)) - n;
        if (l > r) std::swap(l, r);
        auto from = a.begin() + (l + n), to = a.begin() + (r + n);
        int cnt = int(std::count(from, to, true));
        bool& b = a[x + n];
        switch (rng() % 6) {
        case 0:
            CHECK(s.insert(l, r) == r - l - cnt);
            std::fill(from, to, true);
            break;
        case 1:
            CHECK(s.erase(l, r) == cnt);
            std::fill(from, to, false);
            break;
        case 2:
            s.flip(l, r);
            for (int i = l; i < r; ++i) a[i + n] = !a[i + n];
            break;
        case 3: CHECK(s.insert(x) == !b); b = true; break;
        case 4: CHECK(s.erase(x) == b); b = false; break;
        case 5: CHECK(s.toggle(x) == !b); b = !b; break;
        }
        l = endpoint();
        r = endpoint();
        if (l > r) std::swap(l, r);
        verify(s, a, l, r, endpoint());
        if (step % 32 == 0) check_sets(s, a, rng);
    }
}

template<class S>
void regression() {
    S s;
    for (int i = 0; i < 128; ++i) {
        CHECK(s.insert(2 * i) == 1 && s.erase(2 * i) == 1);
        CHECK(s.empty() && s.size() == 0 && s.get_intervals().empty());
    }
    s.insert(0, 5);
    CHECK(s.erase(3, 5) == 2 && s.to_vector() == Intervals({{0, 3}}));
    CHECK(s.erase(0, 3) == 3 && s.empty());
    s.build(std::vector<int>{5, 1, 2, 1, -2, -1, 0});
    const Intervals expected{{-2, 3}, {5, 6}};
    CHECK(s.get_intervals() == std::set<Interval>(expected.begin(), expected.end()));
    s.build_sorted(std::vector<int>{-2, -1, 0, 1, 1, 2, 5});
    CHECK(s.to_vector() == expected);
    s.build_intervals(Intervals{{1, 3}, {5, 6}, {0, 2}, {-2, 0}, {4, 4}});
    S moved(std::move(s));
    CHECK(moved.to_vector() == expected);
    s = std::move(moved);
    CHECK(s.to_vector() == expected);
    s.clear();
    verify(s, Bits{}, 0, 0, 0);
}

template<class S, class T, class W>
void extremes(T lo, T hi, W width) {
    S s;
    static_assert(std::is_same_v<decltype(s.sum_all()), W>);
    CHECK(s.insert(lo, hi) == width && s.sum_all() == width);
    CHECK(s.rank(0) == width / 2 + 1 && s.count(lo, hi) == width);
    CHECK(s.max_length() == width && s.mex(lo) == hi && s.mex(hi) == hi);
    CHECK(!s.prev_mex(lo) && s.prev_mex(hi) == hi);
    CHECK(s.kth(0) == lo && s.kth(width - 1) == hi - 1 && !s.kth(width));
    CHECK(!s.kth(-1) && !s.kth(-2) && !s.kth_mex(-1));
    CHECK(s.kth_mex(0) == hi && !s.kth_mex(1));
    CHECK(!s.next_gt(hi) && !s.next_ge(hi) && !s.prev_lt(lo));
    CHECK(s.prev_le(hi) == hi - 1 && s.next_ge(lo) == lo);
    CHECK(!s.contains(hi) && !s.find_interval(hi) && s.erase(hi) == 0);
    try { s.insert(hi); CHECK(false); } catch (const std::out_of_range&) {}
    try { s.toggle(hi); CHECK(false); } catch (const std::out_of_range&) {}
    CHECK(s.erase(-1, 1) == 2 && s.sum_all() == width - 2);
    CHECK(s.max_length() == width / 2 && s.kth(width / 2) == 1);
    CHECK(s.kth_mex(0) == 0 && s.kth_mex(1) == hi && !s.kth_mex(2));
    s.flip(lo, hi);
    CHECK(s.sum_all() == 2 && s.covered(-1, 1));
    s.clear();
    CHECK(s.kth_mex(W(hi)) == hi && !s.kth_mex(W(hi) + 1));
    CHECK(s.insert(lo) == 1 && s.insert(hi - 1) == 1);
    CHECK(s.erase(lo, hi) == 2 && s.empty());
}

template<template<class> class Set>
void run() {
    regression<Set<int>>();
    randomized<Set<int>>();
    extremes<Set<int>>(INT_MIN, INT_MAX, 4294967295LL);
    extremes<Set<long long>>(LLONG_MIN, LLONG_MAX, ULLONG_MAX);
}
template <class T>
using Plain = RangeSet<T>;
} // namespace

int main() {
    run<Plain>();
    run<RangeSetOrderStatistic>();
}
