#ifndef Tree_HPP
#define Tree_HPP

#include <algorithm>
#include <cassert>
#include <iostream>
#include <optional>
#include <utility>
#include <vector>
#include "./Graph.hpp"

template <typename T = int>
struct Tree : Graph<T> {
private:
    using Graph<T>::Dijkstra;
    using Graph<T>::BFS;
    using Edge = typename Graph<T>::Edge;
    int root;
    int N;
    std::vector<int> parent, depth, siz;
    std::vector<T> weighted_depth;
    std::vector<int> order, subtree_begin, parent_edge_index;
    bool done_build;

    template<class Reader>
    using ReadResult = typename Graph<T>::template ReadResult<Reader>;

    template<class Read>
    bool read_parent_edges(Read next, int padding, bool directed) {
        assert(0 <= root && root < N && !done_build && this->edge_count() == 0);
        for (int v = 0; v < N; ++v) {
            if (v == root) continue;
            int p;
            if (!next(v, p)) return false;
            const long long u = static_cast<long long>(p) - padding;
            assert(0 <= u && u < N && u != v);
            if (directed) this->add_directed_edge(static_cast<int>(u), v);
            else this->add_edge(static_cast<int>(u), v);
        }
        return true;
    }

    template <bool Weighted, typename Distance>
    int find_farthest(int start, std::vector<Distance>& dist, std::vector<int>& prev) const {
        assert(0 <= start && start < N);
        dist.assign(N, Distance(0));
        prev.assign(N, -1);
        prev[start] = start;
        std::vector<int> pending{start};
        while (!pending.empty()) {
            int v = pending.back();
            pending.pop_back();
            for (const auto& e : (*this)[v]) {
                if (prev[e.to] != -1) {
                    continue;
                }
                prev[e.to] = v;
                if constexpr (Weighted) {
                    dist[e.to] = dist[v] + (this->is_weighted ? e.cost : T(1));
                } else {
                    dist[e.to] = dist[v] + 1;
                }
                pending.push_back(e.to);
            }
        }
        // 同じ距離の頂点のうち、頂点番号が最小のものを選ぶ。
        return static_cast<int>(std::max_element(dist.begin(), dist.end()) - dist.begin());
    }

    template <bool Weighted, typename Distance>
    std::pair<int, int> diameter_endpoints(int start, std::vector<Distance>& dist, std::vector<int>& prev) const {
        int first = find_farthest<Weighted>(start, dist, prev);
        int last = find_farthest<Weighted>(first, dist, prev);
        return {first, last};
    }

public:
    Tree(int N, int root = 0) : Graph<T>(N), root(root), N(N), parent(N, -1), depth(N, -1), siz(N, 0), weighted_depth(N, T(0)), done_build(false) {}
    void read(bool weighted = false, bool directed = false, int padding = 1) {
        Graph<T>::read(N - 1, weighted, directed, padding);
        build();
    }
    template<class Reader>
    ReadResult<Reader> read(Reader& io, bool weighted = false, bool directed = false, int padding = 1) {
        if (!Graph<T>::read(io, N - 1, weighted, directed, padding)) return false;
        build();
        return true;
    }
    void read_undirected(int padding = 1) { Graph<T>::read_undirected(N - 1, padding); build(); }
    void read_directed(int padding = 1) { Graph<T>::read_directed(N - 1, padding); build(); }
    void read_weighted_undirected(int padding = 1) { read(true, false, padding); }
    void read_weighted_directed(int padding = 1) { read(true, true, padding); }

    template<class Reader>
    ReadResult<Reader> read_undirected(Reader& io, int padding = 1) {
        if (!Graph<T>::read_undirected(io, N - 1, padding)) return false;
        build();
        return true;
    }
    template<class Reader>
    ReadResult<Reader> read_directed(Reader& io, int padding = 1) {
        if (!Graph<T>::read_directed(io, N - 1, padding)) return false;
        build();
        return true;
    }
    template<class Reader>
    ReadResult<Reader> read_weighted_undirected(Reader& io, int padding = 1) { return read(io, true, false, padding); }
    template<class Reader>
    ReadResult<Reader> read_weighted_directed(Reader& io, int padding = 1) { return read(io, true, true, padding); }

    // 根を除く頂点番号順に親を読む。辺 ID は入力順で、既定では無向辺。
    void read_parents(int padding = 1, bool directed = false) {
        typename Graph<T>::DefaultReader io;
        read_parent_edges([&](int, int& p) { return io.read(p); }, padding, directed);
        build();
    }
    template<class Reader>
    ReadResult<Reader> read_parents(Reader& io, int padding = 1, bool directed = false) {
        if (!read_parent_edges([&](int, int& p) { return bool(io.read(p)); }, padding, directed)) return false;
        build();
        return true;
    }
    // 長さ N の場合は根の要素を読み飛ばす。長さ N-1 なら入力と同じ並び。
    void read_parents(const std::vector<int>& parents, int padding = 1, bool directed = false) {
        const bool compact = parents.size() == static_cast<std::size_t>(N - 1);
        assert(compact || parents.size() == static_cast<std::size_t>(N));
        read_parent_edges([&](int v, int& p) {
            p = parents[v - (compact && v > root)];
            return true;
        }, padding, directed);
        build();
    }

    int get_root() const { return root; }
    int get_parent(int v) const { return parent[v]; }
    int get_depth(int v) const { return depth[v]; }
    int get_size(int v) const { return siz[v]; }
    T get_weighted_depth(int v) const { return weighted_depth[v]; }
    int size() const { return N; }

    void build() {
        if (done_build) {
            return;
        }
        assert(0 <= root && root < N);
        order.reserve(N);
        subtree_begin.resize(N);
        parent_edge_index.resize(N);
        depth[root] = 0;
        std::vector<int> pending{root};
        while (!pending.empty()) {
            int v = pending.back();
            pending.pop_back();
            subtree_begin[v] = static_cast<int>(order.size());
            order.push_back(v);
            siz[v] = 1;
            const auto& edges = (*this)[v];
            // スタックに逆順で積み、隣接リスト順の DFS を行う。
            for (int i = static_cast<int>(edges.size()); i > 0; --i) {
                const auto& e = edges[i - 1];
                if (e.to == parent[v]) {
                    continue;
                }
                parent[e.to] = v;
                parent_edge_index[e.to] = i - 1;
                depth[e.to] = depth[v] + 1;
                weighted_depth[e.to] = weighted_depth[v] + e.cost;
                pending.push_back(e.to);
            }
        }
        for (std::size_t i = order.size(); i > 1; --i) {
            int v = order[i - 1];
            siz[parent[v]] += siz[v];
        }
        done_build = true;
    }

    // DFS の行きがけ順。order[i] で DFS 順 i の頂点を逆引きできる。
    const std::vector<int>& get_order() const {
        assert(done_build);
        return order;
    }

    std::pair<int, int> get_subtree_range(int v) const {
        assert(done_build);
        return {subtree_begin[v], subtree_begin[v] + siz[v]};
    }

    int get_degree(int v) const { return static_cast<int>((*this)[v].size()); }

    std::vector<int> get_children(int v) const {
        assert(done_build);
        std::vector<int> children;
        for (const auto& e : (*this)[v]) {
            if (parent[e.to] == v) {
                children.push_back(e.to);
            }
        }
        return children;
    }

    std::optional<Edge> get_parent_edge(int v) const {
        assert(done_build);
        if (v == root) {
            return std::nullopt;
        }
        return (*this)[parent[v]][parent_edge_index[v]];
    }

    std::vector<int> get_centroids() const {
        assert(done_build);
        std::vector<int> centroids;
        for (int v = 0; v < N; ++v) {
            int largest = N - siz[v];
            for (const auto& e : (*this)[v]) {
                if (parent[e.to] == v) {
                    largest = std::max(largest, siz[e.to]);
                }
            }
            if (largest <= N / 2) {
                centroids.push_back(v);
            }
        }
        return centroids;
    }

    // 非負重みの無向木。build() は不要。
    std::vector<int> get_tree_diameter(int x = 0) {
        std::vector<T> dist;
        std::vector<int> prev;
        auto [first, last] = diameter_endpoints<true>(x, dist, prev);
        std::vector<int> path;
        for (int v = last; v != first; v = prev[v]) {
            path.push_back(v);
        }
        path.push_back(first);
        std::reverse(path.begin(), path.end());
        return path;
    }

    T get_diameter_length() const {
        std::vector<T> dist;
        std::vector<int> prev;
        int last = diameter_endpoints<true>(0, dist, prev).second;
        return dist[last];
    }

    std::vector<T> get_eccentricities() const {
        std::vector<T> from_first, from_last;
        std::vector<int> prev;
        int last = diameter_endpoints<true>(0, from_first, prev).second;
        find_farthest<true>(last, from_last, prev);
        for (int v = 0; v < N; ++v) {
            from_first[v] = std::max(from_first[v], from_last[v]);
        }
        return from_first;
    }

    // 各辺を長さ 1 としたときの、無向木の直径の中央頂点。
    std::vector<int> get_centers() const {
        std::vector<int> dist, prev;
        int middle = diameter_endpoints<false>(0, dist, prev).second;
        int length = dist[middle];
        for (int i = 0; i < length / 2; ++i) {
            middle = prev[middle];
        }
        if (length % 2 == 0) {
            return {middle};
        }
        return {std::min(middle, prev[middle]), std::max(middle, prev[middle])};
    }
};

#endif // Tree_HPP
