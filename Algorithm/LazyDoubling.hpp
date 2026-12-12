#ifndef LazyDoubling_HPP
#define LazyDoubling_HPP

#include "SparseDoubling.hpp"

// Finite indexed states with lazy per-(vertex, bit) memoization and -1 terminal.
template<class S = void, auto op = nullptr, auto e = nullptr>
class LazyDoubling {
    static constexpr bool weighted = !std::is_void_v<S>;
    using Value = std::conditional_t<weighted, S, int>;
    int n_;
    SparseDoubling<int, S, op, e> impl_;

    static std::function<int(const int&)> succession(int n, std::function<int(int)> f) {
        doubling_detail::require(n >= 0 && bool(f), "LazyDoubling: invalid size or callback");
        return [n, f = std::move(f)](int v) {
            if (v == -1) return -1;
            int u = f(v);
            if (u < -1 || u >= n) throw std::out_of_range("LazyDoubling successor");
            return u;
        };
    }
    static std::function<Value(const int&)> values(std::function<Value(int)> f) {
        doubling_detail::require(bool(f), "LazyDoubling: empty value callback");
        return [f = std::move(f)](int v) { return v == -1 ? e() : f(v); };
    }
    void check(int v) const {
        if (v < -1 || v >= n_) throw std::out_of_range("LazyDoubling vertex");
    }

public:
    using K = std::uint64_t;
    using Result = typename SparseDoubling<int, S, op, e>::Result;

    LazyDoubling(int n, std::function<int(int)> f)
        : n_(n), impl_(succession(n, std::move(f))) {}
    LazyDoubling(int n, std::function<int(int)> f, std::function<Value(int)> value)
        : n_(n), impl_(succession(n, std::move(f)), values(std::move(value))) {}
    explicit LazyDoubling(const std::vector<int>& p)
        : LazyDoubling(doubling_detail::vertex_count(p), [p](int v) { return p[v]; }) {
        doubling_detail::validate(p);
    }
    LazyDoubling(const std::vector<int>& p, const std::vector<Value>& a)
        : LazyDoubling(doubling_detail::vertex_count(p), [p](int v) { return p[v]; },
                       [a](int v) { return a[v]; }) {
        doubling_detail::validate(p);
        doubling_detail::require(p.size() == a.size(), "LazyDoubling: size mismatch");
    }
    int size() const { return n_; }
    int next_vertex(int v) const { check(v); return impl_.next_vertex(v); }
    int to(int v, K k) const { check(v); return impl_.to(v, k); }
    Result jump(int v, K k) const { check(v); return impl_.jump(v, k); }
    Value prod(int v, K k) const { check(v); return impl_.prod(v, k); }
    Value prod(int v, K l, K r) const { check(v); return impl_.prod(v, l, r); }
    std::size_t cached_entries() const { return impl_.cached_entries(); }
    std::size_t cached_states(int bit) const { return impl_.cached_states(bit); }
    void clear_cache() { impl_.clear_cache(); }
};

#endif // LazyDoubling_HPP
