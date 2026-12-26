// g++ -std=c++17 -O3 -DNDEBUG -Iac-library tests/perf_LazySegtree.cpp -o lazy
// ./lazy で愚直比較、./lazy --bench で経路の計数と予備比較用の時間を出力する。
#include "../DataStructure/LazySegtree.hpp"
#include <atcoder/modint>
#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <numeric>
#include <random>
#include <string_view>
#include <vector>

namespace {
using Mint = atcoder::modint998244353;
#define CHECK(x) do { if (!(x)) { std::cerr << __LINE__ << ": " #x "\n"; std::abort(); } } while (false)

void check_ranges() {
    std::mt19937 rng(291391);
    for (int n : {0, 1, 2, 3, 7, 8, 9, 16, 31, 32, 33, 65, 127, 256, 301}) {
        RangeAffineSum<Mint> affine(n, 1);
        RangeFlip flip(n);
        std::vector<Mint> a(n, 1);
        std::vector<int> bits(n);
        auto update = [&](int l, int r) {
            Mint x = rng() % 5, y = rng();
            affine.apply(l, r, x, y);
            int f = rng() % 4;
            if (f < 2) flip.flip(l, r);
            else flip.assign(l, r, f - 2);
            for (int i = l; i < r; ++i) {
                a[i] = x * a[i] + y;
                bits[i] = f < 2 ? 1 - bits[i] : f - 2;
            }
        };
        auto check = [&](int l, int r) {
            CHECK(affine.sum(l, r) == std::accumulate(a.begin() + l, a.begin() + r, Mint(0)));
            const auto p = flip.prod(l, r);
            int ones = 0, prefix[2]{}, run[2]{}, best[2]{};
            long long inv = 0;
            for (int i = l; i < r; ++i) {
                const int b = bits[i];
                if (!b) inv += ones;
                ones += b;
                if (prefix[b] == i - l) ++prefix[b];
                run[1 - b] = 0;
                best[b] = std::max(best[b], ++run[b]);
            }
            CHECK(p.len == r - l && p.ones == ones && p.inversions == inv);
            for (int b : {0, 1}) {
                CHECK(p.prefix[b] == prefix[b] && p.suffix[b] == run[b] && p.longest[b] == best[b]);
            }
        };
        // 根の遅延を残したまま、整列した部分木・片側だけが揃う区間も網羅する。
        if (n <= 33) {
            for (int l = 0; l <= n; ++l) for (int r = l; r <= n; ++r) {
                update(0, n);
                update(l, r);
                check(0, n);
                check(l, r);
                check(0, l);
                check(r, n);
            }
        }
        for (int i = 0; i < 4000; ++i) {
            int l = rng() % (n + 1), r = rng() % (n + 1);
            if (l > r) std::swap(l, r);
            if (rng() & 1) r = std::min(n, l + int(rng() % 9));
            if (rng() % 3) update(l, r);
            else check(l, r);
        }
        for (int i = 0; i < n; ++i) check(i, i + 1);
    }
    std::cout << "LazySegtree ok\n";
}

// 遅延を残さない作用で push の判定回数と pull の位置を計測。構築は計数外。
struct Probe {
    struct Node { int start = 0, len = 0; };
    using Tag = unsigned char;
    static inline int l, r, pushes, common, left, right;
    static Node leaf(int i) { return {i, 1}; }
    static bool idle(bool f) { pushes += !f; return !f; }
    static void apply(Node&, bool) {}
    static void compose(Tag&, bool) {}
    static Node merge(Node a, Node b) {
        a.len += b.len;
        if (a.start > l) ++right;
        else if (a.start + a.len < r) ++left;
        else ++common;
        return a;
    }
};
struct ProbeTree : lazy_segtree_detail::Tree<Probe> {
    explicit ProbeTree(int n) : Tree(n, [](int i) { return i; }) {}
    void count(int l, int r) {
        Probe::l = l;
        Probe::r = r;
        update(l, r, true);
    }
};

struct Query { int l, r, op, a, b; };

template <class F>
void measure(const char* name, const std::vector<Query>& queries, F run) {
    unsigned long long sum = 0;
    auto start = std::chrono::steady_clock::now();
    for (const auto& q : queries) sum += run(q);
    auto elapsed = std::chrono::steady_clock::now() - start;
    std::cout << ' ' << name << '=' << std::chrono::duration_cast<std::chrono::milliseconds>(elapsed).count()
              << "ms/" << sum;
}

void bench(int n, std::string_view mode) {
    std::mt19937 rng(756413);
    std::vector<Query> queries(120000);
    for (auto& q : queries) {
        int l = rng() % n, r = rng() % n;
        if (mode == "short" || (mode == "mixed" && (rng() & 1))) {
            r = std::min(n, l + 1 + r % 32);
        } else {
            if (l > r) std::swap(l, r);
            ++r;
        }
        q = {l, r, int(rng() % 4), int(rng() % 998244353), int(rng() % 998244353)};
    }
    std::cout << n << ' ' << mode;
    {
        ProbeTree probe(n);
        Probe::pushes = Probe::common = Probe::left = Probe::right = 0;
        for (auto q : queries) probe.count(q.l, q.r);
        CHECK(Probe::pushes == Probe::common + Probe::left + Probe::right);
        std::cout << " push=" << Probe::pushes << " pull(common/left/right)="
                  << Probe::common << '/' << Probe::left << '/' << Probe::right;
    }
    RangeAffineSum<Mint> affine(n, 1);
    measure("affine", queries, [&](Query q) {
        if (q.op < 2) { affine.apply(q.l, q.r, q.a, q.b); return 0u; }
        return affine.sum(q.l, q.r).val();
    });
    RangeFlip flip(n);
    measure("flip", queries, [&](Query q) -> long long {
        if (q.op < 2) { flip.flip(q.l, q.r); return 0; }
        return q.op == 2 ? flip.inversions(q.l, q.r) : flip.longest(q.l, q.r);
    });
    RangeAddSetSum<> add(n);
    measure("add-set", queries, [&](Query q) -> long long {
        if (q.op == 0) add.add(q.l, q.r, q.a);
        else if (q.op == 1) add.assign(q.l, q.r, q.b);
        else return add.sum(q.l, q.r);
        return 0;
    });
    std::cout << '\n';
}
} // namespace

int main(int argc, char** argv) {
    if (argc == 1) check_ranges();
    else if (argc == 2 && std::string_view(argv[1]) == "--bench") {
        for (auto mode : {"short", "wide", "mixed"}) bench(200000, mode);
        bench(1 << 17, "mixed");
    } else return 1;
}
