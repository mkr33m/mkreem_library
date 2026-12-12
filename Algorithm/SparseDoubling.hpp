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
    mutable std::array<std::unordered_map<State, Entry, Hash>, 64> memo_;

    static Value identity() {
        if constexpr (weighted) return e();
        else return 0;
    }
    static Value combine(const Value& a, const Value& b) {
        if constexpr (weighted) return op(a, b);
        else return 0;
    }
    Entry block(const State& v, int b) const {
        auto& cache = memo_[b];
        auto found = cache.find(v);
        if (found != cache.end()) return found->second;
        if (b == 0) {
            if constexpr (weighted) return cache.emplace(v, Entry(next_(v), value_(v))).first->second;
            else return cache.emplace(v, Entry(next_(v), 0)).first->second;
        }
        // Copy before the second recursive call, which may rehash its map.
        Entry a = block(v, b - 1);
        Entry z = block(a.first, b - 1);
        return cache.emplace(v, Entry(std::move(z.first), combine(a.second, z.second))).first->second;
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
    State next_vertex(const State& v) const { return block(v, 0).first; }
    State to(State v, K k) const {
        for (; k; k &= k - 1) v = block(v, doubling_detail::low_bit(k)).first;
        return v;
    }
    Result jump(State v, K k) const {
        if constexpr (!weighted) {
            return to(std::move(v), k);
        } else {
            S ans = identity();
            for (; k; k &= k - 1) {
                Entry a = block(v, doubling_detail::low_bit(k));
                ans = combine(ans, a.second);
                v = std::move(a.first);
            }
            return {std::move(v), std::move(ans)};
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
        return memo_[bit].size();
    }
    std::size_t cached_entries() const {
        std::size_t n = 0;
        for (const auto& row : memo_) n += row.size();
        return n;
    }
    void clear_cache() { for (auto& row : memo_) { row.clear(); row.rehash(0); } }
};

#endif // SparseDoubling_HPP
