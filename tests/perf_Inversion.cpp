#include "../Algorithm/Inversion.hpp"
#include <algorithm>
#include <climits>
#include <cstdlib>
#include <iostream>
#include <numeric>
#include <random>
#include <string>
#include <vector>

using namespace std;

#define CHECK(cond) do { if (!(cond)) { cerr << __LINE__ << ": " #cond "\n"; abort(); } } while (false)

// タグが異なっても同値になる。比較は < のみ。
struct Key {
    int value, tag;
    bool operator<(const Key& other) const { return value < other.value; }
};

template<class T>
void check(const vector<T>& a) {
    const int n = int(a.size());
    vector<int> left(n), right(n);
    long long inv = 0;
    for (int i = 0; i < n; ++i) {
        for (int j = i + 1; j < n; ++j) {
            if (a[j] < a[i]) {
                ++left[j];
                ++right[i];
                ++inv;
            }
        }
    }
    CHECK(inversion_count(a) == inv);
    auto counts = inversion_counts(a);
    CHECK(counts.total == inv);
    CHECK(counts.greater_left == left && counts.smaller_right == right);

    auto rotations = rotation_inversions(a);
    CHECK(rotations.size() == a.size());
    for (int i = 0; i < n; ++i) {
        CHECK(rotations[i] == inv);
        for (int j = 0; j < n; ++j) {
            inv += int(a[i] < a[j]) - int(a[j] < a[i]);
        }
    }
}

int main() {
    check(vector<int>{});
    check(vector<string>{});
    check(vector<bool>{true, false, true, true, false});
    check(vector<string>{"a", "aa", "", "a", "aa", "b", "a"});
    check(vector<double>{1.5, -0.0, 0.0, -7.25, -0.0, 1.5});
    check(vector<int>{INT_MAX, INT_MIN, 0, -1, INT_MIN});
    check(vector<long long>{LLONG_MIN, LLONG_MAX, -1, 0, LLONG_MIN});
    check(vector<unsigned long long>{ULLONG_MAX, 1, 0, ULLONG_MAX});
    check(vector<signed char>{SCHAR_MAX, SCHAR_MIN, 0, SCHAR_MIN});
    check(vector<Key>{{1, 0}, {1, 1}, {2, 2}, {2, 3}});
    CHECK(min_adjacent_swaps(vector<int>{1, 1}, vector<int>{1, 2}) == -1);
    CHECK(min_adjacent_swaps(vector<int>{1, 2}, vector<int>{1, 1}) == -1);
    CHECK(min_adjacent_swaps(vector<int>{1}, vector<int>{1, 1}) == -1);
    check(vector<long long>{LLONG_MAX, LLONG_MIN, LLONG_MAX, LLONG_MIN});
    for (int width : {255, 256, 257, 1025}) {
        vector<int> sparse(1025);
        for (int i = 0; i < 1025; ++i) sparse[i] = i % 2 ? 1 : width;
        check(sparse);
        sparse.back() = 2;
        check(sparse);
    }

    mt19937_64 rng(72913);
    vector<unsigned long long> wide(1025);
    for (auto& x : wide) x = rng();
    check(wide);
    for (int n : {1, 2, 7, 8, 9, 15, 16, 17, 31, 32, 33, 64, 97, 129, 1025}) {
        vector<int> a(n);
        for (int width : {1, 2, 7, 8, 9, 15, 16, 17, n, n + 1}) {
            for (int& x : a) x = int(rng() % width);
            a.front() = width - 1;
            a.back() = 0;
            check(a);
            vector<long long> low, high;
            vector<unsigned long long> u;
            for (int x : a) {
                low.push_back(LLONG_MIN + x);
                high.push_back(LLONG_MAX - x);
                u.push_back(ULLONG_MAX - x);
            }
            check(low);
            check(high);
            check(u);
        }
    }

    for (int trial = 0; trial < 300; ++trial) {
        int n = int(rng() % 100);
        vector<int> a(n);
        vector<double> d(n);
        vector<Key> keys;
        for (int i = 0; i < n; ++i) {
            a[i] = int(rng() % 101) - 50;
            d[i] = (trial % 2 ? a[i] : int(rng() % 1000000)) / 8.0;
            keys.push_back({a[i] % 7, i});
        }
        check(a);
        check(d);
        check(keys);
        shuffle(a.begin(), a.end(), rng);
        vector<int> b(a.rbegin(), a.rend()), work = a;
        long long swaps = 0;
        for (int i = 0; i < n; ++i) {
            int j = int(find(work.begin() + i, work.end(), b[i]) - work.begin());
            swaps += j - i;
            for (; j > i; --j) swap(work[j - 1], work[j]);
        }
        CHECK(min_adjacent_swaps(a, b) == swaps);
    }

    constexpr int n = 100000;
    vector<int> a(n);
    iota(a.rbegin(), a.rend(), -n);
    const long long total = 1LL * n * (n - 1) / 2;
    CHECK(inversion_count(a) == total);
    vector<Key> keys;
    for (int x : a) keys.push_back({x, 0});
    CHECK(inversion_count(keys) == total);
    auto counts = inversion_counts(keys);
    CHECK(counts.total == total);
    auto rotations = rotation_inversions(keys);
    for (int i = 0; i < n; ++i) {
        CHECK(counts.greater_left[i] == i && counts.smaller_right[i] == n - 1 - i);
        CHECK(rotations[i] == total - 1LL * i * (n - i));
    }
    fill(a.begin(), a.begin() + n / 2, 1);
    fill(a.begin() + n / 2, a.end(), 0);
    CHECK(inversion_count(a) == 2500000000LL);
    CHECK(inversion_counts(a).total == 2500000000LL);
    CHECK(rotation_inversions(a)[n / 2] == 0);
}
