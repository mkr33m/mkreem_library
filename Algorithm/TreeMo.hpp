#ifndef TreeMo_HPP
#define TreeMo_HPP

#include "Mo.hpp"
#include "../Graph/Tree.hpp"
#include "../DataStructure/SparseTable.hpp"

enum class TreeMoMode { Vertex, Edge };

// build 済みの木から構築する。辺モードのコールバックには Graph の辺 ID を渡す。
template<class T, class Add, class Del>
class TreeMo : private mo_detail::Plan {
    SparseTable<int> lca_;
    std::vector<int> group_;
    Add add_;
    Del del_;
    bool edges_, chain_ = false;
    // top_[i] はツアーの先頭 i 個を通過した直後の DFS スタック頂点。
    // 辺モードでは根をスタックから除き、空なら in=-1, out=2N とする。
    struct Top { int in, out, id, depth; };
    std::vector<int> enter_, leave_, extra_;
    std::vector<Top> top_;

    static int tour_size(int n) {
        assert(n <= std::numeric_limits<int>::max() / 2);
        return 2 * n;
    }

public:
    TreeMo(const Tree<T>& tree, Add add, Del del, TreeMoMode mode = TreeMoMode::Vertex)
        : Plan(tour_size(tree.size())), add_(std::move(add)), del_(std::move(del)),
          edges_(mode == TreeMoMode::Edge), enter_(tree.size()), leave_(tree.size()) {
        if (!tree.size()) return;
        const auto& order = tree.get_order();
        chain_ = tree.get_depth(order.back()) == tree.size() - 1;
        top_.assign(chain_ ? tree.size() + 1 : tour_size(tree.size()) + 1,
                    {-1, tour_size(tree.size()), -1, 0});
        std::vector<int> back;
        if (!edges_ && !chain_) group_.resize(tree.size());
        int prev = -1;
        // 先行する頂点のうち深さ個だけがまだ帰りがけを迎えていない。
        for (int v : order) {
            assert(tree.get_depth(v) >= 0);
            int in = 2 * tree.get_subtree_range(v).first - tree.get_depth(v);
            int out = in + 2 * tree.get_size(v) - 1;
            enter_[v] = in;
            leave_[v] = out;
            int id = v;
            if (edges_) id = v == tree.get_root() ? -1 : tree.get_parent_edge(v)->id;
            if (id >= 0) top_[in + 1] = {in, out, id, tree.get_depth(v) + int(!edges_)};
            if (chain_) continue;
            if (v != tree.get_root()) {
                int p = tree.get_parent(v);
                top_[out + 1] = top_[enter_[p] + 1];
                // DFS 順で枝を移るたびに分岐点を記録する。u, v が別の枝なら
                // 間にある分岐点のうち最初に訪問された頂点が LCA になる。
                if (!edges_ && p != prev) back.push_back(enter_[p] + 1);
            }
            if (!edges_) group_[v] = int(back.size());
            prev = v;
        }
        lca_.build(std::move(back));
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
        const bool ancestor = leave_[u] > enter_[v];
        if (ancestor) {
            Plan::add_query(enter_[u] + int(edges_), enter_[v] + 1);
        } else {
            Plan::add_query(leave_[u], enter_[v] + 1);
        }
        extra_.push_back(!edges_ && !ancestor ? top_[lca_.prod(group_[u], group_[v])].id : -1);
    }

    template<class Out>
    void solve(Out&& output) {
        if (empty()) return;
        // 根からの一本道ではクエリがすべて行きがけに収まり、反転判定は不要。
        if (chain_) {
            auto add = [&](int i) { if (int(edges_) <= i) add_(top_[i + 1].id); };
            auto del = [&](int i) { if (int(edges_) <= i) del_(top_[i + 1].id); };
            auto last = visit([&](mo_detail::Range a, mo_detail::Range b) {
                mo_detail::move_range<1>(a, b, add, add, del, del);
            }, output);
            for (int i = last.l; i < last.r; ++i) del(i);
            return;
        }
        std::vector<unsigned char> active(enter_.size());
        auto toggle = [&](int id) {
            const bool present = active[id];
            active[id] ^= 1;
            if (present) del_(id);
            else add_(id);
        };
        auto answer = [&](int id) {
            const int w = extra_[id];
            if (w >= 0) add_(w);
            output(id);
            if (w >= 0) del_(w);
        };
        auto move = [&](int i, int j) {
            if (i == j) return;
            if (i > j) std::swap(i, j);
            // 入りだけ／出だけの連続区間では添字を直接進める。
            const int diff = top_[j].depth - top_[i].depth;
            if (diff == j - i) {
                while (i < j) toggle(top_[++i].id);
                return;
            }
            if (diff == i - j) {
                while (i < j) toggle(top_[i++].id);
                return;
            }
            // [i,j) に出だけが入る祖先を左から、入りだけが入る祖先を
            // 右から列挙する。出入りが両方入る部分木は偶数回なので飛ばす。
            while (top_[i].out < j) {
                toggle(top_[i].id);
                i = top_[i].out + 1;
            }
            while (top_[j].in >= i) {
                toggle(top_[j].id);
                j = top_[j].in;
            }
        };
        auto last = visit([&](mo_detail::Range a, mo_detail::Range b) {
            if (a.r <= b.l || b.r <= a.l) {
                move(a.l, a.r);
                move(b.l, b.r);
            } else {
                move(a.l, b.l);
                move(a.r, b.r);
            }
        }, answer);
        move(last.l, last.r);
    }

    template<class Get>
    auto solve_all(Get&& get) { return mo_detail::collect(*this, get); }
};

#endif // TreeMo_HPP
