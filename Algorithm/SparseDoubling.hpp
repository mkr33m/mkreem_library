#ifndef SparseDoubling_HPP
#define SparseDoubling_HPP

#include "Doubling.hpp"
#include <array>
#include <functional>
#include <type_traits>
#include <unordered_map>

// A deterministic successor and (optionally) source-state value; no dense indexing.
template<class State, class S = void, auto op = nullptr, auto e = nullptr,
         class Hash = std::hash<State>>
class SparseDoubling {
    static constexpr bool weighted = !std::is_void_v<S>;
    using Value = std::conditional_t<weighted, S, int>;
    using Entry = std::pair<State, Value>;
    std::function<State(const State&)> next_;
    std::function<Value(const State&)> value_;
    // Asking for block b also needs (v, 0), ..., (v, b-1). Store that
    // contiguous prefix for every state and hash only at the entry point.
    using Index = std::size_t;
    using Block = std::conditional_t<weighted, std::pair<Index, Value>, Index>;
    struct Node {
        State state;
        std::vector<Block> blocks;
    };
    mutable std::unordered_map<State, Index, Hash> ids_;
    mutable std::vector<Node> nodes_;
    mutable std::array<std::size_t, 64> counts_{};

    Index index(const State& v) const {
        auto it = ids_.find(v);
        if (it != ids_.end()) return it->second;
        const Index id = nodes_.size();
        nodes_.push_back({v, {}});
        try {
            ids_.emplace(v, id);
        } catch (...) {
            nodes_.pop_back();
            throw;
        }
        return id;
    }
    static Index dest(const Block& x) {
        if constexpr (weighted) return x.first;
        else return x;
    }
    const Block& block(Index id, int bit) const {
        if (bit >= static_cast<int>(nodes_[id].blocks.size())) extend(id, bit);
        return nodes_[id].blocks[bit];
    }
    void extend(Index id, int bit) const {
        int b = static_cast<int>(nodes_[id].blocks.size());
        if (!b) {
            // index() and recursive calls can relocate nodes_. Use indices,
            // then reacquire both rows before constructing the new block.
            Index u = index(next_(nodes_[id].state));
            nodes_[id].blocks.reserve(bit + 1);
            if constexpr (weighted) {
                Value value = value_(nodes_[id].state);
                nodes_[id].blocks.emplace_back(u, std::move(value));
            } else {
                nodes_[id].blocks.push_back(u);
            }
            ++counts_[0];
            ++b;
        }
        for (; b <= bit; ++b) {
            Index mid = dest(nodes_[id].blocks[b - 1]);
            const auto& second = block(mid, b - 1);
            auto& row = nodes_[id].blocks;
            if constexpr (weighted) {
                Block combined{second.first, op(row.back().second, second.second)};
                row.push_back(std::move(combined));
            } else {
                Index target = second;
                row.push_back(target);
            }
            ++counts_[b];
        }
    }

public:
    using K = std::uint64_t;
    using Result = std::conditional_t<weighted, Entry, State>;

    explicit SparseDoubling(std::function<State(const State&)> next)
        : next_(std::move(next)) {
        static_assert(!weighted, "a value function is required");
        doubling_detail::require(bool(next_), "SparseDoubling: empty successor");
    }
    SparseDoubling(std::function<State(const State&)> next,
                   std::function<Value(const State&)> value)
        : next_(std::move(next)), value_(std::move(value)) {
        static_assert(weighted, "value function only for monoid version");
        doubling_detail::require(bool(next_) && bool(value_), "SparseDoubling: empty callback");
    }
    State next_vertex(const State& v) const { return to(v, 1); }
    State to(State v, K k) const {
        if (!k) return v;
        Index id = index(v);
        for (; k; k &= k - 1) id = dest(block(id, doubling_detail::low_bit(k)));
        return nodes_[id].state;
    }
    Result jump(State v, K k) const {
        if constexpr (!weighted) {
            return to(std::move(v), k);
        } else {
            if (!k) return {std::move(v), e()};
            Index id = index(v);
            S ans = e();
            for (; k; k &= k - 1) {
                const auto& a = block(id, doubling_detail::low_bit(k));
                ans = op(ans, a.second);
                id = a.first;
            }
            return {nodes_[id].state, std::move(ans)};
        }
    }
    Value prod(State v, K k) const {
        static_assert(weighted, "prod only for monoid version");
        return jump(std::move(v), k).second;
    }
    Value prod(State v, K l, K r) const {
        doubling_detail::require(l <= r, "SparseDoubling: invalid interval");
        return prod(to(std::move(v), l), r - l);
    }
    std::size_t cached_states(int bit) const {
        if (bit < 0 || bit >= 64) throw std::out_of_range("SparseDoubling level");
        return counts_[bit];
    }
    std::size_t cached_entries() const {
        std::size_t n = 0;
        for (auto count : counts_) n += count;
        return n;
    }
    void clear_cache() {
        ids_.clear();
        ids_.rehash(0);
        std::vector<Node>().swap(nodes_);
        counts_.fill(0);
    }
};

#endif // SparseDoubling_HPP
