#include "../DataStructure/WaveletMatrixSum.hpp"

#include <algorithm>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <numeric>
#include <random>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#define CHECK(expr) do { \
    if (!(expr)) { \
        std::fprintf(stderr, "line %d: %s\n", __LINE__, #expr); \
        std::abort(); \
    } \
} while (false)

static std::mt19937 rng(724109);
static int pick(int n) { return int(rng() % n); }
using Weight = long long;
using Point = std::tuple<int, int, Weight>;

static void boundary_cases() {
    WaveletMatrixSum<int> empty;
    CHECK(empty.empty() && empty.sum(0, 0) == 0 && empty.median_cost(0, 0) == 0);
    CHECK(empty.abs_sum(0, 0, INT_MIN) == 0);
    RectangleSum<int> none;
    CHECK(none.empty() && none.count(0, 0, 1, 1) == 0 && none.sum(0, 0, 1, 1) == 0);

    // 同値の途中で切るときは降順でも入力順。
    WaveletMatrixSum<int, Weight, true> same({7, 7, 7}, {1, 2, 4});
    CHECK(same.sum_smallest(0, 3, 2) == 3 && same.sum_largest(0, 3, 2) == 3);
    same.add(1, -10);
    CHECK(same.sum_kth(0, 3, 1, 2) == -8 && same.sum_largest(1, 3, 1) == -8);
    bool caught = false;
    try { (void)same.abs_sum(0, 3, 2); } catch (const std::logic_error&) { caught = true; }
    CHECK(caught);
    same.build({INT_MIN, INT_MAX});
    CHECK(same.abs_sum(0, 2, INT_MIN) == 4294967295LL);
    CHECK(same.median_cost(0, 2) == 4294967295LL);
    same.set(0, 0);
    caught = false;
    try { (void)same.median_cost(0, 2); } catch (const std::logic_error&) { caught = true; }
    CHECK(caught);

    // 中間和と更新差分だけが表現範囲を超える。
    WaveletMatrixSum<Weight, Weight, true> ends({LLONG_MAX, LLONG_MAX, LLONG_MIN});
    CHECK(ends.sum(0, 3) == LLONG_MAX - 1);
    CHECK(ends.sum_le(0, 3, LLONG_MIN) == LLONG_MIN);
    CHECK(ends.sum_kth(0, 3, 0, 2) == -1);
    CHECK(ends.abs_sum(0, 2, LLONG_MAX - 1) == 2);
    CHECK(ends.median_cost(0, 2) == 0);
    ends.set(0, LLONG_MIN);
    CHECK(ends.sum(0, 2) == -1 && ends.sum_largest(0, 3, 1) == LLONG_MIN);
#ifdef __SIZEOF_INT128__
    WaveletMatrixSum<Weight, __int128> wide({LLONG_MIN, LLONG_MAX, LLONG_MAX});
    CHECK(wide.median_cost(0, 3) == __int128(LLONG_MAX) - LLONG_MIN);
    CHECK(wide.abs_sum(0, 3, LLONG_MIN) == 2 * (__int128(LLONG_MAX) - LLONG_MIN));
#endif
    WaveletMatrixSum words(std::vector<std::string>{"c", "aa", "b"}, std::vector<int>{5, -5, 12});
    CHECK(words.range_sum(0, 3, "a", "c") == 7);
    WaveletMatrixSum<int> promoted({2, 1}, std::vector<int>{INT_MAX, INT_MAX});
    CHECK(promoted.sum(0, 2) == 2LL * INT_MAX);
    promoted.build({1, 2}, std::vector<int>{-3, INT_MAX});
    CHECK(promoted.sum_largest(0, 2, 1) == INT_MAX);

    RectangleSum<int, Weight, true> dup({{5, 1, 3}, {2, 4, 9}, {5, 1, -4}});
    dup.add(0, 2);
    dup.set(2, 10);
    CHECK(dup.count(5, 1, 6, 2) == 2 && dup.sum(5, 1, 6, 2) == 15);
    CHECK(dup.count(2, 1, 5, 4) == 0 && dup.sum(2, 1, 5, 4) == 0);
}

template <bool Dynamic>
static void compare(const WaveletMatrixSum<int, Weight, Dynamic>& wm, const std::vector<int>& keys,
                    const std::vector<Weight>& weights, int l, int r, int x, int y) {
    int lt = 0, le = 0;
    Weight all_sum = 0, below = 0, through = 0, between = 0;
    for (int i = l; i < r; ++i) {
        all_sum += weights[i];
        if (keys[i] < x) ++lt, below += weights[i];
        if (keys[i] <= x) ++le, through += weights[i];
        if (x <= keys[i] && keys[i] < y) between += weights[i];
    }
    CHECK(wm.sum(l, r) == all_sum);
    CHECK(wm.count_sum_lt(l, r, x) == std::make_pair(lt, below));
    CHECK(wm.count_sum_le(l, r, x) == std::make_pair(le, through));
    CHECK(wm.sum_lt(l, r, x) == below && wm.sum_le(l, r, x) == through);
    CHECK(wm.range_sum(l, r, x, y) == between);

    std::vector<int> order(r - l);
    for (bool desc : {false, true}) {
        std::iota(order.begin(), order.end(), l);
        std::stable_sort(order.begin(), order.end(), [&](int a, int b) {
            return desc ? keys[a] > keys[b] : keys[a] < keys[b];
        });
        std::vector<Weight> sums(r - l + 1);
        for (int j = 0; j < r - l; ++j) sums[j + 1] = sums[j] + weights[order[j]];
        for (int k : {0, pick(r - l + 1), r - l}) {
            if (desc) {
                CHECK(wm.sum_largest(l, r, k) == sums[k]);
            } else {
                CHECK(wm.sum_smallest(l, r, k) == sums[k]);
                int a = pick(k + 1);
                CHECK(wm.sum_kth(l, r, a, k) == sums[k] - sums[a]);
            }
        }
    }
}

static void random_cases() {
    WaveletMatrixSum<int, Weight, true> dynamic;
    RectangleSum<int, Weight, true> rect;
    for (int n : {0, 1, 2, 3, 7, 16, 31, 63, 64, 65, 128, 257}) {
        for (int m : {1, 2, 5, 15, 16, 17, 512}) {
            std::vector<Point> points;
            std::vector<int> keys(n), xs(n);
            std::vector<Weight> weights(n);
            for (int i = 0; i < n; ++i) {
                keys[i] = pick(m) - m / 2;
                xs[i] = pick(10) - 5;
                weights[i] = pick(100000) - 50000;
                points.emplace_back(xs[i], keys[i], weights[i]);
            }
            auto current = weights;
            WaveletMatrixSum static_wm(keys, weights);
            WaveletMatrixSum costs(keys);
            RectangleSum static_rect(points);
            dynamic.build(keys, weights);
            rect.build(points);
            CHECK(rect.size() == n && dynamic.size() == n);
            for (int q = 0; q < 160; ++q) {
                if (n && pick(3) == 0) {
                    int i = pick(n);
                    Weight w = pick(5000) - 2500;
                    if (pick(2)) {
                        current[i] += w;
                        dynamic.add(i, w);
                        rect.add(i, w);
                    } else {
                        current[i] = w;
                        dynamic.set(i, w);
                        rect.set(i, w);
                    }
                    CHECK(dynamic.matrix().access(i) == keys[i]);
                }
                int l = pick(n + 1), r = pick(n + 1);
                if (l > r) std::swap(l, r);
                if (q % 8 == 0) l = 0, r = n;
                int x = pick(m + 4) - m / 2 - 2, y = pick(m + 4) - m / 2 - 2;
                compare(static_wm, keys, weights, l, r, x, y);
                compare(dynamic, keys, current, l, r, x, y);
                std::vector<int> sub(keys.begin() + l, keys.begin() + r);
                std::sort(sub.begin(), sub.end());
                Weight deviation = 0, minimum = 0;
                for (int key : sub) {
                    deviation += std::abs(key - x);
                    minimum += std::abs(key - sub[sub.size() / 2]);
                }
                CHECK(costs.abs_sum(l, r, x) == deviation);
                CHECK(costs.median_cost(l, r) == minimum);

                int a = pick(14) - 7, b = pick(14) - 7;
                int count = 0;
                Weight initial = 0, now = 0;
                for (int i = 0; i < n; ++i) {
                    if (a <= xs[i] && xs[i] < b && x <= keys[i] && keys[i] < y) {
                        ++count;
                        initial += weights[i];
                        now += current[i];
                    }
                }
                CHECK(static_rect.count(a, x, b, y) == count && rect.count(a, x, b, y) == count);
                CHECK(static_rect.sum(a, x, b, y) == initial && rect.sum(a, x, b, y) == now);
            }
        }
    }
}

template <bool Dynamic>
static void batch_cases() {
    WaveletMatrixSum<int, Weight, Dynamic> wm;
    RectangleSum<int, Weight, Dynamic> rs;
    CHECK(wm.count_sum_le_batch({}).empty() && rs.sum_batch({}).empty());
    // 複数ブロックをまたぎ、長方形の上下両側を処理する。
    wm.build({1, 3, 5}, {1, 10, 100});
    rs.build({{0, 1, 1}, {0, 3, 10}, {0, 5, 100}});
    std::vector<std::tuple<int, int, int>> many(17001, {0, 3, 3});
    std::vector<std::tuple<int, int, int, int>> areas(17001, {0, 3, 1, 4});
    for (auto answer : wm.count_sum_le_batch(many)) CHECK(answer == std::make_pair(2, 11LL));
    CHECK(rs.sum_batch(areas) == std::vector<Weight>(areas.size(), 10));
    for (int n : {0, 1, 64, 65, 4097, 3}) {
        std::vector<int> keys(n);
        std::vector<Point> points;
        std::vector<Weight> weights(n);
        for (int i = 0; i < n; ++i) {
            int x = i % 4 ? int(rng()) : 0;
            keys[i] = i % 5 ? int(rng()) : 0;
            weights[i] = pick(1000) - 500;
            points.emplace_back(x, keys[i], weights[i]);
        }
        wm.build(keys, weights);
        rs.build(points);
        if constexpr (Dynamic) {
            for (int i = 0; i < n; i += 3) {
                wm.add(i, 42);
                rs.set(i, weights[i] += 42);
            }
        }
        std::vector<std::tuple<int, int, int>> bounds;
        std::vector<std::tuple<int, int, int, int>> rects;
        std::vector<std::pair<int, Weight>> expected;
        std::vector<Weight> sums;
        for (int j = 0; j < 515; ++j) {
            int l = pick(n + 1), r = pick(n + 1);
            if (l > r) std::swap(l, r);
            const int x = j % 17 ? int(rng()) : INT_MIN;
            const int y = j % 11 ? int(rng()) : INT_MAX;
            int xl = int(rng()), xr = int(rng());
            if (j % 13 && xl > xr) std::swap(xl, xr);
            const int yl = std::min(x, y), yr = std::max(x, y);
            bounds.emplace_back(l, r, j % 2 ? x : y);
            rects.emplace_back(xl, yl, xr, yr);
            int cnt = 0;
            Weight total = 0, area = 0;
            for (int i = 0; i < n; ++i) {
                if (l <= i && i < r && keys[i] <= std::get<2>(bounds.back())) {
                    ++cnt;
                    total += weights[i];
                }
                int px = std::get<0>(points[i]);
                if (xl <= px && px < xr && yl <= keys[i] && keys[i] < yr) area += weights[i];
            }
            expected.emplace_back(cnt, total);
            sums.push_back(area);
            CHECK(rs.sum(xl, yl, xr, yr) == area);
        }
        CHECK(wm.count_sum_le_batch(bounds) == expected);
        CHECK(rs.sum_batch(rects) == sums);
    }
}

int main() {
    boundary_cases();
    random_cases();
    batch_cases<false>();
    batch_cases<true>();
}
