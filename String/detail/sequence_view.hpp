#ifndef MKREEM_SEQUENCE_VIEW_HPP
#define MKREEM_SEQUENCE_VIEW_HPP

#include <algorithm>
#include <climits>
#include <iterator>
#include <stdexcept>
#include <string_view>
#include <type_traits>
#include <utility>

namespace mkreem_sequence_detail {
// 文字列リテラルは末尾の '\0' を含めない。整数の配列もそのまま参照する。
template<class S>
decltype(auto) view(const S& s) {
    if constexpr (std::is_array_v<S> && std::is_same_v<std::remove_extent_t<S>, char>) {
        return std::string_view(s, std::find(s, s + std::extent_v<S>, '\0') - s);
    } else if constexpr (std::is_convertible_v<const S&, std::string_view>) {
        return std::string_view(s);
    } else {
        return (s);
    }
}

template<class S>
using Element = std::decay_t<decltype(std::declval<const S&>()[0])>;

template<class S>
int length(const S& s) {
    if (std::size(s) >= INT_MAX) throw std::length_error("sequence too long");
    return int(std::size(s));
}
} // namespace mkreem_sequence_detail

#endif // MKREEM_SEQUENCE_VIEW_HPP
