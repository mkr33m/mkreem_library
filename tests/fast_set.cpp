#include "../DataStructure/FastSet.hpp"

#include <climits>
#include <cstdio>
#include <cstdlib>
#include <iterator>
#include <optional>
#include <random>
#include <set>
#include <stdexcept>
#include <utility>
#include <vector>

namespace {
#define CHECK(expr) do { if (!(expr)) { \
    std::fprintf(stderr, "fast_set.cpp:%d: %s\n", __LINE__, #expr); std::abort(); \
} } while (false)

void check(const FastSet& s, const std::set<int>& ref, int x) {
    CHECK(s.size() == int(ref.size()));
    CHECK(s.empty() == ref.empty());
    CHECK(s.contains(x) == (ref.count(x) != 0));
    auto ge = ref.lower_bound(x), gt = ref.upper_bound(x);
    std::optional<int> next, prev;
    if (ge != ref.end()) next = *ge;
    if (gt != ref.begin()) prev = *std::prev(gt);
    CHECK(s.next_ge(x) == next);
    CHECK(s.prev_le(x) == prev);
}

void exhaustive() {
    for (int n = 0; n <= 10; ++n) {
        for (int mask = 0; mask < (1 << n); ++mask) {
            int calls = 0;
            FastSet s(n, [&](int i) {
                CHECK(i == calls++);
                return mask & (1 << i);
            });
            CHECK(calls == n && s.universe_size() == n);
            for (int x = -1; x <= n; ++x) {
                int ge = -1, le = -1;
                for (int i = 0; i < n; ++i) {
                    if (!(mask & (1 << i))) continue;
                    if (i >= x && ge < 0) ge = i;
                    if (i <= x) le = i;
                }
                CHECK(s.next_ge(x).value_or(-1) == ge);
                CHECK(s.prev_le(x).value_or(-1) == le);
            }
        }
    }
}

void boundaries(int n) {
    FastSet s(n);
    std::set<int> ref;
    std::vector<int> points{INT_MIN, -1, 0, 1, n - 1, n, INT_MAX};
    for (int b : {64, 4096, 262144, 16777216}) {
        for (int dx = -2; dx <= 2; ++dx) points.push_back(b + dx);
    }
    for (int x : points) {
        check(s, ref, x);
        CHECK(s.insert(x) == (0 <= x && x < n && ref.insert(x).second));
        CHECK(!s.insert(x));
        for (int y : points) check(s, ref, y);
    }
    FastSet built(n, [&](int i) { return ref.count(i) != 0; });
    for (int x : points) check(built, ref, x);
    for (int x : points) {
        CHECK(s.erase(x) == (ref.erase(x) != 0));
        CHECK(!s.erase(x));
        for (int y : points) check(s, ref, y);
    }
    CHECK(s.empty());
    built.clear();
    CHECK(built.universe_size() == n && built.empty());
    for (int x : points) check(built, ref, x);
    if (n > 0) {
        CHECK(built.insert(n - 1));
        CHECK(built.next_ge(INT_MIN) == n - 1 && built.prev_le(INT_MAX) == n - 1);
        CHECK(built.erase(n - 1));
    }
}

void random_updates(int n, std::mt19937& rng) {
    FastSet s(n, [](int) { return true; });
    std::vector<bool> present(n, true);
    int size = n;
    auto scan = [&](const FastSet& values, int x) {
        int ge = x, le = x;
        while (ge < n && !present[ge]) ++ge;
        while (le >= 0 && !present[le]) --le;
        CHECK(values.next_ge(x).value_or(n) == ge);
        CHECK(values.prev_le(x).value_or(-1) == le);
        CHECK(values.contains(x) == present[x]);
        CHECK(values.size() == size && values.empty() == (size == 0));
    };
    for (int step = 0; step < 20000; ++step) {
        if (step == 10000) {
            s.clear();
            present.assign(n, false);
            size = 0;
        }
        int x = int(rng() % n);
        bool add = rng() % 2;
        CHECK((add ? s.insert(x) : s.erase(x)) == (present[x] != add));
        size += int(add) - int(present[x]);
        present[x] = add;
        scan(s, x);
        scan(s, int(rng() % n));
    }
    FastSet copy = s;
    s.clear();
    FastSet moved = std::move(copy);
    CHECK(copy.universe_size() == 0 && !copy.insert(0));
    check(copy, {}, 0);
    s = std::move(moved);
    CHECK(moved.universe_size() == 0);
    check(moved, {}, 0);
    copy = s;
    for (int i = 0; i < n; ++i) scan(copy, i);
}
} // namespace

int main() {
    check(FastSet(), {}, 0);
    try {
        FastSet invalid(-1);
        CHECK(false);
    } catch (const std::length_error&) {}
    exhaustive();
    std::mt19937 rng(20261226);
    boundaries(0);
    for (int n : {1, 2, 63, 64, 65, 127, 128, 129, 4095, 4096, 4097, 8193, 65537}) {
        boundaries(n);
        random_updates(n, rng);
    }
    for (int n : {262143, 262144, 262145, 16777217}) boundaries(n);
}
