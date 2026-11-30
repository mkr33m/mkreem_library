#ifndef RerootingDP_HPP
#define RerootingDP_HPP

#include <cassert>
#include <vector>

template <class Tree, class T, class Merge, class AddEdge, class AddRoot>
struct RerootingDP {
    Tree& G;
    Merge merge;
    AddEdge add_edge;
    AddRoot add_vertex;
    T id;

    int N;
    std::vector<T> bottom_up_dp;
    std::vector<T> ans;

    RerootingDP(Tree& G, Merge merge, AddEdge add_edge, AddRoot add_vertex, T id)
        : G(G), merge(merge), add_edge(add_edge), add_vertex(add_vertex), id(id),
          N(G.size()), bottom_up_dp(N, id), ans(N, id) {
        if (N == 0) {
            return;
        }

        std::vector<int> parent(N, -1), order{0};
        order.reserve(N);
        for (std::size_t i = 0; i < order.size(); ++i) {
            int v = order[i];
            for (const auto& e : G[v]) {
                if (e.to != parent[v]) {
                    parent[e.to] = v;
                    order.push_back(e.to);
                }
            }
        }

        for (auto it = order.rbegin(); it != order.rend(); ++it) {
            int v = *it;
            auto acc = this->id;
            for (const auto& e : G[v]) {
                if (e.to != parent[v]) {
                    acc = this->merge(acc, this->add_edge(bottom_up_dp[e.to], e));
                }
            }
            bottom_up_dp[v] = this->add_vertex(acc, v);
        }

        std::vector<T> parent_dp(N, id);
        for (int v : order) {
            const auto& adjacent = G[v];
            std::size_t deg = adjacent.size();
            std::vector<T> vals(deg, id), pref(deg + 1, id), suff(deg + 1, id);
            for (std::size_t i = 0; i < deg; ++i) {
                const auto& e = adjacent[i];
                const auto& dp = e.to == parent[v] ? parent_dp[v] : bottom_up_dp[e.to];
                vals[i] = this->add_edge(dp, e);
                pref[i + 1] = this->merge(pref[i], vals[i]);
            }
            for (std::size_t i = deg; i > 0; --i) {
                suff[i - 1] = this->merge(vals[i - 1], suff[i]);
            }
            ans[v] = this->add_vertex(pref[deg], v);
            for (std::size_t i = 0; i < deg; ++i) {
                int child = adjacent[i].to;
                if (child != parent[v]) {
                    parent_dp[child] = this->add_vertex(this->merge(pref[i], suff[i + 1]), v);
                }
            }
        }
    }

    T get(int v) {
        assert(0 <= v && v < N);
        return ans[v];
    }
};

#endif // RerootingDP_HPP
