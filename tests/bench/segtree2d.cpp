// g++ -std=c++17 -O3 -DNDEBUG tests/bench/segtree2d.cpp -o bench && ./bench
#include "../../DataStructure/Segtree2D.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <random>
#include <stdexcept>
#include <vector>

namespace {
using Value = long long;
Value plus_op(Value a, Value b) { return a + b; }
Value zero() { return 0; }
using Compact = Segtree2D<Value, plus_op, zero>;

// 比較用。両辺を 2 冪に切り上げ、1 本の配列に格納する通常の反復型。
class Padded {
    static int round_up(int n) {
        int m = 1;
        while (m < n) m *= 2;
        return m;
    }
    int h, w;
    std::vector<Value> a;
    int row(int x) const { return x * 2 * w; }

public:
    template<class Cell>
    Padded(int n, int m, Cell cell) : h(round_up(n)), w(round_up(m)), a(4 * h * w) {
        for (int i = 0; i < n; ++i) {
            int p = row(i + h);
            for (int j = 0; j < m; ++j) a[p + j + w] = cell(i, j);
            for (int j = w - 1; j; --j) a[p + j] = a[p + j * 2] + a[p + j * 2 + 1];
        }
        for (int i = h - 1; i; --i)
            for (int j = 1; j < w * 2; ++j)
                a[row(i) + j] = a[row(i * 2) + j] + a[row(i * 2 + 1) + j];
    }

    Value prod(int t, int b, int l, int r) const {
        Value ans = 0;
        auto visit = [&](int i) {
            int p = row(i);
            for (int j = l + w, k = r + w; j < k; j /= 2, k /= 2) {
                if (j & 1) ans += a[p + j++];
                if (k & 1) ans += a[p + --k];
            }
        };
        for (t += h, b += h; t < b; t /= 2, b /= 2) {
            if (t & 1) visit(t++);
            if (b & 1) visit(--b);
        }
        return ans;
    }

    void add(int x, int y, Value v) {
        for (int i = x + h; i; i /= 2)
            for (int j = y + w; j; j /= 2) a[row(i) + j] += v;
    }
    void set(int x, int y, Value v) {
        for (int i = x + h; ; i /= 2) {
            int p = row(i);
            a[p + y + w] = v;
            for (int j = (y + w) / 2; j; j /= 2)
                a[p + j] = a[p + 2 * j] + a[p + 2 * j + 1];
            if (i == 1) break;
            v += a[row(i ^ 1) + y + w];
        }
    }
};

constexpr int queries = 100000, runs = 5;
struct Update { int i, j, v; };
enum class Kind { Prod, Set, Add };
struct Result { double ms; std::uint64_t checksum; };

struct Workload {
    int h, w;
    std::vector<int> initial;
    std::vector<GridRect> rects;
    std::vector<Update> updates;

    Workload(int h, int w) : h(h), w(w), initial(h * w), rects(queries), updates(queries) {
        std::mt19937 rng(20261223);
        auto pick = [&](int n) { return int(rng() % n); };
        for (int& v : initial) v = pick(1000000);
        for (auto& [t, b, l, r] : rects) {
            t = pick(h), b = pick(h), l = pick(w), r = pick(w);
            if (t > b) std::swap(t, b);
            if (l > r) std::swap(l, r);
            ++b;
            ++r;
        }
        for (auto& q : updates) q = {pick(h), pick(w), 1 + pick(1000000)};
    }

    template<class Tree, Kind kind>
    Result measure() const {
        using Clock = std::chrono::steady_clock;
        Tree tree(h, w, [&](int i, int j) { return initial[i * w + j]; });
        std::uint64_t checksum = 0;
        auto fold = [&](GridRect q) {
            checksum = checksum * 1000003 + tree.prod(q.top, q.bottom, q.left, q.right);
        };
        const auto begin = Clock::now();
        if constexpr (kind == Kind::Prod) {
            for (auto q : rects) fold(q);
        } else {
            for (auto [i, j, v] : updates) {
                if constexpr (kind == Kind::Set) tree.set(i, j, v);
                else tree.add(i, j, v);
            }
        }
        const auto end = Clock::now();
        // 更新結果の照合は計測外。
        if constexpr (kind != Kind::Prod) {
            fold({0, h, 0, w});
            for (int i = 0; i < 1024; ++i) fold(rects[i]);
        }
        return {std::chrono::duration<double, std::milli>(end - begin).count(), checksum};
    }

    template<Kind kind>
    void compare(const char* name) const {
        std::array<double, runs> padded{}, compact{};
        std::uint64_t checksum = 0;
        // 最初の 1 回を除き、実行順を入れ替えながら中央値を取る。
        for (int i = 0; i <= runs; ++i) {
            Result a{}, b{};
            if (i % 2 == 0) a = measure<Padded, kind>();
            b = measure<Compact, kind>();
            if (i % 2 != 0) a = measure<Padded, kind>();
            if (a.checksum != b.checksum || (i && checksum != b.checksum))
                throw std::runtime_error("checksum mismatch");
            checksum = b.checksum;
            if (i) padded[i - 1] = a.ms, compact[i - 1] = b.ms;
        }
        std::sort(padded.begin(), padded.end());
        std::sort(compact.begin(), compact.end());
        const double a = padded[runs / 2], b = compact[runs / 2];
        std::cout << h << 'x' << w << ' ' << name << ' ' << a << ' ' << b << ' ' << a / b
                  << ' ' << checksum << '\n';
    }
};

void bench(int h, int w) {
    Workload work(h, w);
    work.compare<Kind::Prod>("prod");
    work.compare<Kind::Set>("set");
    work.compare<Kind::Add>("add");
}
} // namespace

int main() {
    std::cout << std::fixed << std::setprecision(2)
              << queries << " operations, median of " << runs << " runs, excluding build\n"
              << "size op padded_ms compact_ms speedup checksum\n";
    bench(513, 769);
    bench(1024, 1024);
    bench(1000, 1000);
}
