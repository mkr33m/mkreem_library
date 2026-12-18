#ifndef MoWithUpdates_HPP
#define MoWithUpdates_HPP

#include "Mo.hpp"

// 時刻は登録済みの代入回数。集計には添字とその時点の値を渡す。
template<class T, class Add, class Del>
class MoWithUpdates {
    struct Query { int l, r, time, id; };
    struct Update { int index; T value; };
    std::vector<T> initial_;
    Add add_;
    Del del_;
    std::vector<Query> queries_;
    std::vector<Update> updates_;
    int width_ = 0;

public:
    MoWithUpdates(std::vector<T> initial, Add add, Del del)
        : initial_(std::move(initial)), add_(std::move(add)), del_(std::move(del)) {
        assert(initial_.size() <= std::numeric_limits<int>::max());
    }

    void reserve(int q, int u = 0) {
        assert(q >= 0 && u >= 0);
        queries_.reserve(q);
        updates_.reserve(u);
    }
    void clear() { queries_.clear(); updates_.clear(); }
    int size() const { return int(queries_.size()); }
    bool empty() const { return queries_.empty(); }
    void set_block_size(int b) { assert(b >= 0); width_ = b; }

    void add_query(int l, int r) {
        assert(0 <= l && l <= r && r <= int(initial_.size()) && size() < std::numeric_limits<int>::max());
        queries_.push_back({l, r, int(updates_.size()), size()});
    }
    void add_update(int i, T value) {
        assert(0 <= i && i < int(initial_.size()) && updates_.size() < std::numeric_limits<int>::max());
        updates_.push_back({i, std::move(value)});
    }

    template<class Out>
    void solve(Out&& output) {
        if (empty()) return;
        // QB + N^2/B + UN^2/B^2 の各項を考慮する。更新なしなら通常の幅。
        const double n = initial_.size();
        const double b = std::max(n / std::sqrt(size()), std::cbrt(n * n * updates_.size() / size()));
        const int width = width_ ? width_ : int(std::clamp(b, 1.0, std::max(1.0, n)));
        struct Key { int left, right, time, id; };
        std::vector<Key> order;
        order.reserve(size());
        for (auto q : queries_) {
            const int l = q.l / width, r = q.r / width;
            order.push_back({l, (l & 1) ? -r : r, ((l ^ r) & 1) ? -q.time : q.time, q.id});
        }
        std::sort(order.begin(), order.end(), [](const Key& x, const Key& y) {
            if (x.left != y.left) return x.left < y.left;
            if (x.right != y.right) return x.right < y.right;
            return x.time < y.time;
        });

        auto a = initial_;
        auto changes = updates_;
        int time = 0;
        mo_detail::Range cur{0, 0};
        auto add = [&](int i) { add_(i, std::as_const(a)[i]); };
        auto del = [&](int i) { del_(i, std::as_const(a)[i]); };
        // 前進・後退のどちらでも値の交換だけでよい。同一点の連続代入も扱える。
        auto flip = [&](Update& u) {
            const int i = u.index;
            const bool inside = cur.l <= i && i < cur.r;
            if (inside) del(i);
            using std::swap;
            if constexpr (std::is_same_v<T, bool>) {
                bool old = a[i];
                a[i] = u.value;
                u.value = old;
            } else swap(a[i], u.value);
            if (inside) add(i);
        };
        for (auto k : order) {
            auto q = queries_[k.id];
            while (time < q.time) flip(changes[time++]);
            while (time > q.time) flip(changes[--time]);
            mo_detail::Range next{q.l, q.r};
            mo_detail::move_range<1>(cur, next, add, add, del, del);
            cur = next;
            output(q.id);
        }
        for (int i = cur.l; i < cur.r; ++i) del(i);
    }

    template<class Get>
    auto solve_all(Get&& get) { return mo_detail::collect(*this, get); }
};

#endif // MoWithUpdates_HPP
