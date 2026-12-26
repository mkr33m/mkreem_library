// g++ -std=c++17 -O3 -DNDEBUG benchmarks/static_rmq.cpp -o rmq && ./rmq
#include "../DataStructure/SparseTable.hpp"
#include "../DataStructure/StaticRMQ.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <iostream>
#include <random>
#include <utility>
#include <vector>

using namespace std;
using Clock = chrono::steady_clock;
using Query = pair<int, int>;
using Samples = array<vector<double>, 3>;

template<class Table>
long long measure(vector<int> a, const vector<Query>& queries, Samples& samples, bool warmup) {
    auto start = Clock::now();
    Table t(move(a));
    auto built = Clock::now();
    long long sum = 0;
    for (auto [l, r] : queries) sum += t.prod(l, r);
    auto end = Clock::now();
    if (!warmup) {
        auto ms = [](auto d) { return chrono::duration<double, milli>(d).count(); };
        samples[0].push_back(ms(built - start));
        samples[1].push_back(ms(end - built));
        samples[2].push_back(ms(end - start));
    }
    return sum;
}

int main() {
    constexpr int n = 500000, q = 500000;
    mt19937 rng(20261226);
    vector<int> a(n);
    for (int& x : a) x = int(rng() >> 2);
    for (int limit : {0, 8, 256}) {
        vector<Query> queries(q);
        for (auto& [l, r] : queries) {
            l = rng() % n;
            if (limit) r = min(n, l + 1 + int(rng() % limit));
            else {
                r = rng() % n;
                if (l > r) swap(l, r);
                ++r;
            }
        }
        Samples samples[2];
        long long sums[2];
        for (int trial = 0; trial <= 11; ++trial) {
            for (int i : {trial % 2, 1 - trial % 2}) {
                if (i == 0) sums[i] = measure<SparseTable<int>>(a, queries, samples[i], trial == 0);
                else sums[i] = measure<StaticRMQ<int>>(a, queries, samples[i], trial == 0);
            }
            if (sums[0] != sums[1]) return 1;
        }
        cout << "max length " << (limit ? limit : n) << "  checksum " << sums[0] << '\n';
        cout << "             build, queries, total (median ms)\n";
        for (int i : {0, 1}) {
            cout << (i ? "StaticRMQ   " : "SparseTable ");
            for (auto& times : samples[i]) {
                sort(times.begin(), times.end());
                cout << ' ' << times[times.size() / 2];
            }
            cout << '\n';
        }
    }
}
