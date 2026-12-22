#ifndef DynamicZobristHash_HPP
#define DynamicZobristHash_HPP

#include <algorithm>
#include <cstddef>
#include <stdexcept>
#include <utility>
#include <vector>

#include "ZobristHash.hpp"

// 一点更新と交換に対応する、区間の多重集合・出現回数の偶奇のハッシュ。
template <typename T, int Bits = 64>
class DynamicZobristHash {
    static_assert(Bits == 64 || Bits == 128, "DynamicZobristHash requires 64 or 128 bits");

public:
    using context_type = ZobristContext<T, Bits>;
    using hash_type = typename context_type::hash_type;

private:
    struct Node {
        hash_type sum{};
        hash_type parity{};
    };
    struct IdsTag {};

    context_type ctx_;
    std::vector<int> ids_;
    std::vector<Node> tree_;

    DynamicZobristHash(const context_type& ctx, std::vector<int> ids, IdsTag)
        : ctx_(ctx), ids_(std::move(ids)), tree_(ids_.size()) {
        // Fenwick 木を下から構築し、各ノードの集計値を一度だけ親に渡す。
        for (std::size_t i = 0; i < size(); ++i) {
            const auto key = ctx_.val_id(ids_[i]);
            tree_[i].sum += key;
            tree_[i].parity ^= key;
            const auto parent = i | (i + 1);
            if (parent < size()) {
                tree_[parent].sum += tree_[i].sum;
                tree_[parent].parity ^= tree_[i].parity;
            }
        }
    }

    void check_range(std::size_t l, std::size_t r) const {
        if (l > r || r > size()) {
            throw std::out_of_range("DynamicZobristHash: invalid range");
        }
    }

    std::size_t update_until(std::size_t i, std::size_t end, hash_type delta, hash_type flip) {
        for (; i < end; i |= i + 1) {
            tree_[i].sum += delta;
            tree_[i].parity ^= flip;
        }
        return i;
    }

    template <bool Parity>
    hash_type query(std::size_t l, std::size_t r) const {
        hash_type result{};
        // 両端の接頭辞が共有するノードでは差分が 0 になるので、そこまでで止める。
        for (; l < r; r &= r - 1) {
            if constexpr (Parity) result ^= tree_[r - 1].parity;
            else result += tree_[r - 1].sum;
        }
        for (; r < l; l &= l - 1) {
            if constexpr (Parity) result ^= tree_[l - 1].parity;
            else result -= tree_[l - 1].sum;
        }
        return result;
    }

public:
    DynamicZobristHash(const context_type& ctx, const std::vector<T>& values)
        : DynamicZobristHash(ctx, ctx.encode(values), IdsTag{}) {}

    static DynamicZobristHash from_ids(const context_type& ctx, std::vector<int> ids) {
        return DynamicZobristHash(ctx, std::move(ids), IdsTag{});
    }

    std::size_t size() const { return ids_.size(); }
    int id_at(std::size_t i) const { return ids_.at(i); }

    void set(std::size_t i, const T& value) { set_id(i, ctx_.id(value)); }

    void set_id(std::size_t i, int id) {
        const int old = id_at(i);
        if (old == id) return;
        const auto a = ctx_.val_id(old);
        const auto b = ctx_.val_id(id);
        update_until(i, size(), b - a, a ^ b);
        ids_[i] = id;
    }

    void swap_positions(std::size_t i, std::size_t j) {
        if (i > j) std::swap(i, j);
        if (id_at(i) == id_at(j)) return;
        const auto a = ctx_.val_id(ids_[i]);
        const auto b = ctx_.val_id(ids_[j]);
        // i の更新経路上で初めて j を含むノードから先は、両点の変更が相殺される。
        const auto common = update_until(i, j, b - a, a ^ b);
        update_until(j, std::min(common, size()), a - b, a ^ b);
        std::swap(ids_[i], ids_[j]);
    }

    hash_type get(std::size_t l, std::size_t r) const {
        check_range(l, r);
        return query<false>(l, r);
    }

    // 全出現の XOR。偶数回現れる値は打ち消し合う。
    hash_type parity(std::size_t l, std::size_t r) const {
        check_range(l, r);
        return query<true>(l, r);
    }

    bool equal(std::size_t l, std::size_t r, const DynamicZobristHash& other,
               std::size_t L, std::size_t R) const {
        if (!ctx_.shares_table(other.ctx_)) {
            throw std::invalid_argument("DynamicZobristHash: different contexts");
        }
        check_range(l, r);
        other.check_range(L, R);
        return r - l == R - L && query<false>(l, r) == other.query<false>(L, R);
    }

    bool equal(std::size_t l, std::size_t r, std::size_t L, std::size_t R) const {
        return equal(l, r, *this, L, R);
    }
};

// 位置と値の組ごとに別の乱数を使う。二次元盤面は一次元に並べて渡す。
template <typename T, int Bits = 64>
class ZobristBoard {
    static_assert(Bits == 64 || Bits == 128, "ZobristBoard requires 64 or 128 bits");

public:
    using context_type = ZobristContext<T, Bits>;
    using hash_type = typename context_type::hash_type;

private:
    struct IdsTag {};
    context_type ctx_;
    std::vector<int> ids_;
    hash_type hash_{};

    ZobristBoard(const context_type& ctx, std::vector<int> ids, IdsTag)
        : ctx_(ctx), ids_(std::move(ids)) {
        for (std::size_t i = 0; i < size(); ++i) {
            hash_ ^= ctx_.position_key(i, ids_[i]);
        }
    }

public:
    ZobristBoard(const context_type& ctx, const std::vector<T>& values)
        : ZobristBoard(ctx, ctx.encode(values), IdsTag{}) {}

    static ZobristBoard from_ids(const context_type& ctx, std::vector<int> ids) {
        return ZobristBoard(ctx, std::move(ids), IdsTag{});
    }

    std::size_t size() const { return ids_.size(); }
    int id_at(std::size_t i) const { return ids_.at(i); }
    hash_type hash() const { return hash_; }

    // 盤面を変更せず、操作後のハッシュを返す。
    hash_type preview_set(std::size_t i, const T& value) const {
        return preview_set_id(i, ctx_.id(value));
    }

    hash_type preview_set_id(std::size_t i, int id) const {
        const int old = id_at(i);
        if (old == id) return hash_;
        return hash_ ^ ctx_.position_key(i, old) ^ ctx_.position_key(i, id);
    }

    hash_type preview_swap(std::size_t i, std::size_t j) const {
        const int a = id_at(i), b = id_at(j);
        if (a == b) return hash_;
        return hash_ ^ ctx_.position_key(i, a) ^ ctx_.position_key(i, b)
                     ^ ctx_.position_key(j, a) ^ ctx_.position_key(j, b);
    }

    void set(std::size_t i, const T& value) { set_id(i, ctx_.id(value)); }

    void set_id(std::size_t i, int id) {
        hash_ = preview_set_id(i, id);
        ids_[i] = id;
    }

    void swap_positions(std::size_t i, std::size_t j) {
        hash_ = preview_swap(i, j);
        std::swap(ids_[i], ids_[j]);
    }
};

#endif // DynamicZobristHash_HPP
