#include "../DataStructure/DynamicSegtree2D.hpp"
#include "../DataStructure/LazySegtree_arith.hpp"
#include "../DataStructure/LazySegtree_arith_add.hpp"
#include "../String/SparseTrie.hpp"

#include <algorithm>
#include <climits>
#include <cstdlib>
#include <iostream>
#include <map>
#include <numeric>
#include <random>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace {
std::mt19937 rng(521099);

void check(bool value, int line) {
    if (!value) {
        std::cerr << "ds_features: failed at line " << line << '\n';
        std::abort();
    }
}
#define CHECK(expr) check((expr), __LINE__)

void arithmetic() {
    using Assign = arith::LazySegtree_arith<int>;
    using Add = arith_add::LazySegtree_arith<int>;
    static_assert(!std::is_constructible_v<Assign, int, const arith::S&>);
    static_assert(!std::is_constructible_v<Add, int, const arith_add::S&>);
    Assign from_assign_leaves(std::vector<arith::S>{{0, 0, 0, 0, 1}, {0, 0, 0, 1, 2}});
    Add from_add_leaves(std::vector<arith_add::S>{{0, 0, 1}, {0, 1, 2}});
    from_assign_leaves.apply(0, 2, {1, 1});
    from_add_leaves.apply(0, 2, {1, 1});
    CHECK(from_assign_leaves.all_prod().sum == 3 && from_assign_leaves.get(1).sum == 2);
    CHECK(from_add_leaves.all_prod().sum == 3 && from_add_leaves.get(1).sum == 2);
    for (int n = 0; n <= 60; ++n) {
        std::vector<long long> a(n);
        for (auto& x : a) x = int(rng() % 201) - 100;
        auto b = a;
        arith::LazySegtree_arith<long long> assign(a);
        arith_add::LazySegtree_arith<long long> add(a);
        for (int step = 0; step < 800; ++step) {
            int l = rng() % (n + 1), r = rng() % (n + 1);
            if (l > r) std::swap(l, r);
            const int x = int(rng() % 101) - 50, y = int(rng() % 101) - 50;
            if (step % 3 == 0) {
                const auto s = assign.prod(l, r);
                CHECK(s.sum == std::accumulate(a.begin() + l, a.begin() + r, 0LL));
                CHECK(add.prod(l, r).sum == std::accumulate(b.begin() + l, b.begin() + r, 0LL));
                if (l < r) {
                    CHECK(s.min == *std::min_element(a.begin() + l, a.begin() + r));
                    CHECK(s.max == *std::max_element(a.begin() + l, a.begin() + r));
                    CHECK(s.l == l && s.r == r);
                    CHECK(assign.get(l).sum == a[l] && add.get(l).sum == b[l]);
                }
            } else {
                if (step % 3 == 1) {
                    assign.apply(l, r, {x, y});
                    add.apply(l, r, {x, y});
                } else {
                    assign.apply_idx(l, r, {x, y});
                    add.apply_idx(l, r, {x, y});
                }
                for (int i = l; i < r; ++i) {
                    a[i] = x * (step % 3 == 1 ? i - l : i) + y;
                    b[i] += a[i];
                }
            }
            CHECK(assign.all_prod().sum == std::accumulate(a.begin(), a.end(), 0LL));
            CHECK(add.all_prod().sum == std::accumulate(b.begin(), b.end(), 0LL));
        }
    }
    // 末尾の欠けた木で、未伝播のまま探索・点変更・区間取得を混在させる。
    arith::LazySegtree_arith<int> x(13);
    x.apply(0, 13, {1, 1});
    x.apply_idx(2, 12, {LLINF, 4});
    CHECK(x.max_right(0, [](arith::S s) { return s.max <= 7; }) == 7);
    CHECK(x.min_left(13, [](arith::S s) { return s.min >= 8; }) == 7);
    x.set(12, {7, 7, 7, 12, 13});
    CHECK(x.prod(7, 13).sum == 57);
    arith_add::LazySegtree_arith<int> y(13);
    y.apply(0, 13, {1, 1});
    y.apply(5, 13, {-1, -6});
    CHECK(y.max_right(0, [](arith_add::S s) { return s.sum <= 10; }) == 4);
    CHECK(y.min_left(13, [](arith_add::S s) { return s.sum == 0; }) == 5);
    CHECK(y.get(12).sum == 0 && y.all_prod().sum == 15);
    arith::LazySegtree_arith<long long> assign(16);
    assign.apply(2, 4, {-LLINF, LLINF});
    assign.apply(1, 13, arith::id());
    CHECK(assign.get(2).sum == LLINF && assign.get(3).sum == 0);
    arith_add::LazySegtree_arith<long long> add(16);
    add.apply_idx(1, 3, {LLONG_MAX / 2, -LLONG_MAX + 1});
    CHECK(add.prod(1, 3).sum == -LLONG_MAX / 2);
    CHECK(add.get(2).sum == 0);
}

void sparse() {
    SparseTrie<> bytes(100);
    for (int c = 0; c < 256; ++c) {
        std::string s(2, char(c));
        CHECK(bytes.insert(s, 3) == 3);
    }
    for (int c = 255; c >= 0; --c) {
        std::string s(2, char(c));
        CHECK(bytes.count(s) == 3);
        CHECK(bytes.erase_all(s) == 3);
    }
    CHECK(bytes.empty() && !bytes.distinct_size());
    CHECK(bytes.insert("") == 1);
    CHECK(bytes.insert("A", 4) == 4 && bytes.insert("AB") == 1);
    CHECK(bytes.lcp_sum("ABC") == 6 && bytes.longest_prefix("Ac") == 1);
    CHECK(bytes.max_lcp("AX") == 1 && bytes.count_prefix("") == 6);
    CHECK(bytes.erase("A", 8) == 4 && bytes.longest_prefix("Ax") == 0);
    CHECK(bytes.contains("AB") && bytes.count_prefix("A") == 1);
    auto copy = bytes;
    bytes.clear();
    CHECK(bytes.empty() && copy.contains("AB"));
    CHECK(!bytes.contains(std::vector<int>{256}));
    CHECK(bytes.insert("hello", INT_MAX) == INT_MAX);
    CHECK(bytes.lcp_sum("hello") == 5LL * INT_MAX);
    CHECK(bytes.erase_all("hello") == INT_MAX);

    SparseTrie<3, -1> signed_values;
    signed_values.insert(std::vector<int>{-1});
    const std::vector<unsigned long long> huge{ULLONG_MAX};
    CHECK(!signed_values.count(huge) && !signed_values.erase(huge));
    CHECK(!signed_values.count(std::vector<__int128>{(__int128(1) << 80) - 1}));
    CHECK(!signed_values.count(std::vector<__int128>{-(__int128(1) << 80) - 1}));
    CHECK(!signed_values.count(std::vector<__uint128_t>{~__uint128_t(0)}));
    CHECK(signed_values.count(std::vector<__int128>{-1}) == 1);
    SparseTrie<INT_MAX, INT_MAX> large;
    large.insert(std::vector<unsigned>{UINT_MAX - 2});
    CHECK(large.count(std::vector<unsigned long long>{UINT_MAX - 2}) == 1);
    CHECK(!large.count(std::vector<unsigned>{UINT_MAX - 1}));

    using Word = std::vector<int>;
    SparseTrie<INT_MAX, -42> t;
    std::map<Word, int> ref;
    std::vector<Word> keys(250);
    for (int i = 1; i < int(keys.size()); ++i) {
        auto& key = keys[i];
        key.resize(1 + rng() % 7);
        for (auto& x : key) x = int(rng() % (rng() % 2 ? INT_MAX : 7)) - 42;
    }
    keys.push_back({INT_MAX - 43, 0});
    keys.push_back({-42});
    keys.push_back({-42, 0});
    for (int step = 0; step < 6000; ++step) {
        const auto& a = keys[rng() % keys.size()];
        const int k = 1 + rng() % 4;
        if (rng() % 2) {
            CHECK(t.insert(a, k) == (ref[a] += k));
        } else {
            int removed = std::min(k, ref[a]);
            if (!(ref[a] -= removed)) ref.erase(a);
            CHECK(t.erase(a, k) == removed);
        }
        const auto& b = keys[rng() % keys.size()];
        int total = 0, prefix = 0, maximum = 0, count = 0;
        long long sum = 0;
        std::vector<std::pair<int, int>> prefixes, actual;
        for (const auto& [word, copies] : ref) {
            int len = 0;
            while (len < int(std::min(word.size(), b.size())) && word[len] == b[len]) ++len;
            if (word == b) count = copies;
            if (len == int(word.size())) prefixes.emplace_back(len, copies);
            if (len == int(b.size())) prefix += copies;
            maximum = std::max(len, maximum);
            total += copies;
            sum += len * copies;
        }
        t.for_each_prefix(b, [&](int len, int copies) { actual.emplace_back(len, copies); });
        CHECK(t.size() == total && t.distinct_size() == int(ref.size()));
        CHECK(t.count(b) == count && t.count_prefix(b) == prefix);
        CHECK(t.max_lcp(b) == maximum && t.lcp_sum(b) == sum);
        CHECK(actual == prefixes);
        CHECK(t.longest_prefix(b) == (prefixes.empty() ? -1 : prefixes.back().first));
    }
    const std::string chain(200000, 'x');
    bytes.insert(chain);
    CHECK(bytes.max_lcp(chain) == int(chain.size()) && bytes.erase_all(chain) == 1);
}

long long plus_op(long long a, long long b) { return a + b; }
long long zero() { return 0; }

void compressed_rows() {
    constexpr int n = 50000;
    constexpr long long width = 1LL << 60;
    DynamicSegtree2D<long long, plus_op, zero> t(width, n);
    // 同じ x への集中、分岐の後付け、共有開始後の左右の部分木への書き込み。
    for (int y = 0; y < n; ++y) t.add(0, y, 1);
    CHECK(t.size() == n && t.prod(0, 1, 0, n) == n);
    for (int i = 0; i < 60; ++i) t.set(1LL << i, i, 17);
    for (int i = 59; i >= 0; --i) {
        t.set(0, i, -7);
        t.add(1LL << i, i, 8);
        CHECK(t.prod(0, 1LL << i, i, i + 1) == -7);
        CHECK(t.prod(0, width, i, i + 1) == 18);
        CHECK(t.prod(1LL << i, (1LL << i) + 1, 0, n) == 25);
    }
    auto copy = t;
    for (int y = 60; y < n; y += 113) {
        copy.set(0, y, 4);
        copy.set(1LL << 55, y, -3);
        CHECK(copy.prod(0, 1LL << 55, y, y + 1) == 4);
        CHECK(copy.prod(0, width, y, y + 1) == 1);
        CHECK(t.get(0, y) == 1 && t.get(1LL << 55, y) == 0);
    }
    CHECK(t.all_prod() == n + 60 * 17);
    CHECK(copy.all_prod() == t.all_prod());
}
} // namespace

int main() {
    arithmetic();
    sparse();
    compressed_rows();
}
