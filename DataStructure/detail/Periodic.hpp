#ifndef MKREEM_PERIODIC_HPP
#define MKREEM_PERIODIC_HPP

#include <algorithm>
#include <cassert>
#include <type_traits>

namespace range1d_detail {
// 組み込み整数では途中の差分・積を符号なしで扱う。
template<class T, bool = std::is_integral_v<T>>
struct Storage { using type = T; };
template<class T>
struct Storage<T, true> {
    using type = std::conditional_t<(sizeof(T) < sizeof(unsigned)), unsigned, std::make_unsigned_t<T>>;
};
#ifdef __SIZEOF_INT128__
template<> struct Storage<__int128, false> { using type = unsigned __int128; };
#endif
template<class T> using Value = typename Storage<T>::type;

inline int checked_size(int n) {
    assert(n >= 0);
    return n;
}

// [l,r) を完全な周回と残り高々2区間に分ける。r-l が signed に収まらない場合も扱う。
template<class F>
void periodic(int n, long long l, long long r, F visit) {
    assert(l <= r);
    if (l == r) return;
    assert(n > 0);
    using U = unsigned long long;
    U length = U(r) - U(l);
    U rounds = length / U(n);
    if (rounds) visit(0, n, rounds);
    int rest = int(length % U(n));
    if (!rest) return;
    int i = int(l % n);
    if (i < 0) i += n;
    int take = std::min(n - i, rest);
    visit(i, i + take, U(1));
    if (take != rest) visit(0, rest - take, U(1));
}
} // namespace range1d_detail

#endif // MKREEM_PERIODIC_HPP
