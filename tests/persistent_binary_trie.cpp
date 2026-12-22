#include "../DataStructure/PersistentBinaryTrie.hpp"

#include <algorithm>
#include <climits>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <optional>
#include <random>
#include <vector>

namespace {
using namespace std;
#define CHECK(...) do { if (!(__VA_ARGS__)) { cerr << __LINE__ << '\n'; abort(); } } while (false)
mt19937_64 rng(0x17a28af649ULL);

template <class View, class T>
void compare(View v, vector<T> a, T mask, T x) {
    int n = int(a.size());
    CHECK(v.size() == n && v.empty() == a.empty());
    CHECK(v.count(x) == count(a.begin(), a.end(), x));
    CHECK(v.contains(x) == (find(a.begin(), a.end(), x) != a.end()));
    for (auto& y : a) y ^= mask;
    sort(a.begin(), a.end());
    if (n) {
        CHECK(v.min(mask) == a.front() && v.max(mask) == a.back());
        CHECK(v.min_xor(mask) == a.front() && v.max_xor(mask) == a.back());
        CHECK(v.argmin_xor(mask) == T(a.front() ^ mask));
        CHECK(v.argmax_xor(mask) == T(a.back() ^ mask));
        int k = rng() % n;
        CHECK(v.kth_smallest(k, mask) == a[k]);
        CHECK(v.kth_largest(k, mask) == a[n - 1 - k]);
        CHECK(v.count(T(a[k] ^ mask)) == count(a.begin(), a.end(), a[k]));
    }
    auto at = [&](int i) -> optional<T> {
        if (i < 0 || i >= n) return nullopt;
        return a[i];
    };
    auto check = [&](auto q) {
        int lo = 0, hi = 0;
        for (T y : a) {
            lo += __int128(y) < __int128(q);
            hi += __int128(y) <= __int128(q);
        }
        CHECK(v.count_less(q, mask) == lo && v.count_less_equal(q, mask) == hi);
        CHECK(v.count_greater(q, mask) == n - hi && v.count_greater_equal(q, mask) == n - lo);
        CHECK(v.lower_bound(q, mask) == at(lo) && v.upper_bound(q, mask) == at(hi));
        CHECK(v.prev(q, mask) == at(lo - 1) && v.floor(q, mask) == at(hi - 1));
    };
    check(x);
    if (n) check(a[rng() % n]);
    T l = min(x, mask), r = max(x, mask);
    CHECK(v.count_range(l, r, mask) == count_if(a.begin(), a.end(), [=](T y) { return l <= y && y < r; }));
    CHECK(v.count_range(r, l, mask) == 0);
}

template <class T, int Bits>
void random_versions() {
    auto key = [] { return T(rng() >> (64 - Bits)); };
    PersistentBinaryTrie<T, Bits> t;
    vector<vector<T>> history(1);
    auto empty = t[0];
    for (int i = 1; i <= 1500; ++i) {
        int base = rng() % 2 ? i - 1 : int(rng() % i);
        auto a = history[base];
        T x = !a.empty() && rng() % 2 ? a[rng() % a.size()] : key();
        int n = rng() % 6, id, op = rng() % 8;
        if (op < 4) {
            id = t.insert(base, x, n);
            a.insert(a.end(), n, x);
        } else if (op == 4) {
            id = t.xor_all(base, x);
            for (T& y : a) y ^= x;
        } else if (op == 5) {
            id = t.fork(base);
        } else if (op == 6) {
            id = t.erase_all(base, x);
            a.erase(remove(a.begin(), a.end(), x), a.end());
        } else {
            id = t.erase(base, x, n);
            while (n--) {
                auto it = find(a.begin(), a.end(), x);
                if (it == a.end()) break;
                a.erase(it);
            }
        }
        CHECK(i == id && t.version() == i && t.version_count() == i + 1);
        history.push_back(a);
        compare(t[i], a, key(), x);
        compare(t[base], history[base], key(), x);
    }
    CHECK(empty.empty());

    vector<T> a(127);
    generate(a.begin(), a.end(), key);
    t.build(a);
    auto old = t.range(0, int(a.size()));
    for (int i = 0; i < 500; ++i) {
        int l = rng() % 128, r = rng() % 128;
        if (l > r) swap(l, r);
        compare(t.range(l, r), vector<T>(a.begin() + l, a.begin() + r), key(), key());
    }
    t.reserve(20000);
    compare(old, a, key(), key());
    t.clear();
    CHECK(t.version_count() == 1 && t[0].empty());
}

void tree_paths() {
    PersistentBinaryTrie<unsigned, 13> t;
    vector<int> parent(1001);
    vector<unsigned> value(1001);
    for (int i = 1; i <= 1000; ++i) {
        parent[i] = i == 1 ? 0 : 1 + rng() % (i - 1);
        value[i] = rng() & 8191;
        CHECK(t.insert(parent[i], value[i]) == i);
        int j = 1 + rng() % i;
        int u = i, v = j;
        vector<unsigned> path;
        while (u != v) {
            if (u < v) swap(u, v);
            path.push_back(value[u]);
            u = parent[u];
        }
        path.push_back(value[u]);
        compare(t.path(i, j, u, parent[u]), path, unsigned(rng() & 8191), value[j]);
    }
}

void boundaries() {
    using U = uint64_t;
    PersistentBinaryTrie<U> t(vector<U>{0, UINT64_MAX, UINT64_MAX, U(1) << 63});
    auto v = t.range(0, 4);
    __uint128_t end = __uint128_t(1) << 64;
    CHECK(v.count(-1) == 0 && v.count(end) == 0);
    CHECK(v.count_range(-1, end) == 4 && v.count_less_equal(UINT64_MAX) == 4);
    CHECK(v.count_less(UINT64_MAX) == 2 && v.count_greater_equal(end) == 0);
    CHECK(!v.lower_bound(end) && !v.upper_bound(UINT64_MAX));
    CHECK(v.floor(end) == UINT64_MAX && !v.prev(-1) && !v.floor(-1));
    CHECK(v.lower_bound(-1) == 0 && v.kth_smallest(1) == U(1) << 63);
    int many = t.insert(0, 2, INT_MAX);
    auto both = t.path(many, many, 0, 0);
    CHECK(both.count(2) == 2LL * INT_MAX && both.kth_smallest(2LL * INT_MAX - 1) == 2);
    CHECK(t[t.erase_all(many, 2)].empty() && t[many].size() == INT_MAX);
    try {
        t.insert(many, 3);
        CHECK(false);
    } catch (const overflow_error&) {}

    PersistentBinaryTrie<int, 2> p(vector<int>{1, 1, 2});
    int b = p.xor_all(3, 3), c = p.insert(b, 1), d = p.insert(0, 2);
    compare(p.range(3, c), vector<int>{2}, 3, 2);
    compare(p.path(3, b, 1, d), vector<int>{1, 1, 2, 2}, 2, 1);
    CHECK(!p[3].contains(5) && p[3].count_less(4) == 3);
}
} // namespace

int main() {
    boundaries();
    random_versions<unsigned char, 1>();
    random_versions<int, 7>();
    random_versions<uint64_t, 64>();
    tree_paths();
}
