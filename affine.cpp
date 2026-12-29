// verification-helper: PROBLEM https://judge.yosupo.jp/problem/dynamic_tree_vertex_set_path_composite
#include "../../../DataStructure/LinkCutTree.hpp"
#include "../offline_dynamic_tree/io.hpp"
#include <utility>
#include <vector>

constexpr int mod = 998244353;
constexpr int one = (1ULL << 32) % mod;
constexpr int square = 1LL * one * one % mod;
// 各係数は R = 2^32 倍し、絶対値を mod 未満に保つ。
int reduce(long long v) {
    constexpr unsigned inv = 2u - mod;
    static_assert(inv * mod == 1u);
    int q = int(unsigned(v) * inv);
    return int((v - 1LL * q * mod) >> 32);
}
struct Affine { int a, b; };
Affine make_affine(int a, int b) {
    return {reduce(1LL * a * square), reduce(1LL * b * square)};
}
Affine op(Affine f, Affine g) {
    return {reduce(1LL * g.a * f.a), reduce(1LL * g.a * f.b + 1LL * one * g.b)};
}
Affine e() { return {one, 0}; }

int main() {
    FastIO io;
    io.try_map_input();
    int n, q;
    io.read(n, q);
    TreeInput input(io, 2 * n + 2 * (n - 1) + 4 * q);
    std::vector<Affine> a(n);
    for (auto& f : a) {
        int c = input.next(), d = input.next();
        f = make_affine(c, d);
    }
    std::vector<std::pair<int, int>> edges(n - 1);
    for (auto& [u, v] : edges) { u = input.next(); v = input.next(); }
    LinkCutTree<Affine, op, e> tree(std::move(a), edges);
    while (q--) {
        int t = input.next(), u = input.next(), v = input.next(), x = input.next();
        if (t == 0) {
            input.extend(1);
            int y = input.next();
            tree.cut_unchecked(u, v);
            tree.link_unchecked(x, y);
        } else if (t == 1) {
            tree.set(u, make_affine(v, x));
        } else {
            const auto f = tree.path_prod(u, v);
            int y = reduce(1LL * f.a * x + f.b);
            io.write(y < 0 ? y + mod : y);
        }
    }
}
