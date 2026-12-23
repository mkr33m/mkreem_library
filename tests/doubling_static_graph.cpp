#include "../Graph/FunctionalGraphGroup.hpp"
#include "../Graph/FunctionalGraphMonoid.hpp"
#include <cassert>
#include <numeric>
#include <random>

namespace {
std::vector<int> next_vertex;
int operations;

// Check every intermediate combination, including preprocessing. In particular,
// concatenating adjacent *array* segments across chains must never be needed.
struct Walk {
    int first, last;
    std::uint64_t length;
    Walk() = delete;
    Walk(int f, int l, std::uint64_t n) : first(f), last(l), length(n) {}
};

Walk concat(Walk a, Walk b) {
    ++operations;
    if (!a.length) return b;
    if (!b.length) return a;
    assert(next_vertex[a.last] == b.first);
    return {a.first, b.last, a.length + b.length};
}
Walk empty_walk() { return {-1, -1, 0}; }

using K = std::uint64_t;
K add(K x, K y) { return x + y; }
K zero() { return 0; }
K inverse(K x) { return 0 - x; }

int sum_int(int x, int y) { return x + y; }
int zero_int() { return 0; }

void check_graphs() {
    FunctionalGraphMonoid<int, sum_int, zero_int> reused({2, 0, 1}, {9, 8, 7});
    const auto& cycle = reused.graph().get_cycle(0);
    reused.build(cycle, cycle);
    assert(reused.jump(1, 3) == std::make_pair(2, 5));
    std::mt19937_64 rng(3210745);
    FunctionalGraphMonoid<Walk, concat, empty_walk> mon;
    FunctionalGraphGroup<K, add, zero, inverse> group;
    for (int n : {1, 2, 35, 1023, 1024, 1025, 4099, 31, 0}) {
        for (int shape = 0; shape < 4; ++shape) {
            std::vector<int> label(n);
            std::iota(label.begin(), label.end(), 0);
            std::shuffle(label.begin(), label.end(), rng);
            next_vertex.resize(n);
            std::vector<Walk> values;
            for (int i = 0; i < n; ++i) {
                int parent = 0;
                if (shape == 0) parent = (i + 1) % n;
                if (shape == 1) parent = i ? (i - 1) / 2 : 0;
                if (shape == 2) parent = i ? i - 1 : n / 3;
                if (shape == 3) parent = i < n / 2 ? i : i - n / 2;
                next_vertex[label[i]] = label[parent];
                values.emplace_back(i, i, 1);
            }
            operations = 0;
            mon.build(next_vertex, values);
            assert(operations <= 3 * n);
            group.build(next_vertex, std::vector<K>(n, 1));
            assert(mon.size() == n && group.size() == n);
            if (!n) continue;
            const auto& fg = mon.graph();
            for (int q = 0; q < 500; ++q) {
                int v = rng() % n;
                int steps = rng() % (2 * n + 1);
                std::vector<int> path{v};
                for (int j = 0; j < steps; ++j) path.push_back(next_vertex[path.back()]);
                int l = rng() % (steps + 1);
                auto [u, result] = mon.jump(v, steps);
                assert(u == path.back() && result.length == K(steps));
                assert(group.jump(v, steps) == std::make_pair(u, K(steps)));
                assert(fg.jump(v, steps) == u && group.prod(v, l, steps) == K(steps - l));
                Walk range = mon.prod(v, l, steps);
                assert(range.length == K(steps - l));
                if (l < steps) {
                    assert(range.first == path[l]);
                    assert(range.last == path[steps - 1]);
                }
                auto [dest, walk] = mon.jump(v, UINT64_MAX);
                assert(walk.first == v && walk.length == UINT64_MAX);
                assert(dest == next_vertex[walk.last]);
                assert(group.jump(v, UINT64_MAX) == std::make_pair(dest, K(UINT64_MAX)));
            }
        }
    }
}
} // namespace

int main() {
    check_graphs();
}
