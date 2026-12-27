// g++ -std=c++17 -O3 -DNDEBUG benchmarks/occurrence_index.cpp -o bench && ./bench
#include "../Algorithm/OccurrenceIndex.hpp"
#include "../Algorithm/Array.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <random>
#include <unordered_map>
#include <vector>

using namespace std;
using Clock = chrono::steady_clock;
constexpr int n = 200000, q = 200000, runs = 5;

struct Query {
    int l, r, x, k;
};

// ABC248 D で使っていた二分探索を、値から出現位置列を引く方法だけ替えて比較。
template<class Lookup>
struct Manual {
    Lookup lookup;
    int count(int l, int r, int x) const {
        const auto* p = lookup(x);
        if (!p) return 0;
        return int(lower_bound(p->begin(), p->end(), r) - lower_bound(p->begin(), p->end(), l));
    }
    int next(int i, int x) const {
        const auto* p = lookup(x);
        if (!p) return -1;
        auto it = lower_bound(p->begin(), p->end(), i);
        return it == p->end() ? -1 : *it;
    }
    int prev(int i, int x) const {
        const auto* p = lookup(x);
        if (!p) return -1;
        auto it = upper_bound(p->begin(), p->end(), i);
        return it == p->begin() ? -1 : *--it;
    }
    int kth(int x, int k) const {
        const auto* p = lookup(x);
        return p && k < int(p->size()) ? (*p)[k] : -1;
    }
};
template<class F> Manual(F) -> Manual<F>;

static void bench(const char* name, int domain, bool sparse = false) {
    mt19937 rng(1228);
    vector<int> a(n);
    auto value = [&] { return sparse ? int(rng() & 0x7fffffff) : int(rng() % domain); };
    for (int& x : a) x = value();
    vector<Query> queries(q);
    for (int i = 0; i < q; ++i) {
        int l = rng() % n, r = rng() % n;
        if (l > r) swap(l, r);
        int x = i % 2 ? a[rng() % n] : value();
        queries[i] = {l, r + 1, x, int(rng() % (2 * n / domain))};
    }

    double times[3][3][runs];
    array<long long, 2> expected{};
    for (int t = 0; t < runs; ++t) {
        // 実行順を入れ替え、構築・count・next/prev/kth 混合を個別に測る。解放時間は除く。
        for (int j = 0; j < 3; ++j) {
            int id = (t + j) % 3;
            auto start = Clock::now();
            auto measure = [&](const auto& index) {
                auto built = Clock::now();
                array<long long, 2> sums{};
                for (auto [l, r, x, k] : queries) sums[0] += index.count(l, r, x);
                auto counted = Clock::now();
                for (int i = 0; i < q; ++i) {
                    auto [l, r, x, k] = queries[i];
                    if (i % 3 == 0) sums[1] += index.next(l, x);
                    else if (i % 3 == 1) sums[1] += index.prev(r - 1, x);
                    else sums[1] += index.kth(x, k);
                }
                auto done = Clock::now();
                if (!t && !j) expected = sums;
                if (sums != expected) abort();
                using Ms = chrono::duration<double, milli>;
                times[id][0][t] = Ms(built - start).count();
                times[id][1][t] = Ms(counted - built).count();
                times[id][2][t] = Ms(done - counted).count();
            };
            if (id == 0) {
                auto groups = occurrence_positions(a);
                const auto& keys = groups.first;
                measure(Manual{[&](int x) {
                    auto it = lower_bound(keys.begin(), keys.end(), x);
                    return it == keys.end() || *it != x ? nullptr : &groups.second[it - keys.begin()];
                }});
            } else if (id == 1 && !sparse) {
                vector<vector<int>> groups(domain);
                for (int i = 0; i < n; ++i) groups[a[i]].push_back(i);
                measure(Manual{[&](int x) { return &groups[x]; }});
            } else if (id == 1) {
                unordered_map<int, vector<int>> groups;
                groups.reserve(n);
                for (int i = 0; i < n; ++i) groups[a[i]].push_back(i);
                measure(Manual{[&](int x) {
                    auto it = groups.find(x);
                    return it == groups.end() ? nullptr : &it->second;
                }});
            } else {
                measure(OccurrenceIndex(a));
            }
        }
    }
    const char* labels[] = {"positions", sparse ? "hash" : "direct", "index"};
    for (int i = 0; i < 3; ++i) {
        cout << name << '\t' << labels[i];
        for (auto& v : times[i]) {
            sort(begin(v), end(v));
            cout << '\t' << v[runs / 2];
        }
        cout << '\n';
    }
}

int main() {
    cout << fixed << setprecision(3) << "case\tmethod\tbuild_ms\tcount_ms\tmixed_ms\n";
    bench("same", 1);
    bench("letters", 26);
    bench("medium", 512);
    bench("dense", n);
    bench("sparse", n, true);
}
