#ifndef ZobristQueries_HPP
#define ZobristQueries_HPP

#include <algorithm>
#include <climits>
#include <cstddef>
#include <cstdint>
#include <map>
#include <stdexcept>
#include <utility>
#include <vector>

// ZobristHash.hpp から読み込む。

namespace zobrist_detail {
inline int query_size(std::size_t n) {
    if (n > INT_MAX) throw std::length_error("Zobrist query size");
    return int(n);
}

// 巨大な共通辞書の一部だけを使う場合も領域を配列長に抑える。
class LastOccurrence {
    std::vector<int> last_;
    std::map<int, int> sparse_;

public:
    LastOccurrence(int universe, int n) {
        if (universe <= 4LL * n) last_.assign(universe, -1);
    }

    int update(int id, int i) {
        if (!last_.empty()) return std::exchange(last_[id], i);
        return std::exchange(sparse_.try_emplace(id, -1).first->second, i);
    }
};
} // namespace zobrist_detail

// 静的な配列の任意の半開区間について、異なる値のハッシュを一度ずつ XOR する。
template <typename T, int Bits = 64>
class ZobristDistinct {
public:
    using context_type = ZobristContext<T, Bits>;
    using hash_type = typename context_type::hash_type;

private:
    struct IdsTag {};
    struct Block {
        std::uint64_t mask = 0;
        int before = 0;
    };
    struct Level {
        std::vector<Block> blocks;
        std::vector<hash_type> pref;

        int zeros(int i) const {
            const Block& b = blocks[i / 64];
            const auto mask = (std::uint64_t{1} << (i % 64)) - 1;
            return b.before + __builtin_popcountll(b.mask & mask);
        }
    };

    std::vector<hash_type> parity_;
    std::vector<int> offset_;
    std::vector<Level> levels_;
    int high_ = 0;

    ZobristDistinct(const context_type& ctx, const std::vector<int>& ids, IdsTag) {
        const int n = zobrist_detail::query_size(ids.size());
        parity_.resize(ids.size() + 1);
        offset_.resize(ids.size() + 1);
        std::vector<int> keys;
        {
            zobrist_detail::LastOccurrence last(ctx.size(), n);
            for (int i = 0; i < n; ++i) {
                parity_[i + 1] = parity_[i] ^ ctx.val_id(ids[i]);
                const int p = last.update(ids[i], i);
                if (p >= 0) keys.push_back(n - 1 - p);
                offset_[i + 1] = int(keys.size());
            }
        }
        if (keys.empty()) return;

        // 前回位置 p を持つ要素だけで Wavelet Matrix を作る。各段では
        // 0 側の累積 XOR だけを保存し、分岐の順位は 64 要素単位で求める。
        high_ = 1;
        while (high_ <= n / 2) high_ *= 2;
        std::vector<int> next(keys.size());
        for (int mask = high_; mask; mask >>= 1) {
            Level& level = levels_.emplace_back();
            level.blocks.resize(keys.size() / 64 + 1);
            for (std::size_t i = 0; i < keys.size(); ++i) {
                if (!(keys[i] & mask))
                    level.blocks[i / 64].mask |= std::uint64_t{1} << (i % 64);
            }
            int count = 0;
            for (Block& b : level.blocks) {
                b.before = count;
                count += __builtin_popcountll(b.mask);
            }
            level.pref.resize(std::size_t(count) + 1);
            int zero = 0, one = count;
            for (int key : keys) {
                if (key & mask) next[one++] = key;
                else {
                    level.pref[zero + 1] = level.pref[zero] ^ ctx.val_id(ids[n - 1 - key]);
                    next[zero++] = key;
                }
            }
            keys.swap(next);
        }
    }

public:
    ZobristDistinct(const context_type& ctx, const std::vector<T>& a)
        : ZobristDistinct(ctx, ctx.encode(a), IdsTag{}) {}

    static ZobristDistinct from_ids(const context_type& ctx, const std::vector<int>& ids) {
        return ZobristDistinct(ctx, ids, IdsTag{});
    }

    std::size_t size() const { return parity_.size() - 1; }

    hash_type get(std::size_t l, std::size_t r) const {
        if (l > r || r > size()) throw std::out_of_range("ZobristDistinct: invalid range");
        if (l == r) return {};
        hash_type ans = parity_[r] ^ parity_[l];
        // i < r かつ p >= l の重複を取り消す。p < i なので i >= l も満たす。
        // キーを逆順にしたので条件は key < n-l となる。
        const int limit = int(size() - l);
        int a = 0, b = offset_[r], mask = high_;
        for (const Level& level : levels_) {
            if (a == b) break;
            const int x = level.zeros(a), y = level.zeros(b);
            if (limit & mask) {
                ans ^= level.pref[y] ^ level.pref[x];
                const int base = int(level.pref.size() - 1);
                a = base + (a - x);
                b = base + (b - y);
            } else {
                a = x;
                b = y;
            }
            mask >>= 1;
        }
        return ans;
    }
};

// クエリを右端でバケット分けする。前回位置だけを Fenwick 木で更新すれば、
// 全出現の XOR から重複分を 1 回の接頭辞クエリで取り消せる。
template <typename T, int Bits>
auto zobrist_distinct_queries_from_ids(const ZobristContext<T, Bits>& ctx,
                                       const std::vector<int>& ids,
                                       const std::vector<std::pair<int, int>>& ranges) {
    using H = typename ZobristContext<T, Bits>::hash_type;
    const int n = zobrist_detail::query_size(ids.size());
    const int q = zobrist_detail::query_size(ranges.size());
    std::vector<int> head(ids.size() + 1, -1), next(q);
    for (int i = 0; i < q; ++i) {
        const auto [l, r] = ranges[i];
        if (l < 0 || l > r || r > n) throw std::out_of_range("Zobrist distinct range");
        next[i] = std::exchange(head[r], i);
    }
    std::vector<H> ans(q), parity(ids.size() + 1), tree(ids.size() + 1);
    zobrist_detail::LastOccurrence last(ctx.size(), n);
    for (std::size_t r = 0; r <= ids.size(); ++r) {
        if (r) {
            const int id = ids[r - 1];
            const auto key = ctx.val_id(id);
            parity[r] = parity[r - 1] ^ key;
            const int p = last.update(id, int(r) - 1);
            if (p >= 0) {
                for (std::size_t j = n - p; j <= ids.size(); j += j & -j)
                    tree[j] ^= key;
            }
        }
        for (int i = head[r]; i >= 0; i = next[i]) {
            const int l = ranges[i].first;
            ans[i] = parity[r] ^ parity[l];
            for (int j = n - l; j; j &= j - 1) ans[i] ^= tree[j];
        }
    }
    return ans;
}

template <typename T, int Bits>
auto zobrist_distinct_queries(const ZobristContext<T, Bits>& ctx, const std::vector<T>& a,
                              const std::vector<std::pair<int, int>>& ranges) {
    return zobrist_distinct_queries_from_ids(ctx, ctx.encode(a), ranges);
}

// 接頭辞に現れる集合だけを比較する場合は、初出順の番号を使い衝突なしで判定できる。
template <typename T>
class PrefixSetEquality {
    std::vector<int> left_, right_;
    PrefixSetEquality() = default;

    template <class U, class Rank>
    void build(const std::vector<U>& a, const std::vector<U>& b, Rank rank) {
        zobrist_detail::query_size(a.size());
        zobrist_detail::query_size(b.size());
        left_.reserve(a.size() + 1);
        right_.reserve(b.size() + 1);
        left_.push_back(0);
        right_.push_back(0);
        int count = 0;
        for (const auto& x : a) {
            int& k = rank(x);
            if (!k) k = ++count;
            left_.push_back(count);
        }
        // B の異なる値がすべて A にあり、番号の最大値が種類数 d と一致する
        // ときに限って、B の集合はちょうど A の初出順の先頭 d 個になる。
        int distinct = 0, highest = 0;
        bool outside = false;
        for (const auto& x : b) {
            int& k = rank(x);
            if (!k) outside = true;
            if (k > 0) {
                ++distinct;
                highest = std::max(highest, k);
                k = -1;
            }
            right_.push_back(!outside && highest == distinct ? distinct : -1);
        }
    }

public:
    PrefixSetEquality(const std::vector<T>& a, const std::vector<T>& b) {
        // 辞書は値から ID への変換だけに利用し、乱数の一致は判定に使わない。
        const ZobristContext<T> ctx(a);
        std::vector<int> ranks(std::size_t(ctx.size()) + 1);
        build(a, b, [&](const T& x) -> int& { return ranks[ctx.find_id(x) + 1]; });
    }

    static PrefixSetEquality from_ids(const std::vector<int>& a, const std::vector<int>& b,
                                      int universe) {
        if (universe < 0) throw std::invalid_argument("PrefixSetEquality: negative universe");
        PrefixSetEquality result;
        std::vector<int> ranks(universe);
        result.build(a, b, [&](int id) -> int& { return ranks.at(id); });
        return result;
    }

    bool equal(std::size_t x, std::size_t y) const {
        return left_.at(x) == right_.at(y);
    }
};

#endif // ZobristQueries_HPP
