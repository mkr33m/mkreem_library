#include "../DataStructure/CompressedSegtree.hpp"
#include <algorithm>
#include <chrono>
#include <climits>
#include <cstdint>
#include <iostream>
#include <limits>
#include <map>
#include <random>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace {
using I = long long;
using U = std::uint64_t;
struct Affine {
    unsigned a, b;
};
bool operator==(Affine f, Affine g) { return f.a == g.a && f.b == g.b; }
Affine identity() { return {1, 0}; }
Affine compose(Affine f, Affine g) {
    constexpr unsigned mod = 998244353;
    return {unsigned(U(g.a) * f.a % mod), unsigned((U(g.a) * f.b + g.b) % mod)};
}
using Tree = CompressedSegtree<Affine, compose, identity>;

void check(bool ok) {
    if (!ok) throw std::runtime_error("CompressedSegtree mismatch");
}

template <class Coord>
void check_coords(std::vector<Coord> a) {
    CompressedSegtree<Affine, compose, identity, Coord> seg(a);
    std::sort(a.begin(), a.end());
    a.erase(std::unique(a.begin(), a.end()), a.end());
    check(seg.size() == int(a.size()));
    for (int i = 0; i < seg.size(); ++i) {
        check(seg.point(i) == a[i] && seg.id(a[i]) == i);
        check(seg.lower_bound(a[i]) == i && seg.upper_bound(a[i]) == i + 1);
    }
}

void regression() {
    std::mt19937_64 rng(28571);
    for (int n : {511, 512, 513, 65537}) {
        std::vector<U> wide(n);
        std::vector<int> narrow(n);
        std::vector<signed char> bytes(n);
        for (int i = 0; i < n; ++i) {
            wide[i] = rng();
            narrow[i] = int(rng() % 65537) - 32768;
            bytes[i] = static_cast<signed char>(int(rng() % 256) - 128);
        }
        wide[0] = std::numeric_limits<U>::max();
        wide[1] = 0;
        check_coords(wide);
        check_coords(narrow);
        check_coords(bytes);
        std::sort(narrow.begin(), narrow.end());
        check_coords(narrow);
        std::reverse(narrow.begin(), narrow.end());
        check_coords(narrow);
        std::fill(wide.begin(), wide.end(), 0);
        check_coords(wide);
    }
    auto value = [&] { return Affine{unsigned(rng() % 100), unsigned(rng() % 100)}; };
    for (int n : {0, 1, 2, 63, 64, 65, 511, 512, 513, 4096, 32768}) {
        std::vector<I> coords;
        std::vector<std::pair<I, Affine>> init;
        std::map<I, Affine> ref;
        for (int i = 0; i < n; ++i) {
            I x = i == 0 ? LLONG_MIN : i == 1 ? LLONG_MAX : 11 * (I(rng() % 201) - 100);
            coords.push_back(x);
            init.emplace_back(x, value());
            auto& f = ref.emplace(x, identity()).first->second;
            f = compose(f, init.back().second);
        }
        Tree seg(init), blank(coords);
        for (auto [x, f] : init) blank.add(x, f);
        check(seg.size() == int(ref.size()) && blank.size() == seg.size());
        for (auto [x, f] : ref) check(seg.get(x) == f && blank.get(x) == f);
        auto key = [&] {
            if (n && rng() % 2) return coords[rng() % n];
            return I(rng() % 2401) - 1200;
        };
        for (int step = 0; step < 1200; ++step) {
            if (n) {
                I x = coords[rng() % n];
                Affine v = value();
                if (rng() % 2) {
                    seg.set(x, v);
                    blank.set(x, v);
                    ref[x] = v;
                } else {
                    seg.add(x, v);
                    blank.add(x, v);
                    ref[x] = compose(ref[x], v);
                }
            }
            I l = key(), r = step % 7 ? key() : l;
            if (r < l) std::swap(l, r);
            Affine expected = identity();
            for (auto it = ref.lower_bound(l); it != ref.end() && it->first < r; ++it)
                expected = compose(expected, it->second);
            check(seg.prod(l, r) == expected && blank.prod(l, r) == expected);
            const auto it = ref.find(l);
            check(seg.get(l) == (it == ref.end() ? identity() : it->second));
            check(blank.contains(l) == (it != ref.end()));
        }
    }
}

// 乱数生成、照合、破棄を時間に含めない。各入力で構築と操作を別々に測る。
void benchmark(const std::string& shape, int n, bool build_only) {
    std::mt19937_64 rng(28571);
    std::vector<I> coords(n);
    std::vector<std::pair<I, Affine>> init;
    init.reserve(n);
    for (int i = 0; i < n; ++i) {
        I x = I(rng() % 1000000000) - 500000000;
        if (shape == "wide") x = I(rng() >> 1) - (1LL << 62);
        if (shape == "dense") x = I(rng() % n);
        if (shape == "sorted") x = 1000000007LL * i - 100000000000000LL;
        if (shape == "reverse") x = -I(i) * 17;
        coords[i] = x;
        init.emplace_back(x, Affine{unsigned(i + 2), unsigned(i + 1)});
    }
    struct Query { I x, l, r; };
    std::vector<Query> queries(build_only ? 0 : n);
    for (auto& q : queries) {
        q = {coords[rng() % n], coords[rng() % n], coords[rng() % n]};
        if (q.r < q.l) std::swap(q.l, q.r);
        ++q.r;
    }
    using Clock = std::chrono::steady_clock;
    using Ms = std::chrono::duration<double, std::milli>;
    const auto t0 = Clock::now();
    Tree blank(coords);
    const auto t1 = Clock::now();
    Tree seg(init);
    const auto t2 = Clock::now();
    check(blank.size() == seg.size());
    U hash = 0;
    for (int i = 0; i < seg.size(); ++i) {
        check(blank.point(i) == seg.point(i));
        hash = hash * 31 + U(blank.point(i)) + seg.get_by_id(i).b;
    }
    std::cout << shape << " n=" << n << " coords_ms=" << Ms(t1 - t0).count()
              << " init_ms=" << Ms(t2 - t1).count();
    if (!build_only) {
        U by_id = hash;
        const auto t3 = Clock::now();
        for (int i = 0; i < n; ++i) blank.set(queries[i].x, init[i].second);
        const auto t4 = Clock::now();
        for (auto q : queries) {
            const auto f = blank.prod(q.l, q.r);
            hash = hash * 31 + f.b + (U(f.a) << 32);
        }
        const auto t5 = Clock::now();

        // 初期値つきで作った木をリセットし、同じ操作を事前変換した ID でも照合する。
        seg.clear();
        for (auto& q : queries) q = {seg.id(q.x), seg.lower_bound(q.l), seg.lower_bound(q.r)};
        const auto t6 = Clock::now();
        for (int i = 0; i < n; ++i) seg.set_by_id(int(queries[i].x), init[i].second);
        const auto t7 = Clock::now();
        for (auto q : queries) {
            const auto f = seg.prod_by_id(int(q.l), int(q.r));
            by_id = by_id * 31 + f.b + (U(f.a) << 32);
        }
        const auto t8 = Clock::now();
        check(hash == by_id);
        std::cout << " set_ms=" << Ms(t4 - t3).count() << " prod_ms=" << Ms(t5 - t4).count()
                  << " set_id_ms=" << Ms(t7 - t6).count() << " prod_id_ms=" << Ms(t8 - t7).count();
    }
    std::cout << " checksum=" << hash << '\n';
}
} // namespace

int main(int argc, char** argv) {
    if (argc == 1) regression();
    else if (argc <= 3) {
        const std::string mode = argv[1];
        if (mode != "--bench" && mode != "--build") return 1;
        int n = argc == 3 ? std::stoi(argv[2]) : 200000;
        if (n < 1 || n > 1000000) return 1;
        for (const char* shape : {"random", "wide", "dense", "sorted", "reverse"})
            benchmark(shape, n, mode == "--build");
    } else return 1;
}
