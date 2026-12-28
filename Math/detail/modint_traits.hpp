#ifndef MODINT_TRAITS_HPP
#define MODINT_TRAITS_HPP

#include <type_traits>
#include <utility>

namespace modular::detail {
// 他のライブラリを読み込まず、正規化済みの値を val()/raw() で扱える型を判別する。
template<class T, class = void> inline constexpr bool mint_like = false;
template<class T>
inline constexpr bool mint_like<T, std::void_t<
    typename T::mint, decltype(T::mod()), decltype(T::raw(0)),
    decltype(std::declval<const T&>().val()), decltype(std::declval<const T&>().inv()),
    decltype(std::declval<const T&>().pow(1))>> =
    std::is_same_v<typename T::mint, T> && std::is_same_v<decltype(T::mod()), int> &&
    std::is_same_v<decltype(T::raw(0)), T> &&
    (std::is_same_v<decltype(std::declval<const T&>().val()), unsigned> ||
     std::is_same_v<decltype(std::declval<const T&>().val()), int>);

template<class T, class = void> inline constexpr bool fixed = false;
template<class T>
inline constexpr bool fixed<T, std::void_t<decltype(std::integral_constant<int, T::mod()>{})>> =
    mint_like<T> && T::mod() > 0;

template<class T, class = void> inline constexpr bool dynamic = false;
template<class T>
inline constexpr bool dynamic<T, std::void_t<decltype(T::set_mod(1))>> = mint_like<T> && !fixed<T>;
} // namespace modular::detail

#endif // MODINT_TRAITS_HPP
