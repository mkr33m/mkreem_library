#ifndef Doubling_HPP
#define Doubling_HPP

#include <algorithm>
#include <cstdint>
#include <limits>
#include <optional>
#include <stdexcept>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

namespace doubling_detail {
using K = std::uint64_t;
inline constexpr K unlimited = std::numeric_limits<K>::max();
inline constexpr K legacy_max = (K(1) << 60) - 1;
inline int bit_width(K x) {
#if defined(__GNUC__) || defined(__clang__)
    return x ? std::numeric_limits<unsigned long long>::digits - __builtin_clzll(x) : 0;
#else
    int b = 0;
    while (x) { ++b; x >>= 1; }
    return b;
#endif
}
inline int low_bit(K x) { // x != 0
#if defined(__GNUC__) || defined(__clang__)
    return __builtin_ctzll(x);
#else
    int b = 0;
    while (!(x & 1)) { ++b; x >>= 1; }
    return b;
#endif
}
inline void require(bool condition, const char* message) {
    if (!condition) throw std::invalid_argument(message);
}
inline int vertex_count(const std::vector<int>& p) {
    require(p.size() <= static_cast<std::size_t>(std::numeric_limits<int>::max()), "too many vertices");
    return static_cast<int>(p.size());
}
inline void validate(const std::vector<int>& p, bool terminal = true) {
    int n = vertex_count(p);
    for (int v : p) require((terminal ? -1 : 0) <= v && v < n, "invalid successor");
}
template<class I>
using signed_count = std::enable_if_t<std::is_integral_v<I> && std::is_signed_v<I>, int>;
template<class I>
K count(I k) {
    static_assert(std::is_integral_v<I>, "step count must be integral");
    if constexpr (std::is_signed_v<I>) require(k >= 0, "negative step count");
    return static_cast<K>(k);
}
} // namespace doubling_detail

template<class S = void, auto op = nullptr, auto e = nullptr>
struct Doubling;

template<auto op, auto e>
struct Doubling<void, op, e> {
    using K = doubling_detail::K;
    int N = 0;
    std::vector<std::vector<int>> next;

protected:
    K max_k_ = 0;
    bool has_terminal_ = false;
    void check_vertex(int v) const {
        if (v < -1 || v >= N) throw std::out_of_range("Doubling vertex");
    }
    void check_query(int v, K k) const {
        check_vertex(v);
        if (k > max_k_) throw std::out_of_range("Doubling: call reserve for larger K");
    }
    int required_levels(K k) const {
        return std::max(1, doubling_detail::bit_width(k));
    }
    std::vector<int> next_level() const {
        const auto& p = next.back();
        std::vector<int> row(N);
        if (has_terminal_) {
            for (int i = 0; i < N; ++i) row[i] = p[i] == -1 ? -1 : p[p[i]];
        } else {
            for (int i = 0; i < N; ++i) row[i] = p[p[i]];
        }
        return row;
    }

public:
    Doubling() = default;
    Doubling(const std::vector<int>& p, K max_k = doubling_detail::legacy_max) {
        build(p, max_k);
    }
    void build(const std::vector<int>& p, K max_k = doubling_detail::legacy_max) {
        doubling_detail::validate(p);
        const bool terminal = std::find(p.begin(), p.end(), -1) != p.end();
        // Copy before replacing, even if p aliases next[0].
        std::vector<int> base = p;
        N = static_cast<int>(base.size());
        has_terminal_ = terminal;
        next.clear();
        next.push_back(std::move(base));
        max_k_ = 0;
        reserve(max_k);
    }
    void reserve(K k) {
        if (next.empty()) next.emplace_back();
        const int want = required_levels(k);
        next.reserve(want);
        while (levels() < want) next.push_back(next_level());
        max_k_ = std::max(max_k_, k);
    }
    template<class I, doubling_detail::signed_count<I> = 0>
    Doubling(const std::vector<int>& p, I k) : Doubling(p, doubling_detail::count(k)) {}
    template<class I, doubling_detail::signed_count<I> = 0>
    void build(const std::vector<int>& p, I k) { build(p, doubling_detail::count(k)); }
    template<class I, doubling_detail::signed_count<I> = 0>
    void reserve(I k) { reserve(doubling_detail::count(k)); }

    int size() const { return N; }
    int levels() const { return static_cast<int>(next.size()); }
    K max_k() const { return max_k_; }
    int next_vertex(int v) const {
        check_vertex(v);
        return v == -1 ? -1 : next[0][v];
    }
    int to(int v, K k) const {
        check_query(v, k);
        if (has_terminal_ || v == -1) {
            for (; k && v != -1; k &= k - 1) v = next[doubling_detail::low_bit(k)][v];
        } else {
            for (; k; k &= k - 1) v = next[doubling_detail::low_bit(k)][v];
        }
        return v;
    }
    int jump(int v, K k) const { return to(v, k); }
    // Includes the start and the destination, stopping before the sentinel.
    std::vector<int> get_path(int v, K k) const {
        check_query(v, k);
        std::vector<int> path;
        while (v != -1) {
            path.push_back(v);
            if (!k) break;
            --k;
            v = next[0][v];
        }
        return path;
    }
    std::vector<int> to_all(K k) const {
        check_query(-1, k);
        if (!k) {
            std::vector<int> identity(N);
            for (int v = 0; v < N; ++v) identity[v] = v;
            return identity;
        }
        std::vector<int> ans = next[doubling_detail::low_bit(k)];
        for (k &= k - 1; k; k &= k - 1) {
            const auto& row = next[doubling_detail::low_bit(k)];
            if (has_terminal_) {
                for (int& v : ans) if (v != -1) v = row[v];
            } else {
                for (int& v : ans) v = row[v];
            }
        }
        return ans;
    }
    std::vector<int> jump_all(K k) const { return to_all(k); }

    template<class I, doubling_detail::signed_count<I> = 0>
    int to(int v, I k) const { return to(v, doubling_detail::count(k)); }
    template<class I, doubling_detail::signed_count<I> = 0>
    int jump(int v, I k) const { return to(v, doubling_detail::count(k)); }
    template<class I, doubling_detail::signed_count<I> = 0>
    std::vector<int> get_path(int v, I k) const { return get_path(v, doubling_detail::count(k)); }
    template<class I, doubling_detail::signed_count<I> = 0>
    std::vector<int> to_all(I k) const { return to_all(doubling_detail::count(k)); }
    template<class I, doubling_detail::signed_count<I> = 0>
    std::vector<int> jump_all(I k) const { return to_all(doubling_detail::count(k)); }
};

template<class S, auto op, auto e>
struct Doubling : private Doubling<> {
    using Doubling<>::N;
    using Doubling<>::next;
    using Doubling<>::size;
    using Doubling<>::levels;
    using Doubling<>::max_k;
    using Doubling<>::next_vertex;
    using Doubling<>::to;
    using Doubling<>::to_all;
    using Doubling<>::get_path;
    using K = doubling_detail::K;
    std::vector<std::vector<S>> db;

    Doubling() = default;
    Doubling(const std::vector<int>& p, const std::vector<S>& values,
             K max_k = doubling_detail::legacy_max) {
        build(p, values, max_k);
    }
    void build(const std::vector<int>& p, const std::vector<S>& values,
               K max_k = doubling_detail::legacy_max) {
        doubling_detail::require(p.size() == values.size(), "Doubling: size mismatch");
        doubling_detail::validate(p);
        const bool terminal = std::find(p.begin(), p.end(), -1) != p.end();
        std::vector<int> base_p = p;
        std::vector<S> base_v = values;
        N = static_cast<int>(base_p.size());
        has_terminal_ = terminal;
        next.clear();
        db.clear();
        next.push_back(std::move(base_p));
        db.push_back(std::move(base_v));
        max_k_ = 0;
        reserve(max_k);
    }
    void reserve(K k) {
        if (next.empty()) { next.emplace_back(); db.emplace_back(); }
        const int want = required_levels(k);
        next.reserve(want);
        db.reserve(want);
        while (levels() < want) {
            const auto& p = next.back();
            const auto& a = db.back();
            std::vector<S> row;
            // Build both rows in one pass. Keep construction from values for
            // types that have no default constructor or cannot be assigned.
            std::vector<int> dest(N);
            if constexpr (std::is_arithmetic_v<S> && !std::is_same_v<S, bool>) {
                row.resize(N);
                if (!has_terminal_) {
                    for (int v = 0; v < N; ++v) {
                        int u = p[v];
                        dest[v] = p[u];
                        row[v] = op(a[v], a[u]);
                    }
                } else {
                    for (int v = 0; v < N; ++v) {
                        int u = p[v];
                        dest[v] = u == -1 ? -1 : p[u];
                        row[v] = u == -1 ? a[v] : op(a[v], a[u]);
                    }
                }
            } else {
                row.reserve(N);
                for (int v = 0; v < N; ++v) {
                    int u = p[v];
                    dest[v] = u == -1 ? -1 : p[u];
                    row.push_back(u == -1 ? a[v] : op(a[v], a[u]));
                }
            }
            db.push_back(std::move(row));
            next.push_back(std::move(dest));
        }
        max_k_ = std::max(max_k_, k);
    }
    template<class I, doubling_detail::signed_count<I> = 0>
    Doubling(const std::vector<int>& p, const std::vector<S>& a, I k)
        : Doubling(p, a, doubling_detail::count(k)) {}
    template<class I, doubling_detail::signed_count<I> = 0>
    void build(const std::vector<int>& p, const std::vector<S>& a, I k) {
        build(p, a, doubling_detail::count(k));
    }
    template<class I, doubling_detail::signed_count<I> = 0>
    void reserve(I k) { reserve(doubling_detail::count(k)); }

    std::pair<int, S> jump(int v, K k) const {
        check_query(v, k);
        if (!k || v == -1) return {v, e()};
        int first = doubling_detail::low_bit(k);
        S acc = db[first][v];
        v = next[first][v];
        for (k &= k - 1; k && v != -1; k &= k - 1) {
            int b = doubling_detail::low_bit(k);
            acc = op(acc, db[b][v]);
            v = next[b][v];
        }
        return {v, std::move(acc)};
    }
    S prod(int v, K k) const { return jump(v, k).second; }
    S prod(int v, K l, K r) const {
        doubling_detail::require(l <= r, "Doubling: invalid interval");
        check_query(v, r);
        if (l == r) return e();
        return prod(to(v, l), r - l);
    }
    std::vector<std::pair<int, S>> jump_all(K k) const {
        check_query(-1, k);
        std::vector<std::pair<int, S>> ans;
        ans.reserve(N);
        if (!k) {
            for (int v = 0; v < N; ++v) ans.emplace_back(v, e());
            return ans;
        }
        int first = doubling_detail::low_bit(k);
        for (int v = 0; v < N; ++v) ans.emplace_back(next[first][v], db[first][v]);
        for (k &= k - 1; k; k &= k - 1) {
            int b = doubling_detail::low_bit(k);
            const auto& val = db[b];
            const auto& p = next[b];
            for (auto& a : ans) if (a.first != -1) {
                a.second = op(a.second, val[a.first]);
                a.first = p[a.first];
            }
        }
        return ans;
    }
    std::vector<S> prod_all(K k) const {
        check_query(-1, k);
        if (!k) return std::vector<S>(N, e());
        int first = doubling_detail::low_bit(k);
        std::vector<S> ans = db[first];
        k &= k - 1;
        if (!k) return ans;
        std::vector<int> pos = next[first];
        for (; k; k &= k - 1) {
            int b = doubling_detail::low_bit(k);
            const auto& val = db[b];
            const auto& p = next[b];
            for (int i = 0; i < N; ++i) if (pos[i] != -1) {
                ans[i] = op(ans[i], val[pos[i]]);
                pos[i] = p[pos[i]];
            }
        }
        return ans;
    }

    template<class I, doubling_detail::signed_count<I> = 0>
    std::pair<int, S> jump(int v, I k) const { return jump(v, doubling_detail::count(k)); }
    template<class I, doubling_detail::signed_count<I> = 0>
    S prod(int v, I k) const { return prod(v, doubling_detail::count(k)); }
    template<class L, class R, std::enable_if_t<
        std::is_integral_v<L> && std::is_integral_v<R> &&
        (std::is_signed_v<L> || std::is_signed_v<R>), int> = 0>
    S prod(int v, L l, R r) const {
        return prod(v, doubling_detail::count(l), doubling_detail::count(r));
    }
    template<class I, doubling_detail::signed_count<I> = 0>
    std::vector<std::pair<int, S>> jump_all(I k) const { return jump_all(doubling_detail::count(k)); }
    template<class I, doubling_detail::signed_count<I> = 0>
    std::vector<S> prod_all(I k) const { return prod_all(doubling_detail::count(k)); }

    // pred(e()) must be true and true -> false along the (identity-padded) orbit.
    template<class Pred>
    std::tuple<K, int, S> max_right_jump(int v, Pred pred, K limit) const {
        check_query(v, limit);
        S acc = e();
        doubling_detail::require(pred(acc), "Doubling: pred(e()) must be true");
        K used = 0;
        for (int b = doubling_detail::bit_width(limit) - 1; b >= 0; --b) {
            K len = K(1) << b;
            if (len > limit - used) continue;
            if (v == -1) { used = limit; break; }
            S candidate = op(acc, db[b][v]);
            if (pred(candidate)) {
                used += len;
                acc = std::move(candidate);
                v = next[b][v];
            }
        }
        return {used, v, std::move(acc)};
    }
    template<class Pred>
    K max_right(int v, Pred pred, K limit) const {
        return std::get<0>(max_right_jump(v, pred, limit));
    }
    template<class Pred>
    std::optional<K> first_false(int v, Pred pred, K limit) const {
        K k = max_right(v, pred, limit);
        if (k == limit) return std::nullopt;
        return k + 1;
    }
    // pred must be false -> true. A true identity is allowed.
    template<class Pred>
    std::optional<K> min_steps(int v, Pred pred, K limit) const {
        check_query(v, limit);
        if (pred(e())) return K(0);
        return first_false(v, [&](const S& x) { return !pred(x); }, limit);
    }
    template<class Pred, class I, doubling_detail::signed_count<I> = 0>
    std::tuple<K, int, S> max_right_jump(int v, Pred pred, I limit) const {
        return max_right_jump(v, pred, doubling_detail::count(limit));
    }
    template<class Pred, class I, doubling_detail::signed_count<I> = 0>
    K max_right(int v, Pred pred, I limit) const {
        return max_right(v, pred, doubling_detail::count(limit));
    }
    template<class Pred, class I, doubling_detail::signed_count<I> = 0>
    std::optional<K> first_false(int v, Pred pred, I limit) const {
        return first_false(v, pred, doubling_detail::count(limit));
    }
    template<class Pred, class I, doubling_detail::signed_count<I> = 0>
    std::optional<K> min_steps(int v, Pred pred, I limit) const {
        return min_steps(v, pred, doubling_detail::count(limit));
    }
};

#endif // Doubling_HPP
