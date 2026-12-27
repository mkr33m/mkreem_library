#include "../Algorithm/Array.hpp"
#include "../Algorithm/Permutation.hpp"
#include "../DataStructure/FenwickTree.hpp"
#include "../DataStructure/Imos.hpp"
#include "../DataStructure/PrefixSum.hpp"
#include "../DataStructure/RangeMap.hpp"
#include <climits>
#include <cstdlib>
#include <random>
#include <string>

using I = long long;
static std::mt19937 rng(172939);
static int pick(int n) { return int(rng() % n); }
static void check(bool ok) { if (!ok) std::abort(); }

static void sums(int n) {
    std::vector<I> a(n);
    for (auto& x : a) x = pick(8);
    PrefixSum s(a);
    PrefixXor xs(a);
    WeightedPrefixSum<I> w(a);
    for (I x = -1; x <= s.total() + 1; ++x) {
        int i = 0;
        I sum = 0;
        while (i < n && (sum += a[i]) < x) ++i;
        check(s.prefix_lower_bound(x) == i);
    }
    check(s.sum_clipped(LLONG_MIN, LLONG_MAX) == s.total());
    for (int l = 0; l <= n; ++l) {
        I x = 0, y = 0, z = 0;
        for (int r = l; r <= n; ++r) {
            check(s.sum(l, r) == x && xs.prod(l, r) == z);
            check(w.weighted_sum(l, r, 5, -2) == y);
            if (r < n) {
                x += a[r];
                y += a[r] * (5 - 2 * (r - l));
                z ^= a[r];
            }
        }
    }
    Imos<I> im(n);
    RangeAddFenwick<I> bit(n);
    std::vector<I> base(n);
    for (int step = 0; step < 250; ++step) {
        int l = n ? pick(10 * n) - 5 * n : 0;
        int r = l + pick(n * 7 + 1);
        I x = pick(13) - 6;
        I sum = 0, current = 0;
        for (int i = l; i < r; ++i) {
            int j = (i % n + n) % n;
            sum += a[j];
            current += base[j];
        }
        check(s.sum_periodic(l, r) == sum && bit.sum_periodic(l, r) == current);
        if (step % 3 == 0) {
            im.add_periodic(l, r, x);
            bit.add_periodic(l, r, x);
            for (int i = l; i < r; ++i) base[(i % n + n) % n] += x;
        } else {
            int b = std::clamp(l, 0, n), e = std::clamp(r, 0, n);
            I d = step % 3 == 1 ? 0 : pick(9) - 4;
            if (!d) im.add_clipped(l, r, x);
            else im.add_arithmetic(b, e, x, d);
            for (int j = b; j < e; ++j) {
                I t = x + d * (j - b);
                bit.add(j, t);
                base[j] += t;
            }
        }
        check(im.build() == base);
        check(bit.all_sum() == std::accumulate(base.begin(), base.end(), I{}));
    }
    im.clear();
    check(im.build() == std::vector<I>(n));
}

static void colors(int n) {
    std::vector<int> a(n);
    for (int& x : a) x = pick(7);
    RangeMap<int, int> rm(a);
    for (int q = 0; q < 500; ++q) {
        int l = pick(n + 1), r = pick(n + 1), c = pick(7);
        if (l > r) std::swap(l, r);
        int expected = int(std::count_if(a.begin() + l, a.begin() + r, [c](int x) { return x != c; }));
        int last = l, called = 0;
        int k = rm.assign(l, r, c, [&](int b, int e, int old) {
            check(old != c && last <= b && b < e && e <= r);
            for (int j = b; j < e; ++j) check(a[j] == old);
            last = e;
            called += e - b;
        });
        check(k == expected && called == k);
        std::fill(a.begin() + l, a.begin() + r, c);
        for (int color = 0; color <= 7; ++color)
            check(rm.count(color) == std::count(a.begin(), a.end(), color));
        int pos = 0;
        std::size_t intervals = 0;
        rm.for_each([&](int b, int e, int color) {
            ++intervals;
            check(pos == b && b < e && e <= n && (b == 0 || a[b - 1] != color));
            for (int i = b; i < e; ++i) {
                auto t = rm.interval(i);
                check(t.l == b && t.r == e && t.color == color && rm.get(i) == a[i]);
            }
            pos = e;
        });
        check(intervals == rm.interval_count() && pos == n);
    }
}

static void permutations(int n) {
    std::vector<int> id(n);
    std::iota(id.begin(), id.end(), 0);
    for (int q = 0; q < 100; ++q) {
        auto p = id, t = id;
        std::shuffle(p.begin(), p.end(), rng);
        std::shuffle(t.begin(), t.end(), rng);
        auto inv = inverse_permutation(p);
        check(compose_permutations(p, inv) == id);
        check(permutation_power(p, -1) == inv);
        check(permutation_power(p, 0) == id);
        check(compose_permutations(permutation_power(p, LLONG_MIN),
            permutation_power(p, LLONG_MAX)) == inv);
        auto after = id;
        I steps = pick(30);
        for (int i = 0; i < steps; ++i) after = apply_permutation(after, p);
        check(after == permutation_power(p, steps));
        int swaps = 0;
        auto copy = p;
        for (int i = 0; i < n; ++i) if (copy[i] != t[i]) {
            std::iter_swap(copy.begin() + i, std::find(copy.begin() + i, copy.end(), t[i]));
            ++swaps;
        }
        check(min_permutation_swaps(p, t) == swaps);
        int count = 0;
        for (const auto& c : permutation_cycles(p)) {
            count += int(c.size());
            for (std::size_t j = 0; j < c.size(); ++j) check(p[c[j]] == c[(j+1) % c.size()]);
        }
        check(count == n);
        std::vector<int> a(n);
        for (auto& x : a) x = pick(4);
        auto [keys, groups] = occurrence_positions(a);
        count = 0;
        for (std::size_t j = 0; j < keys.size(); ++j) {
            check(std::is_sorted(groups[j].begin(), groups[j].end()));
            for (int i : groups[j]) { check(a[i] == keys[j]); ++count; }
        }
        check(count == n);
        check(concatenate(split_at(a, {0, n / 2, n, n})) == a);
        auto b = apply_permutation(a, sort_indices(a));
        check(std::is_sorted(b.begin(), b.end()));
        auto order = stable_sort_indices(a);
        auto indices = id;
        check(inverse_permutation(order) == stable_ranks(a));
        reorder_by(order, a, indices);
        check(a == b && indices == order);
        for (int i = 1; i < n; ++i) if (a[i] == a[i-1]) check(indices[i] > indices[i-1]);
    }
}

int main() {
    PrefixSum bits(std::vector<bool>{true, false, true});
    check(bits.total() == 2);
    WeightedPrefixSum<> empty;
    check(empty.weighted_sum(0, 0) == 0);
    empty.build(std::vector<int>{3, 2, 1});
    check(empty.weighted_sum(0, 3) == 10);
    empty.build(std::vector<int>{});
    check(empty.weighted_sum(0, 0) == 0);
    for (int n = 0; n <= 42; ++n) {
        sums(n);
        colors(n);
        permutations(n);
    }
    std::vector<std::string> grid{"abc", "def"};
    check(transpose(grid) == std::vector<std::string>{"ad", "be", "cf"});
    check(!is_permutation_0based({1, 1}) && !is_permutation_0based({-1}));
    RangeMap<int> huge(LLONG_MAX, 2);
    check(huge.assign(1, LLONG_MAX, 5) == LLONG_MAX - 1);
    check(huge.assign(0, 1, 5) == 1 && huge.interval_count() == 1 && huge.count(5) == LLONG_MAX);
    PrefixSum<__int128> s(std::vector<int>{1});
    check(s.sum_periodic(LLONG_MIN, LLONG_MAX) == __int128(LLONG_MAX) - LLONG_MIN);
    Imos<I> im(4);
    im.add_arithmetic(3, 4, LLONG_MIN, LLONG_MAX);
    check(im.build()[3] == LLONG_MIN);
    RangeAddFenwick<I> bit(1);
    bit.add_periodic(LLONG_MIN, -1, 1);
    check(bit.get(0) == LLONG_MAX);
}
