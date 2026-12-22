#include "../DataStructure/TopkSumStructure.hpp"

#include <algorithm>
#include <climits>
#include <cstdlib>
#include <iostream>
#include <numeric>
#include <random>
#include <vector>

#define CHECK(expr) do { if (!(expr)) { \
    std::cerr << "line " << __LINE__ << ": " #expr << '\n'; \
    std::abort(); \
} } while (false)

template <bool Largest, typename DS>
void check(const DS& ds, const std::vector<int>& a, int k) {
    int n = int(a.size()), m = std::min(k, n);
    std::vector<int> order(n);
    std::iota(order.begin(), order.end(), 0);
    std::sort(order.begin(), order.end(), [&](int i, int j) {
        if (a[i] == a[j]) return i < j;
        return Largest ? a[i] > a[j] : a[i] < a[j];
    });
    CHECK(ds.get_k() == k);
    CHECK(ds.size() == n);
    CHECK(ds.selected_size() == m);
    CHECK(ds.rest_size() == n - m);
    CHECK(ds.empty() == (n == 0));
    CHECK(ds.full() == (n >= k));
    long long left = 0, right = 0;
    for (int p = 0; p < n; ++p) {
        int i = order[p];
        CHECK(ds.get(i) == a[i]);
        CHECK(ds.selected(i) == (p < m));
        (p < m ? left : right) += a[i];
    }
    CHECK(ds.sum() == left);
    CHECK(ds.sum_rest() == right);
    CHECK(ds.sum_all() == left + right);
    if (m > 0) {
        CHECK(ds.kth_index() == order[m - 1]);
        CHECK(ds.kth() == a[order[m - 1]]);
    }
    if (m < n) {
        CHECK(ds.next_index() == order[m]);
        CHECK(ds.next() == a[order[m]]);
    }
}

template <bool Largest, typename DS>
void exercise() {
    std::mt19937 rng(581397);
    for (int n = 0; n <= 44; ++n) {
        std::vector<int> a(n);
        for (int k = 0; k <= n + 2; ++k) check<Largest>(DS(n, k), a, k);
        for (int& x : a) x = int(rng() % 5) - 2;
        for (int k = 0; k <= n + 2; ++k) check<Largest>(DS(a, k), a, k);
        int k = n / 2;
        DS ds(a, k);
        for (int t = 0; t < 1000; ++t) {
            int op = rng() % 8;
            if (!n || op < 2) {
                int next = rng() % (n + 5);
                if (op == 0) ds.add_k(next - k);
                else ds.set_k(next);
                k = next;
            } else {
                int i = rng() % n;
                if (op == 2 && ds.selected_size()) i = ds.kth_index();
                if (op == 3 && ds.rest_size()) i = ds.next_index();
                int x = int(rng() % 11) - 5;
                if (op < 6) {
                    ds.set(i, x);
                    a[i] = x;
                } else {
                    ds.add(i, x);
                    a[i] += x;
                }
            }
            check<Largest>(ds, a, k);
        }
        ds.set_k(INT_MAX);
        check<Largest>(ds, a, INT_MAX);
        ds.add_k(-INT_MAX);
        check<Largest>(ds, a, 0);
    }
}

int main() {
    exercise<false, IndexedMinTopkSum<int, long long>>();
    exercise<true, IndexedMaxTopkSum<int, long long>>();

    IndexedMaxTopkSum<int> one({3}, 1);
    check<true>(one, {3}, 1);
    IndexedMinTopkSum<int> empty({}, 0);
    check<false>(empty, {}, 0);
    IndexedMaxTopkSum<int> zeros(4, 2);
    zeros.set(3, 10);
    zeros.add(1, 10);
    check<true>(zeros, {0, 10, 0, 10}, 2);
    auto copy = zeros;
    copy.set(1, 0);
    check<true>(copy, {0, 0, 0, 10}, 2);
    check<true>(zeros, {0, 10, 0, 10}, 2);

    // 古い値を引いた直後だけ int の範囲外になる。
    IndexedMaxTopkSum<int> hi({INT_MAX, 1, -1}, 3);
    hi.set(2, -2);
    check<true>(hi, {INT_MAX, 1, -2}, 3);
    IndexedMinTopkSum<int> lo({INT_MIN, -1, 1}, 3);
    lo.set(2, 2);
    check<false>(lo, {INT_MIN, -1, 2}, 3);
    IndexedMaxTopkSum<int, long long> wide({INT_MAX, INT_MIN, INT_MAX, INT_MIN}, 2);
    check<true>(wide, {INT_MAX, INT_MIN, INT_MAX, INT_MIN}, 2);
    wide.set(0, INT_MIN);
    check<true>(wide, {INT_MIN, INT_MIN, INT_MAX, INT_MIN}, 2);
}
