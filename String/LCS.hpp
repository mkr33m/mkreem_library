#ifndef LCS_HPP
#define LCS_HPP

#include <string>
#include <type_traits>
#include <utility>
#include <vector>
#include "detail/sequence_dp.hpp"

// 最長共通部分列。長さだけならビット並列 DP 一回で済む。
template<class A, class B>
int lcs_length(const A& a, const B& b) {
    namespace seq = mkreem_sequence_detail;
    return seq::orient(seq::view(a), seq::view(b), [](auto x, auto y, bool) {
        return seq::distance<false>(x, y);
    });
}

template<class A, class B>
std::vector<std::pair<int, int>> lcs_indices(const A& a, const B& b) {
    namespace seq = mkreem_sequence_detail;
    std::vector<std::pair<int, int>> result;
    seq::orient(seq::view(a), seq::view(b), [&](auto x, auto y, bool flip) {
        auto emit = [&](int i, int j) {
            if (flip) std::swap(i, j);
            result.emplace_back(i, j);
        };
        seq::trace<false>(x, y, emit);
    });
    return result;
}

// 文字列なら std::string、それ以外なら第一引数の要素型の vector を返す。
template<class A, class B>
auto longest_common_subsequence(const A& a, const B& b) {
    namespace seq = mkreem_sequence_detail;
    const auto& s = seq::view(a);
    using T = seq::Element<decltype(s)>;
    using Result = std::conditional_t<std::is_convertible_v<const A&, std::string_view>,
                                      std::string, std::vector<T>>;
    Result result;
    seq::orient(s, seq::view(b), [&](auto x, auto y, bool flip) {
        auto emit = [&](int i, int j) { result.push_back(s[flip ? j : i]); };
        seq::trace<false>(x, y, emit);
    });
    return result;
}

#endif // LCS_HPP
