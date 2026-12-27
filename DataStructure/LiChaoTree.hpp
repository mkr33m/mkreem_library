#ifndef LiChaoTree_HPP
#define LiChaoTree_HPP

#include "detail/LineEnvelope.hpp"
#include <algorithm>
#include <optional>
#include <vector>

// 任意順での直線・線分追加。座標圧縮版と、整数区間 [lo, hi) の疎な木。
template<class T = long long, bool Minimize = true>
class LiChaoTree {
    using Traits = line_envelope_detail::Traits<T, Minimize>;
    using Wide = typename Traits::Wide;
    using Line = typename Traits::Line;
    using Index = std::uint64_t;

    struct Node {
        Line line{};
        int child[2] = {-1, -1};
        bool occupied = false;
    };
    std::vector<Node> nodes;
    std::vector<T> xs;
    T origin = 0;
    Index span = 0;
    int inserted = 0;

    Index width() const { return span ? span : xs.size(); }
    T x_at(Index i) const { return span ? T(Wide(origin) + i) : xs[i]; }
    Index lower(T x) const {
        if (!span) return std::lower_bound(xs.begin(), xs.end(), x) - xs.begin();
        return x < origin ? 0 : std::min(Index(Wide(x) - origin), span);
    }
    int descend(int p, bool right) {
        int i = nodes[p].child[right];
        if (i < 0) {
            if (nodes.size() >= std::size_t(std::numeric_limits<int>::max()))
                throw std::length_error("LiChaoTree: too many nodes");
            i = int(nodes.size());
            nodes.emplace_back();
            nodes[p].child[right] = i;
        }
        return i;
    }

    void place(int p, Index l, Index r, Line f) {
        for (;;) {
            if (!nodes[p].occupied) {
                nodes[p].line = f;
                nodes[p].occupied = true;
                return;
            }
            Line& g = nodes[p].line;
            const bool left = Traits::better(f, g, x_at(l));
            const bool right = Traits::better(f, g, x_at(r - 1));
            if (left == right) {
                if (left) g = f;
                return;
            }
            const Index m = l + (r - l) / 2;
            const bool mid = Traits::better(f, g, x_at(m));
            if (mid) std::swap(f, g);
            // 中点で負けた方が勝ち得る側だけを下る。
            if (left != mid) {
                p = descend(p, false);
                r = m;
            } else {
                p = descend(p, true);
                l = m;
            }
        }
    }
    void cover(int p, Index l, Index r, Index first, Index last, const Line& f) {
        if (first <= l && r <= last) {
            place(p, l, r, f);
            return;
        }
        const Index m = l + (r - l) / 2;
        if (first < m) cover(descend(p, false), l, m, first, last, f);
        if (m < last) cover(descend(p, true), m, r, first, last, f);
    }
    int insert(Index l, Index r, T a, T b, int id) {
        id = Traits::issue_id(inserted, id);
        if (l < r) {
            if (nodes.empty()) nodes.emplace_back();
            cover(0, 0, width(), l, r, {a, b, id});
        }
        return id;
    }

public:
    using Answer = typename Traits::Answer;

    explicit LiChaoTree(std::vector<T> coordinates) : xs(std::move(coordinates)) {
        std::sort(xs.begin(), xs.end());
        xs.erase(std::unique(xs.begin(), xs.end()), xs.end());
    }
    LiChaoTree(T lo, T hi) : origin(lo) {
        if (hi < lo) throw std::invalid_argument("LiChaoTree: reversed domain");
        span = Index(Wide(hi) - lo);
    }
    void reserve(std::size_t node_count) { nodes.reserve(node_count); }
    void clear() { nodes.clear(); inserted = 0; }
    bool empty() const { return nodes.empty(); }
    int node_count() const { return int(nodes.size()); }

    // id == -1 の場合、空の追加も含めて 0 始まりの追加順を使う。
    int add_line(T a, T b, int id = -1) {
        return insert(0, width(), a, b, id);
    }
    int add_segment(T l, T r, T a, T b, int id = -1) {
        if (r < l) throw std::invalid_argument("LiChaoTree: reversed segment");
        return insert(lower(l), lower(r), a, b, id);
    }

    // 問い合わせ先が定義域にない、または有効な直線・線分がないときは空。
    std::optional<Answer> query(T x) const {
        if (empty()) return std::nullopt;
        const Index at = lower(x);
        if (at == width() || x_at(at) != x) return std::nullopt;
        Index l = 0, r = width();
        const Line* best = nullptr;
        int p = 0;
        while (p >= 0) {
            const Node& node = nodes[p];
            if (node.occupied && (!best || Traits::better(node.line, *best, x)))
                best = &node.line;
            const Index m = l + (r - l) / 2;
            p = node.child[at >= m];
            if (at < m) r = m;
            else l = m;
        }
        if (!best) return std::nullopt;
        return best->eval(x);
    }
};

#endif // LiChaoTree_HPP
