// verification-helper: PROBLEM https://judge.yosupo.jp/problem/dynamic_tree_vertex_add_path_sum
#include "../../../DataStructure/LinkCutTree.hpp"
#include "../offline_dynamic_tree/io.hpp"
#include <utility>
#include <vector>

int main() {
    FastIO io;
    io.try_map_input();
    int n, q;
    io.read(n, q);
    TreeInput input(io, n + 2 * (n - 1) + 3 * q);
    std::vector<long long> a(n);
    for (auto& x : a) x = input.next();
    std::vector<std::pair<int, int>> edges(n - 1);
    for (auto& [u, v] : edges) { u = input.next(); v = input.next(); }
    LinkCutTreeSum<long long> tree(std::move(a), edges);
    while (q--) {
        int t = input.next(), u = input.next(), v = input.next();
        if (t == 0) {
            input.extend(2);
            int w = input.next(), x = input.next();
            tree.cut_unchecked(u, v);
            tree.link_unchecked(w, x);
        } else if (t == 1) {
            tree.set(u, tree.get(u) + v);
        } else {
            io.write(tree.path_prod(u, v));
        }
    }
}
