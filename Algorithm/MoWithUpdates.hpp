#ifndef MoWithUpdates_HPP
#define MoWithUpdates_HPP

#include "Mo.hpp"

// 時刻は登録済みの代入回数。集計には添字とその時点の値を渡す。
template<class T, class Add, class Del>
class MoWithUpdates {
    struct Query { int l, r, time; };
    struct Update { int index; T value; };
    std::vector<T> initial_;
    Add add_;
    Del del_;
    std::vector<Query> queries_;
    std::vector<Update> updates_;
    int width_ = 0;

    int block_width() const {
        if (width_) return width_;
        const double n = initial_.size();
        const double u = queries_.back().time - queries_.front().time;
        // 時刻移動は添字のランダムアクセスや区間内の削除・追加を伴う。
        // 通常は幅を広げ、短区間や片端固定で占有セルが少ない場合は絞る。
        int lo = int(n), hi = 0, min_l = int(n), max_l = 0, min_r = int(n), max_r = 0;
        for (auto q : queries_) {
            lo = std::min(lo, q.r - q.l);
            hi = std::max(hi, q.r - q.l);
            min_l = std::min(min_l, q.l);
            max_l = std::max(max_l, q.l);
            min_r = std::min(min_r, q.r);
            max_r = std::max(max_r, q.r);
        }
        const double span = std::max(max_l - min_l, max_r - min_r);
        const double thin = std::min({max_l - min_l, max_r - min_r, hi - lo});
        const double area = span * std::min(span, 2 * thin);
        // 片端が固定され、更新が多いときは時刻の往復をさらに抑える。
        const bool fixed = min_l == max_l || min_r == max_r;
        const int factor = fixed && 2 * u >= size() ? 4 : 2;
        double b = std::max({n / std::sqrt(size()), factor * std::sqrt(span * u / size()),
                             1.85 * std::cbrt(area * u / size())});
        return int(std::clamp(b, 1.0, std::max(1.0, n)));
    }

    // 登録順はすでに時刻の昇順。セルだけを安定に並べ、交互に逆順に読む。
    std::vector<int> make_order(int width) const {
        using U64 = mo_detail::U64;
        const U64 blocks = initial_.size() / width + 1;
        auto cell = [&](Query q) {
            int x = q.l / width, y = q.r / width;
            return x * blocks + ((x & 1) ? blocks - 1 - y : y);
        };
        std::vector<int> order(size());
        if (blocks * blocks <= 4ULL * size() && blocks * blocks <= std::numeric_limits<int>::max()) {
            std::vector<int> starts(blocks * blocks), cells(size());
            for (int i = 0; i < size(); ++i) ++starts[cells[i] = int(cell(queries_[i]))];
            int offset = 0;
            for (int& x : starts) {
                int count = x;
                x = offset;
                offset += count;
            }
            for (int i = 0; i < size(); ++i) order[starts[cells[i]]++] = i;
            int left = 0;
            bool reverse = false;
            for (int right : starts) {
                if (right == left) continue;
                if (reverse) std::reverse(order.begin() + left, order.begin() + right);
                reverse = !reverse;
                left = right;
            }
        } else {
            // 手動で小さな幅を指定しても領域を O(Q) に抑える。
            std::vector<mo_detail::Entry> keys;
            keys.reserve(size());
            for (int i = 0; i < size(); ++i) keys.push_back({cell(queries_[i]), i});
            if (size() < 4096) std::stable_sort(keys.begin(), keys.end());
            else mo_detail::radix_sort(keys);
            bool reverse = false;
            for (int i = 0, j; i < size(); i = j) {
                j = i + 1;
                while (j < size() && keys[j].key == keys[i].key) ++j;
                for (int k = i; k < j; ++k) order[k] = keys[reverse ? i + (j - 1 - k) : k].id;
                reverse = !reverse;
            }
        }
        // 時間差も含めた重み付き移動距離を減らす隣接交換だけを行う。
        auto distance = [](Query a, Query b) {
            return 2LL * std::abs(a.time - b.time) + std::abs(a.l - b.l) + std::abs(a.r - b.r);
        };
        for (int i = 1; i < size() - 2; ++i) {
            auto a = queries_[order[i - 1]], b = queries_[order[i]], c = queries_[order[i + 1]];
            auto d = queries_[order[i + 2]];
            if (distance(a, c) + distance(b, d) < distance(a, b) + distance(c, d))
                std::swap(order[i], order[i + 1]);
        }
        return order;
    }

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
        queries_.push_back({l, r, int(updates_.size())});
    }
    void add_update(int i, T value) {
        assert(0 <= i && i < int(initial_.size()) && updates_.size() < std::numeric_limits<int>::max());
        updates_.push_back({i, std::move(value)});
    }

    template<class Out>
    void solve(Out&& output) {
        if (empty()) return;
        auto a = initial_;
        // 最初の照会までの代入は一度だけ適用し、最後の照会後の代入は無視する。
        const int first = queries_.front().time;
        auto exchange = [](std::vector<T>& values, Update& u) {
            using std::swap;
            if constexpr (std::is_same_v<T, bool>) {
                bool old = values[u.index];
                values[u.index] = u.value;
                u.value = old;
            } else swap(values[u.index], u.value);
        };
        std::vector<Update> changes(updates_.begin(), updates_.begin() + queries_.back().time);
        for (int i = 0; i < first; ++i) exchange(a, changes[i]);
        if (first == queries_.back().time) {
            Mo mo(int(a.size()), [&](int i) { add_(i, std::as_const(a)[i]); },
                                 [&](int i) { del_(i, std::as_const(a)[i]); });
            mo.reserve(size());
            mo.set_block_size(width_);
            for (auto q : queries_) mo.add_query(q.l, q.r);
            mo.solve(output);
            mo.reset();
            return;
        }
        const auto order = make_order(block_width());
        int time = first;
        mo_detail::Range cur{0, 0};
        auto add = [&](int i) { add_(i, std::as_const(a)[i]); };
        auto del = [&](int i) { del_(i, std::as_const(a)[i]); };
        // 前進・後退のどちらでも値の交換だけでよい。同一点の連続代入も扱える。
        auto flip = [&](Update& u) {
            const int i = u.index;
            if (unsigned(i - cur.l) < unsigned(cur.r - cur.l)) {
                del(i);
                exchange(a, u);
                add(i);
            } else exchange(a, u);
        };
        for (int id : order) {
            auto q = queries_[id];
            while (time < q.time) flip(changes[time++]);
            while (time > q.time) flip(changes[--time]);
            mo_detail::Range next{q.l, q.r};
            mo_detail::move_range<4>(cur, next, add, add, del, del);
            cur = next;
            output(id);
        }
        for (int i = cur.l; i < cur.r; ++i) del(i);
    }

    template<class Get>
    auto solve_all(Get&& get) { return mo_detail::collect(*this, get); }
};

#endif // MoWithUpdates_HPP
