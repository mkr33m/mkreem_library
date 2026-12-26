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
    for (int limit : {0, 8, 64, 256}) {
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
        using Run = decltype(&measure<SparseTable<int>>);
        const Run run[] = {measure<SparseTable<int>>, measure<StaticRMQ<int, 16>>,
                           measure<StaticRMQ<int, 32>>, measure<StaticRMQ<int>>,
                           measure<StaticRMQ<int, 128>>, measure<StaticRMQ<int, 256>>};
        const char* labels[] = {"SparseTable", "RMQ 16     ", "RMQ 32     ", "RMQ 64     ",
                                "RMQ 128    ", "RMQ 256    "};
        constexpr int count = int(sizeof(run) / sizeof(run[0]));
        Samples samples[count];
        long long sums[count];
        for (int trial = 0; trial <= 11; ++trial) {
            for (int j = 0; j < count; ++j) {
                int i = (j + trial) % count;
                sums[i] = run[i](a, queries, samples[i], trial == 0);
            }
            for (int i = 1; i < count; ++i) if (sums[i] != sums[0]) return 1;
        }
        cout << "max length " << (limit ? limit : n) << "  checksum " << sums[0] << '\n';
        cout << "             build, queries, total (median ms)\n";
        for (int i = 0; i < count; ++i) {
            cout << labels[i];
            for (auto& times : samples[i]) {
                sort(times.begin(), times.end());
                cout << ' ' << times[times.size() / 2];
            }
            cout << '\n';
        }
    }
}
