// g++ -std=c++17 -O3 -DNDEBUG benchmarks/binary_trie.cpp -o bench
// ./bench [N=100000]  各列は N 回分のミリ秒。初回を捨て、実行順を交互にした 3 回の中央値。
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <random>
#include <string>
#include <vector>
#include "../DataStructure/BinaryTrie.hpp"

namespace {
// 1 bit ずつ降りる非圧縮版。節点 0 は空で、削除後も経路を保持する。
template <class T, int B>
struct FlatTrie {
    struct Node { int child[2], count; };
    static_assert(sizeof(Node) == 12);
    std::vector<Node> a;
    explicit FlatTrie(int slots) {
        a.reserve(slots);
        a.resize(2);
    }
    void insert(T x) {
        int p = 1;
        ++a[p].count;
        for (int i = B - 1; i >= 0; --i) {
            int d = (x >> i) & 1;
            if (!a[p].child[d]) {
                a[p].child[d] = int(a.size());
                a.push_back({});
            }
            p = a[p].child[d];
            ++a[p].count;
        }
    }
    void erase(T x) { // 存在するキーだけを削除する
        int p = 1;
        --a[p].count;
        for (int i = B - 1; i >= 0; --i) {
            p = a[p].child[(x >> i) & 1];
            --a[p].count;
        }
    }
    T min_xor(T x) const {
        int p = 1;
        T y = 0;
        for (int i = B - 1; i >= 0; --i) {
            int d = (x >> i) & 1;
            bool flip = !a[a[p].child[d]].count;
            p = a[p].child[d ^ flip];
            y |= T(flip) << i;
        }
        return y;
    }
    int count_less(T x) const {
        int s = 0, p = 1;
        for (int i = B - 1; i >= 0 && p; --i) {
            int d = (x >> i) & 1;
            if (d) s += a[a[p].child[0]].count;
            p = a[p].child[d];
        }
        return s;
    }
    T kth_smallest(int k) const {
        int p = 1;
        T y = 0;
        for (int i = B - 1; i >= 0; --i) {
            int left = a[a[p].child[0]].count;
            bool d = k >= left;
            if (d) k -= left;
            p = a[p].child[d];
            y |= T(d) << i;
        }
        return y;
    }
    std::size_t memory_bytes() const { return sizeof(Node) * a.capacity(); }
};

struct Result {
    std::array<double, 5> ms;
    std::size_t capacity;
    std::uint64_t hash = 0;
};

template <class T, int B>
void compare(int n, int random_bits) {
    std::mt19937_64 rng(20261223);
    const T mask = ~T(0) >> (sizeof(T) * 8 - random_bits);
    const T prefix = (T(rng()) >> (sizeof(T) * 8 - B)) & ~mask;
    std::vector<T> a(n), query(n), replacement(n);
    for (auto v : {&a, &query, &replacement})
        for (auto& x : *v) x = prefix | (T(rng()) & mask);
    std::vector<int> k(n);
    for (int& i : k) i = int(rng() % n);

    // 計測外で全挿入キーをソートし、両方式とも途中で再確保しない容量を予約する。
    std::vector<T> keys = a;
    keys.insert(keys.end(), replacement.begin(), replacement.end());
    std::sort(keys.begin(), keys.end());
    keys.erase(std::unique(keys.begin(), keys.end()), keys.end());
    int slots = 2 + B;
    for (int i = 1; i < int(keys.size()); ++i)
        slots += 64 - __builtin_clzll(keys[i] ^ keys[i - 1]);

    auto measure = [&](auto& t) {
        using Clock = std::chrono::steady_clock;
        Result r;
        auto mix = [&](T x) { r.hash = r.hash * 1000000007ULL + x; };
        auto start = Clock::now();
        auto lap = [&](int i) {
            auto end = Clock::now();
            r.ms[i] = std::chrono::duration<double, std::milli>(end - start).count();
            start = end;
        };
        for (T x : a) t.insert(x);
        lap(0);
        for (T x : query) mix(t.min_xor(x));
        lap(1);
        for (T x : query) mix(t.count_less(x));
        lap(2);
        for (int i : k) mix(t.kth_smallest(i));
        lap(3);
        for (int i = 0; i < n; ++i) {
            t.erase(a[i]);
            t.insert(replacement[i]);
        }
        lap(4);
        for (int i = 0; i < n; ++i) mix(t.kth_smallest(i));
        r.capacity = t.memory_bytes();
        return r;
    };
    Result samples[2][3];
    std::uint64_t hash = 0;
    for (int rep = 0; rep < 4; ++rep) {
        for (int j = 0; j < 2; ++j) {
            int id = j ^ (rep & 1);
            Result r;
            if (id) {
                BinaryTrie<T, B> t;
                t.reserve(std::min(n, int(keys.size())));
                r = measure(t);
            } else {
                FlatTrie<T, B> t(slots);
                r = measure(t);
                if (int(t.a.size()) != slots) std::abort();
            }
            if (!rep && !j) hash = r.hash;
            if (hash != r.hash) std::abort();
            if (rep) samples[id][rep - 1] = r;
        }
    }
    for (int id = 0; id < 2; ++id) {
        std::cout << n << ',' << B << ',' << random_bits << ',' << (id ? "compressed" : "flat");
        for (int i = 0; i < 5; ++i) {
            auto& s = samples[id];
            std::array<double, 3> v{s[0].ms[i], s[1].ms[i], s[2].ms[i]};
            std::sort(v.begin(), v.end());
            std::cout << ',' << v[1];
        }
        std::cout << ',' << samples[id][0].capacity << ',' << hash << '\n';
    }
}
} // namespace

int main(int argc, char** argv) {
    int n = argc > 1 ? std::stoi(argv[1]) : 100000;
    if (n < 1 || n > 1000000) return 1;
    std::cout << std::fixed << std::setprecision(3)
              << "n,bits,random_bits,trie,insert_ms,min_xor_ms,rank_ms,kth_ms,replace_ms,capacity_bytes,checksum\n";
    compare<unsigned, 30>(n, 30);
    compare<std::uint64_t, 64>(n, 64);
    compare<std::uint64_t, 64>(n, 12);
}
