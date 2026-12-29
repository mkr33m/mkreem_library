#ifndef Others_detail_default_io_HPP
#define Others_detail_default_io_HPP

#include <iostream>

namespace contest_io_detail {

// Input.hpp の高速版だけが特殊化する。IO の決定を関数の実体化まで遅らせる。
template<class = void>
struct DefaultIO {
    static constexpr bool fast = false;
};

// 戻り値は高速版で処理したかどうか。成功・失敗は従来通り in の状態で調べる。
// 通常版の演算子は各ライブラリの定義位置から探す。
template<class T, class IO = DefaultIO<>>
bool read_fast(std::istream& in, T& x) {
    if constexpr (IO::fast) {
        if (&in == &std::cin) {
            IO::read(x);
            return true;
        }
    }
    return false;
}

template<class T, class IO = DefaultIO<>>
bool write_fast(std::ostream& os, const T& x) {
    if constexpr (IO::fast) {
        if (&os == &std::cout) {
            IO::put(x);
            return true;
        }
    }
    return false;
}

} // namespace contest_io_detail

#endif // Others_detail_default_io_HPP
