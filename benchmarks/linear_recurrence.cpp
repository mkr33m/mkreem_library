// g++ -std=c++17 -I"$ACL_INCLUDE_DIR" -O3 -DNDEBUG benchmarks/linear_recurrence.cpp -o bench
// ./bench [--sum] [次数...]
#include "../Math/LinearRecurrence.hpp"
#include <atcoder/convolution>
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <random>
#include <string>
#include <vector>

using namespace std;
using Mint = atcoder::modint998244353;
using Poly = vector<Mint>;

// 上位ビットから二乗と x 倍を繰り返す。二乗では対称な積を共有する。
static Mint kitamasa(const Poly& a, const Poly& c, uint64_t n) {
    int d = int(c.size()), shift = 0;
    uint64_t k = n;
    while (k >= uint64_t(d)) k >>= 1, ++shift;
    Poly p(d), t(2 * d);
    p[k] = 1;
    while (shift) {
        int bit = (n >> --shift) & 1;
        fill(t.begin(), t.end(), Mint(0));
        for (int i = 0; i < d; ++i) {
            t[2 * i + bit] += p[i] * p[i];
            Mint twice = p[i] + p[i];
            for (int j = 0; j < i; ++j) t[i + j + bit] += twice * p[j];
        }
        for (int i = 2 * d - 2 + bit; i >= d; --i)
            for (int j = 0; j < d; ++j) t[i - 1 - j] += t[i] * c[j];
        copy_n(t.begin(), d, p.begin());
    }
    Mint ans = 0;
    for (int i = 0; i < d; ++i) ans += p[i] * a[i];
    return ans;
}

// 各段で ACL の convolution を 2 回呼ぶ Bostan–Mori 法。
static Mint bostan_mori(const Poly& a, const Poly& c, uint64_t n) {
    int d = int(c.size());
    Poly q(d + 1);
    q[0] = 1;
    for (int i = 0; i < d; ++i) q[i + 1] = -c[i];
    auto p = atcoder::convolution(a, q);
    p.resize(d);
    for (; n; n >>= 1) {
        auto neg = q;
        for (int i = 1; i <= d; i += 2) neg[i] = -neg[i];
        auto u = atcoder::convolution(p, neg);
        auto v = atcoder::convolution(q, neg);
        for (int i = 0; i < d; ++i) p[i] = u[2 * i + (n & 1)];
        for (int i = 0; i <= d; ++i) q[i] = v[2 * i];
    }
    return p[0];
}

static void benchmark(int d, bool sum) {
    mt19937 rng(1729 + d);
    Poly a(d), c(d);
    for (auto& x : a) x = rng();
    for (auto& x : c) x = rng();
    auto run = [&](int id, uint64_t n) {
        if (id == 0) {
            if (sum) return LinearRecurrence<Mint>(a, c).prefix_sum(n);
            return linear_recurrence(a, c, n);
        }
        auto reference = id == 1 ? bostan_mori : kitamasa;
        if (!sum) return reference(a, c, n);
        // S[n] = a[0] + ... + a[n-1] には元の特性多項式に (x-1) を掛けたものを使う。
        Poly s(d + 1), b(d + 1);
        b[0] = 1;
        for (int i = 0; i < d; ++i) {
            s[i + 1] = s[i] + a[i];
            b[i] += c[i];
            b[i + 1] -= c[i];
        }
        return reference(s, b, n);
    };

    int methods = d <= 512 ? 3 : 2;
    int reps = max(1, 16384 / (d * min(d, 128)));
    int rounds = d >= 4096 ? 3 : 9;
    constexpr uint64_t n = 1000000000000000000ULL;
    vector<Poly> ans(methods, Poly(reps));
    vector<vector<double>> times(methods);
    for (int r = 0; r < rounds; ++r) {
        for (int k = 0; k < methods; ++k) {
            int id = (r + k) % methods;
            auto start = chrono::steady_clock::now();
            for (int i = 0; i < reps; ++i) ans[id][i] = run(id, n - i);
            auto elapsed = chrono::steady_clock::now() - start;
            times[id].push_back(chrono::duration<double, micro>(elapsed).count() / reps);
        }
        for (int id = 1; id < methods; ++id) {
            if (ans[0] != ans[id]) {
                cerr << "mismatch: d=" << d << ", method=" << id << '\n';
                abort();
            }
        }
    }
    cout << d;
    for (auto& t : times) {
        sort(t.begin(), t.end());
        cout << '\t' << t[rounds / 2];
    }
    cout << endl;
}

int main(int argc, char** argv) {
    bool sum = false;
    vector<int> orders;
    for (int i = 1; i < argc; ++i) {
        if (string(argv[i]) == "--sum") sum = true;
        else {
            int d = stoi(argv[i]);
            if (d < 1 || d > 1000000) return 1;
            orders.push_back(d);
        }
    }
    if (orders.empty()) orders = {2, 8, 16, 32, 63, 64, 65, 96, 127, 128, 129,
                                  192, 256, 512, 1024, 4096, 10000, 100000};
    cout << (sum ? "prefix_sum" : "nth") << " (median us)\n"
         << "d\tlibrary\tACL-BM\tKitamasa (d<=512)\n" << fixed << setprecision(3);
    for (int d : orders) benchmark(d, sum);
}
