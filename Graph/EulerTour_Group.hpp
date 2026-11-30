#ifndef EulerTour_Group_HPP
#define EulerTour_Group_HPP

#include <vector>
#include "./Tree.hpp"
#include "../DataStructure/Segtree.hpp"

/**
 * @brief 群（根から頂点までのパスクエリ）に対応したオイラーツアー
 */
template <typename S, S (*op)(S, S), S (*e)(), S (*inv)(S)>
struct EulerTour_Group {
private:
    int N; // 頂点数
    std::vector<int> in, out;
    std::vector<int> edge_to_vertex;
    Segtree<S, op, e> seg_vertex, seg_edge;
    const Tree<S>& T;

public:
    EulerTour_Group(const Tree<S>& T) : N(T.size()), in(N, -1), out(N, -1), edge_to_vertex(N - 1, -1), seg_vertex(2 * N), seg_edge(2 * N), T(T) {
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

    /**
     * @brief 頂点 v の値を設定
     */
    void set_vertex(int v, S val) {
        seg_vertex.set(in[v], val);
        seg_vertex.set(out[v], inv(val));
    }
    void add_vertex(int v, S val) {
        set_vertex(v, op(get_vertex(v), val));
    }
    S get_vertex(int v) {
        return seg_vertex.get(in[v]);
    }
    /**
     * @brief 辺 i の値を設定
     */
    void set_edge(int i, S val) {
        int v = edge_to_vertex[i];
        seg_edge.set(in[v], val);
        seg_edge.set(out[v], inv(val));
    }
    void add_edge(int i, S val) {
        set_edge(i, op(get_edge(i), val));
    }
    S get_edge(int i) {
        int v = edge_to_vertex[i];
        return seg_edge.get(in[v]);
    }
    /**
     * @brief 根から頂点 v までの、頂点の総積を取得
     */
    S prod_vertex(int v) {
        return seg_vertex.prod(0, in[v] + 1);
    }
    /**
     * @brief 根から頂点 v までの、辺の総積を取得
     */
    S prod_edge(int v) {
        return seg_edge.prod(0, in[v] + 1);
    }
};

#endif // EulerTour_Group