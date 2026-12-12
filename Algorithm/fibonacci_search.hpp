#ifndef fibonacci_search_HPP
#define fibonacci_search_HPP

#include "detail/unimodal.hpp"

// [l, r) を含むフィボナッチ長の区間を使う。仮想的な右側の余白では f を呼ばない。
template<bool get_min = true, class T, class F, class Compare = std::less<>>
[[nodiscard]] constexpr auto fibonacci_search(T l, T r, const F& f,
        SearchTie tie = SearchTie::Left, const Compare& comp = {}) {
    using U = std::make_unsigned_t<T>;
    const U n = search_detail::width(l, r);
    search_detail::Order<get_min, Compare> order{tie, comp};
    // q, p は連続するフィボナッチ数。p <= n < q+p となるまで進める。
    U q = 1, p = 1;
    while (q <= n - p) {
        U next = q + p;
        q = p;
        p = next;
    }
    auto point = [&](U i) -> T {
        // 近い端からの距離なら符号付きの T にも収まる。
        return i <= n / 2 ? l + T(i) : r - T(n - i);
    };
    U base = 0;
    T x = point(q - 1);
    auto best = std::make_pair(x, search_detail::evaluate(f, x));
    while (p != q) {
        // 2 候補の一方は直前の勝者。右候補が範囲外なら左がそのまま残る。
        if (p <= n - base) {
            T a = point(base + q - 1), b = point(base + p - 1);
            bool known_left = best.first == a;
            T other = known_left ? b : a;
            auto value = search_detail::evaluate(f, other);
            bool left = known_left ? order.left(best.second, value) : order.left(value, best.second);
            if (left != known_left) best = std::make_pair(other, std::move(value));
            if (!left) base += q;
        }
        U prev = p - q;
        p = q;
        q = prev;
    }
    return best;
}

#endif // fibonacci_search_HPP
