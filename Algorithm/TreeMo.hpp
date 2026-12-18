#ifndef TreeMo_HPP
#define TreeMo_HPP

#include "Mo.hpp"
#include "../Graph/LCA.hpp"

enum class TreeMoMode { Vertex, Edge };

// build 済みの木を参照する。辺モードのコールバックには Graph の辺 ID を渡す。
template<class T, class Add, class Del>
class TreeMo : private mo_detail::Plan {
    LCA<T> lca_;
    Add add_;
    Del del_;
    bool edges_;
    std::vector<int> enter_, leave_, tour_, extra_;

    static int tour_size(int n) {
        assert(n <= std::numeric_limits<int>::max() / 2);
        return 2 * n;
    }

public:
    TreeMo(const Tree<T>& tree, Add add, Del del, TreeMoMode mode = TreeMoMode::Vertex)
        : Plan(tour_size(tree.size())), lca_(tree), add_(std::move(add)), del_(std::move(del)),
          edges_(mode == TreeMoMode::Edge), enter_(tree.size()), leave_(tree.size()),
          tour_(tour_size(tree.size())) {
        // 先行する頂点のうち深さ個だけがまだ帰りがけを迎えていない。
        for (int v = 0; v < tree.size(); ++v) {
            assert(tree.get_depth(v) >= 0);
            int in = 2 * tree.get_subtree_range(v).first - tree.get_depth(v);
            int out = in + 2 * tree.get_size(v) - 1;
            enter_[v] = in;
            leave_[v] = out;
            int id = v;
            if (edges_) id = v == tree.get_root() ? -1 : tree.get_parent_edge(v)->id;
            tour_[in] = tour_[out] = id;
        }
    }

    using Plan::size;
    using Plan::empty;
    using Plan::set_order;
    using Plan::set_block_size;
    using Plan::build;
    using Plan::get_order;

    void reserve(int q) { Plan::reserve(q); extra_.reserve(q); }
    void clear() { Plan::clear(); extra_.clear(); }
    void add_query(int u, int v) {
        assert(0 <= u && u < int(enter_.size()) && 0 <= v && v < int(enter_.size()));
        if (enter_[u] > enter_[v]) std::swap(u, v);
        const int w = lca_.lca(u, v);
        if (w == u) {
            Plan::add_query(enter_[u] + int(edges_), enter_[v] + 1);
        } else {
            Plan::add_query(leave_[u], enter_[v] + 1);
        }
        extra_.push_back(!edges_ && w != u ? w : -1);
    }

    template<class Out>
    void solve(Out&& output) {
        if (empty()) return;
        std::vector<unsigned char> active(enter_.size());
        auto toggle = [&](int i) {
            int id = tour_[i];
            if (id < 0) return;
            if (active[id]) del_(id);
            else add_(id);
            active[id] ^= 1;
        };
        auto answer = [&](int id) {
            const int w = extra_[id];
            if (w >= 0) add_(w);
            output(id);
            if (w >= 0) del_(w);
        };
        auto last = visit([&](mo_detail::Range a, mo_detail::Range b) {
            mo_detail::move_range<1>(a, b, toggle, toggle, toggle, toggle);
        }, answer);
        for (int i = last.l; i < last.r; ++i) {
            int id = tour_[i];
            if (id >= 0 && active[id]) { del_(id); active[id] = 0; }
        }
    }

    template<class Get>
    auto solve_all(Get&& get) { return mo_detail::collect(*this, get); }
};

#endif // TreeMo_HPP
