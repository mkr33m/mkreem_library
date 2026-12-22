// g++ -std=c++17 -O3 -DNDEBUG -Iac-library benchmarks/euler_tour.cpp -o euler_bench
// ./euler_bench [N=200000] [Q=200000] [repeats=3]
#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
#include "../DataStructure/Segtree.hpp"
#include "../Graph/EulerTour.hpp"

namespace {

// 190a848 の EulerTour_Group と同じ構築・辺更新・根からの積。頂点用の領域も確保する。
template <typename S, S (*op)(S, S), S (*e)(), S (*inv)(S)>
struct LegacyGroup {
private:
    int N; // 頂点数
    std::vector<int> in, out;
    std::vector<int> edge_to_vertex;
    Segtree<S, op, e> seg_vertex, seg_edge;
    const Tree<S>& T;

public:
    LegacyGroup(const Tree<S>& T)
        : N(T.size()), in(N, -1), out(N, -1), edge_to_vertex(N - 1, -1),
          seg_vertex(2 * N), seg_edge(2 * N), T(T) {
        struct Frame {
            int v, parent;
            std::size_t next_edge;
        };
        int time = 0, root = T.get_root();
        in[root] = time++;
        std::vector<Frame> stack{{root, -1, 0}};
        while (!stack.empty()) {
            auto& frame = stack.back();
            const auto& adjacent = T[frame.v];
            if (frame.next_edge == adjacent.size()) {
                out[frame.v] = time++;
                if (frame.parent != -1) {
                    seg_edge.set(out[frame.v], inv(seg_edge.get(in[frame.v])));
                }
                stack.pop_back();
                continue;
            }
            const auto& ed = adjacent[frame.next_edge++];
            if (ed.to == frame.parent) {
                continue;
            }
            edge_to_vertex[ed.id] = ed.to;
            in[ed.to] = time++;
            seg_edge.set(in[ed.to], ed.cost);
            stack.push_back({ed.to, frame.v, 0});
        }
    }

    void set_edge(int i, S val) {
        int v = edge_to_vertex[i];
        seg_edge.set(in[v], val);
        seg_edge.set(out[v], inv(val));
    }
    S prod_edge(int v) {
        return seg_edge.prod(0, in[v] + 1);
    }
};

using Value = long long;
Value plus_value(Value a, Value b) { return a + b; }
Value zero() { return 0; }
Value minus_value(Value a) { return -a; }
using Old = LegacyGroup<Value, plus_value, zero, minus_value>;
using Group = EulerTour_Group<Value, plus_value, zero, minus_value>;
using Sum = EulerTourSum<Value>;

struct Workload {
    Tree<Value> tree;
    std::vector<std::pair<int, Value>> updates;
    std::vector<int> queries;

    Workload(int shape, int n, int q) : tree(n) {
        std::mt19937 rng(123456789);
        for (int i = 1; i < n; ++i) {
            const int random_parent = static_cast<int>(rng() % i);
            int parent = shape == 0 ? 0 : shape == 1 ? i - 1 : shape == 2 ? (i - 1) / 2 : random_parent;
            tree.add_edge(parent, i, 1 + rng() % 1000000);
        }
        updates.reserve(q);
        queries.reserve(q);
        for (int i = 0; i < q; ++i) {
            int edge = static_cast<int>(rng() % (n - 1));
            updates.emplace_back(edge, 1 + rng() % 1000000);
            queries.push_back(static_cast<int>(rng() % n));
        }
    }
};

using Clock = std::chrono::steady_clock;
using Times = std::array<double, 3>;

Clock::time_point stamp() {
    std::atomic_signal_fence(std::memory_order_seq_cst);
    auto t = Clock::now();
    std::atomic_signal_fence(std::memory_order_seq_cst);
    return t;
}

double millis(Clock::time_point a, Clock::time_point b) {
    return std::chrono::duration<double, std::milli>(b - a).count();
}

template <typename Tour>
std::pair<Times, std::uint64_t> measure(const Workload& w) {
    auto a = stamp();
    Tour tour(w.tree);
    auto b = stamp();
    std::uint64_t hash = 0;
    auto mix = [&](Value x) { hash = hash * 1000000007ULL + static_cast<std::uint64_t>(x); };
    for (int i = 0; i < 64; ++i) mix(tour.prod_edge(w.queries[i % w.queries.size()]));
    auto c = stamp();
    for (const auto& [i, x] : w.updates) tour.set_edge(i, x);
    auto d = stamp();
    for (int v : w.queries) mix(tour.prod_edge(v));
    auto f = stamp();
    return {{millis(a, b), millis(c, d), millis(d, f)}, hash};
}

} // namespace

int main(int argc, char** argv) {
    int n = argc > 1 ? std::stoi(argv[1]) : 200000;
    int q = argc > 2 ? std::stoi(argv[2]) : 200000;
    int repeats = argc > 3 ? std::stoi(argv[3]) : 3;
    if (n < 2 || n > (1 << 29) || q < 1 || repeats < 1 || repeats > 101 || repeats % 2 == 0) {
        std::cerr << "Expected 2 <= N <= 2^29, Q >= 1, odd repeat count in [1,101]\n";
        return 1;
    }

    const char* shapes[] = {"star", "chain", "binary", "random"};
    const char* names[] = {"legacy", "group", "sum"};
    std::cout << "N=" << n << " Q=" << q << " median of " << repeats << " runs\n"
              << "shape implementation build_ms set_edge_ms prod_edge_ms checksum\n"
              << std::fixed << std::setprecision(3);
    for (int shape = 0; shape < 4; ++shape) {
        const Workload w(shape, n, q);
        std::array<std::array<std::vector<double>, 3>, 3> results;
        std::uint64_t expected = 0;
        // 予備計測は除外し、実装の順を毎回入れ替える。
        for (int run = 0; run <= repeats; ++run) {
            for (int i = 0; i < 3; ++i) {
                int k = (i + run) % 3;
                auto [times, hash] = k == 0 ? measure<Old>(w) : k == 1 ? measure<Group>(w) : measure<Sum>(w);
                if (run == 0 && i == 0) expected = hash;
                if (hash != expected) throw std::runtime_error("Euler tour checksum mismatch");
                if (run > 0) {
                    for (int t = 0; t < 3; ++t) results[k][t].push_back(times[t]);
                }
            }
        }
        for (int k = 0; k < 3; ++k) {
            std::cout << shapes[shape] << ' ' << names[k];
            for (auto& samples : results[k]) {
                std::sort(samples.begin(), samples.end());
                std::cout << ' ' << samples[repeats / 2];
            }
            std::cout << ' ' << expected << '\n';
        }
    }
}
