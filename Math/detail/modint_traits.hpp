#ifndef MODINT_TRAITS_HPP
#define MODINT_TRAITS_HPP

#include <type_traits>

// 演算側で両方のライブラリを読み込まず、法が既知の型だけを高速化する。
namespace atcoder {
template<int m, std::enable_if_t<(1 <= m)>*> struct static_modint;
template<int id> struct dynamic_modint;
}

namespace modular::detail {
template<int M> struct Fixed;
template<int Id> class Runtime;
template<class Policy> class Number;

template<class T> inline constexpr bool fixed = false;
template<int M> inline constexpr bool fixed<Number<Fixed<M>>> = true;
template<int M, std::enable_if_t<(1 <= M)>* P>
inline constexpr bool fixed<atcoder::static_modint<M, P>> = true;

template<class T> inline constexpr bool dynamic = false;
template<int Id> inline constexpr bool dynamic<Number<Runtime<Id>>> = true;
template<int Id> inline constexpr bool dynamic<atcoder::dynamic_modint<Id>> = true;
} // namespace modular::detail

#endif // MODINT_TRAITS_HPP
