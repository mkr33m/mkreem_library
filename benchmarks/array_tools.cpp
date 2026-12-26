// g++ -std=c++17 -O3 -DNDEBUG benchmarks/array_tools.cpp -o arrays && ./arrays
#include "../Algorithm/Inversion.hpp"
#include "../Algorithm/MonotonicStack.hpp"
#include "../Algorithm/RunLengthEncoding.hpp"
#include "../Algorithm/SlidingWindow.hpp"
#include "../DataStructure/SparseTable.hpp"
#include "../String/Grid.hpp"
#include <chrono>
#include <deque>
#include <iostream>
#include <random>

using namespace std;
using Clock = chrono::steady_clock;

template<class F>
long long measure(const char* name, F run) {
    vector<double> ms;
    long long checksum = 0;
    for (int trial = 0; trial < 5; ++trial) {
        auto start = Clock::now();
        checksum += run();
        ms.push_back(chrono::duration<double, milli>(Clock::now() - start).count());
    }
    sort(ms.begin(), ms.end());
    cout << name << ": " << ms[2] << " ms; checksum " << checksum << '\n';
    return checksum;
}

int main() {
    mt19937 rng(817);
    constexpr int n = 300000;
    vector<int> a(n), dense(n);
    for (int& v : a) v = int(rng() & 0x7fffffff);
    for (int& v : dense) v = rng() % n;
    auto total = [](const auto& b) { return accumulate(b.begin(), b.end(), 0LL); };
    for (const auto* input : {&a, &dense}) {
        auto ref = measure("sort+unique+lower_bound", [&] {
            auto v = *input;
            sort(v.begin(), v.end());
            v.erase(unique(v.begin(), v.end()), v.end());
            vector<int> ids;
            ids.reserve(n);
            for (int x : *input) ids.push_back(lower_bound(v.begin(), v.end(), x) - v.begin());
            return total(ids);
        });
        if (measure("compress", [&] { return total(compress(*input)); }) != ref) return 1;
    }
    measure("inversion_count", [&] { return inversion_count(a); });
    measure("prev_greater", [&] { return total(prev_greater(a)); });
    constexpr int k = 1024;
    auto ref = measure("deque min", [&] {
        deque<int> q;
        vector<int> out;
        out.reserve(n - k + 1);
        for (int i = 0; i < n; ++i) {
            if (!q.empty() && q.front() <= i - k) q.pop_front();
            while (!q.empty() && a[q.back()] > a[i]) q.pop_back();
            q.push_back(i);
            if (i >= k - 1) out.push_back(a[q.front()]);
        }
        return total(out);
    });
    if (measure("sliding_min", [&] { return total(sliding_min(a, k)); }) != ref) return 1;
    measure("run_length_encode", [&] { return run_length_encode(a).size(); });
    vector<long long> weights(dense.begin(), dense.end());
    measure("Fenwick linear", [&] { return FenwickTree<long long>(weights).sum(n / 2); });
    measure("Fenwick point updates", [&] {
        FenwickTree<long long> bit(n);
        for (int i = 0; i < n; ++i) bit.add(i, dense[i]);
        return bit.sum(n / 2);
    });
    measure("SparseTable 300k build", [&] {
        return SparseTable<int>(a).all_prod();
    });
    SparseTable<int> st(a);
    measure("SparseTable 300k queries", [&] {
        long long result = 0;
        for (int i = 0; i < n; ++i) result += st.prod(min(i, dense[i]), max(i, dense[i]) + 1);
        return result;
    });
    Grid<char> g(1000, 1000, '.');
    for (int i = 0; i < 1000; ++i) for (int j = 0; j < 1000; ++j)
        if (rng() % 8 == 0) g(i, j) = '#';
    g(0, 0) = g(1, 0) = g(0, 1) = '.';
    measure("Grid BFS 1M cells", [&] {
        auto paths = g.bfs({0, 0}, '#', g.dirs4, false);
        return total(paths.dist);
    });
}
