#ifndef Others_detail_default_io_HPP
#define Others_detail_default_io_HPP

#include <iostream>

namespace contest_io_detail {

// Input.hpp を使わない単体利用では、従来通り標準ストリームを使う。
// IO の決定を呼び出しの実体化まで遅らせ、ヘッダーの順序に依存させない。
template<class = void>
struct DefaultIO {
    template<class... Args>
    static bool read(Args&... xs) {
        return static_cast<bool>((std::cin >> ... >> xs));
    }

    template<class T>
    static void put(const T& x) {
        std::cout << x;
    }
};

struct DefaultReader {
    template<class... Args, class IO = DefaultIO<>>
    bool read(Args&... xs) const {
        return IO::read(xs...);
    }
};

template<class T, class IO = DefaultIO<>>
bool read_from(std::istream& in, T& x) {
    if (&in == &std::cin) return IO::read(x);
    return static_cast<bool>(in >> x);
}

template<class T, class IO = DefaultIO<>>
void put(const T& x) {
    IO::put(x);
}

template<class T, class IO = DefaultIO<>>
void write_to(std::ostream& os, const T& x) {
    if (&os == &std::cout) IO::put(x);
    else os << x;
}

} // namespace contest_io_detail

#endif // Others_detail_default_io_HPP
