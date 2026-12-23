#include "../DataStructure/DynamicWaveletMatrix.hpp"

#include <algorithm>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <optional>
#include <random>
#include <vector>

#define CHECK(expr) do { \
    if (!(expr)) { \
        std::fprintf(stderr, "line %d: %s\n", __LINE__, #expr); \
        std::abort(); \
    } \
} while (false)

template <class T>
static void check_range(const DynamicWaveletMatrix<T>& wm, const std::vector<T>& a,
                        int l, int r, T x, T y, std::mt19937_64& rng) {
    std::vector<T> b(a.begin() + l, a.begin() + r);
    std::sort(b.begin(), b.end());
    const auto it = std::lower_bound(b.begin(), b.end(), x);
    const auto end = std::upper_bound(b.begin(), b.end(), x);
    CHECK(wm.count(l, r, x) == end - it);
    CHECK(wm.rank(r, x) == std::count(a.begin(), a.begin() + r, x));
    CHECK(wm.count_lt(l, r, x) == it - b.begin());
    CHECK(wm.count_le(l, r, x) == end - b.begin());
    CHECK(wm.count_gt(l, r, x) == b.end() - end);
    CHECK(wm.count_ge(l, r, x) == b.end() - it);
    std::optional<T> prev, next;
    if (it != b.begin()) prev = *(it - 1);
    if (it != b.end()) next = *it;
    CHECK(wm.prev_value(l, r, x) == prev);
    CHECK(wm.next_value(l, r, x) == next);
    if (y < x) std::swap(x, y);
    CHECK(wm.range_freq(l, r, x, y) == std::count_if(b.begin(), b.end(),
          [&](T v) { return x <= v && v < y; }));
    if (l == r) return;
    int k = int(rng() % b.size());
    CHECK(wm.kth_smallest(l, r, k) == b[k]);
    CHECK(wm.kth_largest(l, r, k) == b[r - l - 1 - k]);
    CHECK(wm.median(l, r) == b[(r - l - 1) / 2]);
}

template <class T>
static void exercise(int target) {
    constexpr T lo = std::numeric_limits<T>::lowest(), hi = std::numeric_limits<T>::max();
    std::mt19937_64 rng(239017);
    auto value = [&]() -> T {
        switch (rng() % 6) {
            case 0: return lo;
            case 1: return hi;
            case 2: return 0;
            case 3: return T(rng() % 8);
            default: return T(rng());
        }
    };
    DynamicWaveletMatrix<T> wm;
    std::vector<T> a;
    auto verify = [&]() {
        const int n = int(a.size());
        CHECK(wm.size() == n && wm.empty() == a.empty());
        check_range(wm, a, 0, n, lo, hi, rng);
        check_range(wm, a, n, n, hi, hi, rng);
        if (n == 0) return;
        int l = int(rng() % n), r = l + 1 + int(rng() % (n - l));
        check_range(wm, a, l, r, a[l], value(), rng);
        check_range(wm, a, l, r, value(), hi, rng);
        for (int i : {0, n - 1, l, r - 1, n / 2}) {
            CHECK(wm.access(i) == a[i]);
            CHECK(wm[i] == a[i]);
        }
    };
    verify();
    auto insert = [&](int i, T x) {
        wm.insert(i, x);
        a.insert(a.begin() + i, x);
        CHECK(wm[i] == x);
    };
    auto erase = [&](int i) {
        CHECK(wm.erase(i) == a[i]);
        a.erase(a.begin() + i);
        if (i < int(a.size())) CHECK(wm[i] == a[i]);
    };

    // 先頭・末尾・中央に偏らせてブロックの分割と併合を繰り返す。
    for (int n = 0; n < target; ++n) {
        int i = n % 3 == 0 ? 0 : n % 3 == 1 ? n : n / 2;
        insert(i, value());
        if (n < 8 || n % 64 <= 1 || n % 64 == 63) verify();
    }
    for (int t = 0; t < 2048; ++t) {
        int n = int(a.size()), i = int(rng() % n);
        if (t % 4 == 0) {
            erase(i);
            insert(int(rng() % n), value());
        } else {
            T x = t % 9 == 0 ? a[i] : value();
            wm.set(i, x);
            a[i] = x;
            CHECK(wm[i] == x);
        }
        if (t % 37 == 0) verify();
    }
    for (int i = 0; i < target; ++i) CHECK(wm[i] == a[i]);
    while (!a.empty()) {
        int n = int(a.size());
        erase(n % 3 == 0 ? n / 2 : n % 3 == 1 ? 0 : n - 1);
        if (n % 64 <= 1 || n % 64 == 63) verify();
    }
    verify();

    // 一括構築直後の編集、全要素が同じ列、空列への再構築。
    a.assign(target, hi);
    wm.build(a);
    verify();
    wm.set(target / 2, lo);
    a[target / 2] = lo;
    verify();
    erase(target / 2);
    insert(int(a.size()), hi);
    verify();
    for (T& x : a) x = value();
    wm = DynamicWaveletMatrix<T>(a);
    verify();
    for (int i : {1, 63, 64, 65, 127, 128, 129, 255, 256, 257, 383, 384, 385, 511, 512, 513}) {
        erase(i);
        insert(i - 1, lo);
        verify();
    }
    a.clear();
    wm.build(a);
    verify();
    insert(0, hi);
    verify();
}

// 同じ上位ビットの列で 512 bit の葉を満たし、挿入・削除・再利用の境界を通す。
static void check_boundaries() {
    std::mt19937_64 rng(141421);
    for (int n : {511, 512, 513, 1024, 1025, 4096}) {
        std::vector<int> a(n);
        for (int i = 0; i < n; ++i) a[i] = i * 37 % 31;
        DynamicWaveletMatrix<int> wm(a);
        for (int i = 0; i < 3; ++i) {
            const int pos = i == 0 ? n : i == 1 ? 0 : 256;
            wm.insert(pos, INT_MIN);
            a.insert(a.begin() + pos, INT_MIN);
            CHECK(wm.count(0, n + 1, INT_MIN) == 1);
            wm.set(pos, INT_MAX);
            a[pos] = INT_MAX;
            CHECK(wm.kth_largest(0, n + 1, 0) == INT_MAX);
            CHECK(wm.erase(pos) == INT_MAX);
            a.erase(a.begin() + pos);
            CHECK(wm.count(0, n, INT_MAX) == 0);
        }
        // 複数の葉の境界をまたぐ set と同じ葉内の移動を両方向に行う。
        for (int j = 0; j < 64; ++j) {
            const int i = (j & 1) ? n - 1 - j : j;
            const int x = j % 3 ? INT_MAX - j : INT_MIN + j;
            wm.set(i, x);
            a[i] = x;
            CHECK(wm.count(i, i + 1, x) == 1);
        }
        for (int i = 0; i <= n; i += 64) {
            const int l = std::max(0, i - 1), r = std::min(n, i + 1);
            check_range(wm, a, l, r, a[l], 31, rng);
            check_range(wm, a, i, n, a[l], INT_MAX, rng);
        }
        for (int i = 0; i < n; ++i) CHECK(wm[i] == a[i]);
    }
}

int main() {
    check_boundaries();
    exercise<int>(4097);
    exercise<unsigned long long>(2049);
}
