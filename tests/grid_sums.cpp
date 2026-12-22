#include "../DataStructure/Imos2D.hpp"
#include "../DataStructure/PrefixSum2D.hpp"
#include "../String/Grid.hpp"

#include <algorithm>
#include <cassert>
#include <climits>
#include <random>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace {
using Sums = PrefixSum2D<long long>;

void check_inputs() {
    std::istringstream in("1 2 3 4 5 6000000000");
    const auto s = Sums::read(2, 3, in);
    assert(s.row_sum(1) == 6'000'000'009LL && s.column_sum(0) == 5);
    assert(s.sum(GridRect::from_corners(0, 1, 2, 3)) == 6'000'000'010LL);
    assert(s.sum(GridRect::from_1based(2, 1, 2, 2)) == 9);
    assert(s.sum(GridRect::from_size(0, 1, 1, 2)) == 5);
    const GridRect r{INT_MIN, 1, 1, INT_MAX};
    assert(s.sum(r.clipped(2, 3)) == 5);
    const std::vector<std::string> rows{"012", "345"};
    assert(Sums(rows, [](char c) { return c - '0'; }).total() == 15);
    const Grid<char> grid({"##.", "..#"});
    assert(Sums::count(grid, '#').row_sum(0) == 2);
}

void check_boundaries() {
    const Sums neg(1, 1, [](int, int) { return -1; });
    assert(neg.sum_periodic(LLONG_MIN, 0, 0, 1) == LLONG_MIN);
    // 各累積値と答えは int に収まるが、左端の上下の差は INT_MAX + 1。
    const PrefixSum2D<int> edge(std::vector<std::vector<int>>{{-INT_MAX, 0, 0}, {INT_MAX, 0, 0}, {0, 1, -2}});
    assert(edge.sum_clipped(1, 3, 3, 4) == 0);
    assert(edge.sum(1, 3, 2, 3) == -2);
    edge.for_each_window(2, 1, [](int i, int j, int x) {
        if (i == 1 && j == 2) assert(x == -2);
    });
    Imos2D<int> a(2, 3);
    a.add_clipped(LLONG_MIN, LLONG_MAX, LLONG_MIN, LLONG_MAX, 1'000'000'000);
    a.add_clipped(LLONG_MIN, -1, 0, 2);
    a.add_clipped(1, 2, 3, LLONG_MAX);
    const auto s = a.to_prefix<long long>();
    assert(s.total() == 6'000'000'000LL);
    assert(s.sum_clipped(-1, LLONG_MAX, 1, LLONG_MAX) == 4'000'000'000LL);
    assert(s.sum_clipped(LLONG_MIN, 0, LLONG_MIN, LLONG_MAX) == 0);
    a.add({0, 1, 0, 1});
    assert(a.build()[0][0] == 1'000'000'001 && s.total() == 6'000'000'000LL);
    a.clear();
    a.add_point(1, 2);
    assert(a.build_flat() == (std::vector<int>{0, 0, 0, 0, 0, 1}));
    a.add(0, 2, 1, 3);
    const auto once = a.to_prefix<int>([](int x) { return x == 1; });
    assert(once.total() == 3 && once.row_sum(1) == 1);

    const std::vector<std::string> rows{"#.#", "..#"};
    const auto marks = Sums::count(rows, '#');
    assert(marks.total() == 3 && marks.sum(0, 2, 1, 3) == 2);
    assert(marks.sum_periodic(-1'000'000'000, 1'000'000'000, 0, 3'000'000'000LL)
           == 3'000'000'000'000'000'000LL);
    assert(marks.sum_periodic(LLONG_MIN, LLONG_MIN + 2, LLONG_MAX - 3, LLONG_MAX) == 3);
    assert(marks.sum_periodic(LLONG_MIN, LLONG_MIN + 1, LLONG_MAX - 1, LLONG_MAX) == 1);
}

void check_random(int h, int w, std::mt19937& rng) {
    Imos2D<int> imos(h, w);
    std::vector<int> cells(h * w);
    auto coord = [&]() { return static_cast<int>(rng() % 17) - 5; };
    auto rect = [&]() {
        GridRect r{coord(), coord(), coord(), coord()};
        if (r.top > r.bottom) std::swap(r.top, r.bottom);
        if (r.left > r.right) std::swap(r.left, r.right);
        return r;
    };
    for (int k = 0; k < 40; ++k) {
        const int x = coord();
        if (h && w && k % 4 == 0) {
            const int i = rng() % h, j = rng() % w;
            imos.add_point(i, j, x);
            cells[i * w + j] += x;
            continue;
        }
        const auto r = rect();
        imos.add_clipped(r.top, r.bottom, r.left, r.right, x);
        for (int i = 0; i < h; ++i) {
            for (int j = 0; j < w; ++j) {
                if (r.top <= i && i < r.bottom && r.left <= j && j < r.right) cells[i * w + j] += x;
            }
        }
    }
    const auto sums = imos.to_prefix<long long>();
    assert(sums.height() == h && sums.width() == w);
    assert(imos.build_flat() == cells);
    int seen = 0;
    imos.for_each_cell([&](int i, int j, int x) {
        assert(i * w + j == seen && x == cells[seen]);
        ++seen;
    });
    assert(seen == h * w);
    assert(std::move(imos).build_flat() == cells);
    assert(imos.height() == 0 && imos.width() == 0 && imos.build().empty());

    auto naive = [&](int t, int b, int l, int r) {
        long long sum = 0;
        for (int i = std::max(0, t); i < std::min(h, b); ++i) {
            for (int j = std::max(0, l); j < std::min(w, r); ++j) sum += cells[i * w + j];
        }
        return sum;
    };
    assert(sums.total() == naive(0, h, 0, w));
    for (int a = 0; a <= h + 1; ++a) {
        for (int b = 0; b <= w + 1; ++b) {
            if (a <= h && b <= w) assert(sums.prefix(a, b) == naive(0, a, 0, b));
            if (!a || !b) continue;
            seen = 0;
            sums.for_each_window(a, b, [&](int i, int j, long long x) {
                assert(i * (w - b + 1) + j == seen && x == naive(i, i + a, j, j + b));
                ++seen;
            });
            assert(seen == (h - a + 1) * (w - b + 1));
        }
    }
    for (int q = 0; q < 50; ++q) {
        const auto [t, b, l, r] = rect();
        assert(sums.sum_clipped(t, b, l, r) == naive(t, b, l, r));
        if (!h || !w) continue;
        long long expected = 0;
        for (int i = t; i < b; ++i) {
            for (int j = l; j < r; ++j) expected += cells[((i % h + h) % h) * w + (j % w + w) % w];
        }
        assert(sums.sum_periodic(t, b, l, r) == expected);
    }
}
} // namespace

int main() {
    check_inputs();
    check_boundaries();
    std::mt19937 rng(0xC011EC7);
    for (int h = 0; h <= 6; ++h) {
        for (int w = 0; w <= 6; ++w) {
            for (int k = 0; k < 10; ++k) check_random(h, w, rng);
        }
    }
}
