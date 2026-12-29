#ifndef Input_HPP
#define Input_HPP

#include "INT128.hpp"
#include "detail/default_io.hpp"
#include <array>
#include <climits>
#include <cstddef>
#include <iostream>
#include <string>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

#ifdef INPUT_FASTIO
#include <sstream>
#include <string_view>
#endif

namespace input {

#ifdef INPUT_FASTIO
// FastInput.hpp から、最初の include で選ばれた入力方式を確認する。
#define CP_INPUT_FASTIO_ACTIVE
inline FastIO io;
#endif

namespace detail {

#ifdef INPUT_FASTIO
template <class T>
constexpr bool direct = std::is_same_v<T, std::string> ||
    (std::is_integral_v<T> && sizeof(T) <= 8 && !std::is_same_v<T, bool> &&
     !std::is_same_v<T, char> && !std::is_same_v<T, signed char> && !std::is_same_v<T, unsigned char>);
#endif

template <class Extract>
struct Reader {
    Extract extract;

    template <class T>
    bool one(T& x) const {
#ifdef INPUT_FASTIO
        if constexpr (direct<T>) {
            return io.read(x);
        } else if constexpr (std::is_same_v<T, char> || std::is_same_v<T, signed char> ||
                             std::is_same_v<T, unsigned char>) {
            char c;
            if (!io.read_char(c)) return false;
            x = static_cast<T>(c);
            return true;
        } else {
            // 浮動小数点や __int128_t も先読み済みの入力から 1 語だけ取り出す。
            std::string token;
            if (!io.read(token)) return false;
            std::istringstream in(token);
            return extract(in, x) && in.rdbuf()->in_avail() == 0;
        }
#else
        return extract(std::cin, x);
#endif
    }

    template <class A, class B>
    bool one(std::pair<A, B>& p) const {
        return many(p.first, p.second);
    }

    template <class... Args>
    bool one(std::tuple<Args...>& t) const {
        return std::apply([&](auto&... xs) { return many(xs...); }, t);
    }

    template <class Bit>
    bool read_bit(Bit bit) const {
        bool x;
        if (!one(x)) return false;
        bit = x;
        return true;
    }

    template <class T, class Alloc>
    bool one(std::vector<T, Alloc>& v) const {
#ifdef INPUT_FASTIO
        if constexpr (direct<T>) return io.read_n(v.data(), v.size());
#endif
        if constexpr (std::is_same_v<T, bool>) {
            for (auto bit : v) if (!read_bit(bit)) return false;
        } else {
            for (auto& x : v) if (!one(x)) return false;
        }
        return true;
    }

    template <class... Args>
    bool many(Args&... xs) const {
#ifdef INPUT_FASTIO
        if constexpr (sizeof...(Args) == 2 && (direct<Args> && ...)) return io.read(xs...);
#endif
        return (one(xs) && ...);
    }

    template <class... Args>
    void read(Args&... xs) const {
        if (std::cin && !many(xs...)) std::cin.setstate(std::ios::failbit);
    }

    template <class V, class... Vectors>
    void zip(V& first, Vectors&... rest) const {
        if (!std::cin) return;
        for (std::size_t i = 0; i < first.size(); ++i) {
            if constexpr (std::is_same_v<typename V::value_type, bool>) {
                if (read_bit(first[i]) && (read_bit(rest[i]) && ...)) continue;
            } else if (many(first[i], rest[i]...)) {
                continue;
            }
            std::cin.setstate(std::ios::failbit);
            break;
        }
    }
};

template <class Extract>
Reader(Extract) -> Reader<Extract>;

// 宣言マクロが作る数値に限り、入力が途中で終わっても未初期化にしない。
template <class T>
void initialize(T& x) {
    if constexpr (std::is_arithmetic_v<T> || std::is_same_v<T, __int128_t> ||
                  std::is_same_v<T, __uint128_t>) x = T{};
}

inline void decrement(int& x) {
    if (x == INT_MIN) std::cin.setstate(std::ios::failbit);
    else --x;
}

inline void decrement(std::vector<int>& v) {
    for (int& x : v) decrement(x);
}

template <class... Args>
void to_zero_based(Args&... xs) {
    if (std::cin) (decrement(xs), ...);
}

} // namespace detail

// 配列マクロでは呼び出し側で定義した operator>> も使えるようにする。
#define CP_INPUT_READER \
    ::input::detail::Reader{[](auto& cp_input_stream, auto& cp_input_value) { \
        return static_cast<bool>(cp_input_stream >> cp_input_value); \
    }}
#define CP_INPUT_READ(...) CP_INPUT_READER.read(__VA_ARGS__)
#define CP_INPUT_ZIP(...) CP_INPUT_READER.zip(__VA_ARGS__)

template <class T, class... Args>
void read(T& x, Args&... xs) {
    CP_INPUT_READ(x, xs...);
}

namespace detail {
template <class... Args>
void read_new(Args&... xs) {
    (initialize(xs), ...);
    ::input::read(xs...);
}

} // namespace detail
} // namespace input

namespace contest_io_detail {
#ifdef INPUT_FASTIO
template<>
struct DefaultIO<void> {
    static constexpr bool fast = true;

    template<class... Args>
    static bool read(Args&... xs) {
        ::input::read(xs...);
        return static_cast<bool>(std::cin);
    }

    template<class T>
    static void put(const T& x) {
        auto& io = ::input::io;
        if constexpr (std::is_same_v<T, char> || std::is_same_v<T, signed char> ||
                      std::is_same_v<T, unsigned char>) {
            io.put(static_cast<char>(x));
        } else if constexpr (std::is_same_v<T, bool>) {
            io.put(x ? '1' : '0');
        } else if constexpr (std::is_integral_v<T> && sizeof(T) <= 8) {
            io.write_int(x);
        } else if constexpr (std::is_convertible_v<const T&, std::string_view>) {
            io.write_bytes(x);
        } else {
            // 実数・128 bit 整数・独自型も同じ出力バッファへ送る。
            std::ostringstream s;
            s.flags(std::cout.flags());
            s.precision(std::cout.precision());
            s << x;
            io.write_bytes(s.str());
        }
    }
};
#endif

template<class T>
void put(const T& x) {
#ifdef INPUT_FASTIO
    DefaultIO<>::put(x);
#else
    std::cout << x;
#endif
}

// 空の配列や tuple の前後に余分な空白を入れない。
struct Line {
    bool first = true;

    template<class T>
    void append(const T& x) {
        if (!first) put(' ');
        first = false;
        contest_io_detail::put(x);
    }
    template<class T, class Alloc>
    void append(const std::vector<T, Alloc>& v) {
        for (const auto& x : v) append(x);
    }
    template<class T, std::size_t N>
    void append(const std::array<T, N>& a) {
        for (const auto& x : a) append(x);
    }
    template<class A, class B>
    void append(const std::pair<A, B>& p) {
        append(p.first);
        append(p.second);
    }
    template<class... Args>
    void append(const std::tuple<Args...>& t) {
        std::apply([&](const auto&... xs) { (append(xs), ...); }, t);
    }
};

} // namespace contest_io_detail

template<class... Args>
void out(const Args&... xs) {
    if constexpr (sizeof...(xs) != 0) {
        contest_io_detail::Line line;
        (line.append(xs), ...);
    }
    contest_io_detail::put('\n');
}

#ifdef INPUT_FASTIO
// 整数・文字列の配列だけの行は FastIO の一括変換を使う。
template<class T, class Alloc, std::enable_if_t<input::detail::direct<T>, int> = 0>
void out(const std::vector<T, Alloc>& v) {
    input::io.write_range(v);
}
#endif

inline void yesno(bool ok) {
    ::out(ok ? "Yes" : "No");
}

#define READ(type, ...) \
    type __VA_ARGS__; \
    ::input::detail::read_new(__VA_ARGS__)
#define INT(...) READ(int, __VA_ARGS__)
#define LL(...) READ(long long, __VA_ARGS__)
#define DOUBLE(...) READ(double, __VA_ARGS__)
#define LD(...) READ(long double, __VA_ARGS__)
#define STRING(...) READ(std::string, __VA_ARGS__)
#define CHAR(...) READ(char, __VA_ARGS__)

// 配列名を除いた引数の数で、共通長・個別長・型指定を区別する。
#define CP_INPUT_COUNT(_1, _2, _3, _4, _5, _6, N, ...) N
#define CP_INPUT_JOIN_I(f, n) f##n
#define CP_INPUT_JOIN(f, n) CP_INPUT_JOIN_I(f, n)
#define CP_INPUT_PICK(f, ...) \
    CP_INPUT_JOIN(f, CP_INPUT_COUNT(__VA_ARGS__, 6, 5, 4, 3, 2, 1, 0))

#define VI(a, ...) CP_INPUT_PICK(CP_INPUT_V1_, __VA_ARGS__)(a, __VA_ARGS__)
#define CP_INPUT_V1_1(a, n) CP_INPUT_V1_2(a, int, n)
#define CP_INPUT_V1_2(a, T, n) \
    std::vector<T> a((n)); \
    CP_INPUT_READ(a)

#define VVI(a, ...) CP_INPUT_PICK(CP_INPUT_MATRIX_, __VA_ARGS__)(a, __VA_ARGS__)
#define CP_INPUT_MATRIX_2(a, h, w) CP_INPUT_MATRIX_3(a, int, h, w)
#define CP_INPUT_MATRIX_3(a, T, h, w) \
    std::vector<std::vector<T>> a((h), std::vector<T>((w))); \
    CP_INPUT_READ(a)

#define VVVI(a, ...) CP_INPUT_PICK(CP_INPUT_CUBE_, __VA_ARGS__)(a, __VA_ARGS__)
#define CP_INPUT_CUBE_3(a, h, w, d) CP_INPUT_CUBE_4(a, int, h, w, d)
#define CP_INPUT_CUBE_4(a, T, h, w, d) \
    std::vector<std::vector<std::vector<T>>> a((h), std::vector<std::vector<T>>((w), std::vector<T>((d)))); \
    CP_INPUT_READ(a)

// 配列ごとに読む。共通長は先頭の配列で一度だけ評価する。
#define VI2(a, b, ...) CP_INPUT_PICK(CP_INPUT_V2_, __VA_ARGS__)(a, b, __VA_ARGS__)
#define CP_INPUT_V2_1(a, b, n) CP_INPUT_V2_3(a, b, int, n, a.size())
#define CP_INPUT_V2_2(a, b, n, m) CP_INPUT_V2_3(a, b, int, n, m)
#define CP_INPUT_V2_3(a, b, T, n, m) \
    std::vector<T> a((n)), b((m)); \
    CP_INPUT_READ(a, b)

#define VI3(a, b, c, ...) CP_INPUT_PICK(CP_INPUT_V3_, __VA_ARGS__)(a, b, c, __VA_ARGS__)
#define CP_INPUT_V3_1(a, b, c, n) CP_INPUT_V3_4(a, b, c, int, n, a.size(), a.size())
#define CP_INPUT_V3_3(a, b, c, n, m, l) CP_INPUT_V3_4(a, b, c, int, n, m, l)
#define CP_INPUT_V3_4(a, b, c, T, n, m, l) \
    std::vector<T> a((n)), b((m)), c((l)); \
    CP_INPUT_READ(a, b, c)

#define VI4(a, b, c, d, ...) CP_INPUT_PICK(CP_INPUT_V4_, __VA_ARGS__)(a, b, c, d, __VA_ARGS__)
#define CP_INPUT_V4_1(a, b, c, d, n) CP_INPUT_V4_5(a, b, c, d, int, n, a.size(), a.size(), a.size())
#define CP_INPUT_V4_4(a, b, c, d, n, m, l, k) CP_INPUT_V4_5(a, b, c, d, int, n, m, l, k)
#define CP_INPUT_V4_5(a, b, c, d, T, n, m, l, k) \
    std::vector<T> a((n)), b((m)), c((l)), d((k)); \
    CP_INPUT_READ(a, b, c, d)

#define VI5(a, b, c, d, e, ...) CP_INPUT_PICK(CP_INPUT_V5_, __VA_ARGS__)(a, b, c, d, e, __VA_ARGS__)
#define CP_INPUT_V5_1(a, b, c, d, e, n) \
    CP_INPUT_V5_6(a, b, c, d, e, int, n, a.size(), a.size(), a.size(), a.size())
#define CP_INPUT_V5_5(a, b, c, d, e, n, m, l, k, j) CP_INPUT_V5_6(a, b, c, d, e, int, n, m, l, k, j)
#define CP_INPUT_V5_6(a, b, c, d, e, T, n, m, l, k, j) \
    std::vector<T> a((n)), b((m)), c((l)), d((k)), e((j)); \
    CP_INPUT_READ(a, b, c, d, e)

// 末尾が _ の場合は同じ添字の要素をまとめて読む。
#define VI2_(a, b, ...) CP_INPUT_PICK(CP_INPUT_Z2_, __VA_ARGS__)(a, b, __VA_ARGS__)
#define CP_INPUT_Z2_1(a, b, n) CP_INPUT_Z2_2(a, b, int, n)
#define CP_INPUT_Z2_2(a, b, T, n) \
    std::vector<T> a((n)), b(a.size()); \
    CP_INPUT_ZIP(a, b)

#define VI3_(a, b, c, ...) CP_INPUT_PICK(CP_INPUT_Z3_, __VA_ARGS__)(a, b, c, __VA_ARGS__)
#define CP_INPUT_Z3_1(a, b, c, n) CP_INPUT_Z3_2(a, b, c, int, n)
#define CP_INPUT_Z3_2(a, b, c, T, n) \
    std::vector<T> a((n)), b(a.size()), c(a.size()); \
    CP_INPUT_ZIP(a, b, c)

#define VI4_(a, b, c, d, ...) CP_INPUT_PICK(CP_INPUT_Z4_, __VA_ARGS__)(a, b, c, d, __VA_ARGS__)
#define CP_INPUT_Z4_1(a, b, c, d, n) CP_INPUT_Z4_2(a, b, c, d, int, n)
#define CP_INPUT_Z4_2(a, b, c, d, T, n) \
    std::vector<T> a((n)), b(a.size()), c(a.size()), d(a.size()); \
    CP_INPUT_ZIP(a, b, c, d)

#define VI5_(a, b, c, d, e, ...) CP_INPUT_PICK(CP_INPUT_Z5_, __VA_ARGS__)(a, b, c, d, e, __VA_ARGS__)
#define CP_INPUT_Z5_1(a, b, c, d, e, n) CP_INPUT_Z5_2(a, b, c, d, e, int, n)
#define CP_INPUT_Z5_2(a, b, c, d, e, T, n) \
    std::vector<T> a((n)), b(a.size()), c(a.size()), d(a.size()), e(a.size()); \
    CP_INPUT_ZIP(a, b, c, d, e)

#define VS(a, h) VI(a, std::string, h)

// 1 始まりの添字を読んで 0 始まりに直す。
#define INTD(...) INT(__VA_ARGS__); ::input::detail::to_zero_based(__VA_ARGS__)
#define VID(a, n) VI(a, n); ::input::detail::to_zero_based(a)
#define VI2_D(a, b, n) VI2_(a, b, n); ::input::detail::to_zero_based(a, b)
#define VI3_D(a, b, c, n) VI3_(a, b, c, n); ::input::detail::to_zero_based(a, b, c)
#define VI4_D(a, b, c, d, n) VI4_(a, b, c, d, n); ::input::detail::to_zero_based(a, b, c, d)
#define VI5_D(a, b, c, d, e, n) VI5_(a, b, c, d, e, n); ::input::detail::to_zero_based(a, b, c, d, e)

#endif // Input_HPP
