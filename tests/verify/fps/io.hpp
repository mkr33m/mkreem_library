#ifndef FPS_TEST_IO_HPP
#define FPS_TEST_IO_HPP

#include "../../../Others/FastIO.hpp"

using Poly = FPS<ModInt998244353>;

struct SeriesIO {
    FastIO stream;
    std::vector<std::uint32_t> buf;
    SeriesIO() { stream.try_map_input(); }

    Poly read(int n) {
        buf.resize(n);
        stream.read(buf);
        Poly a(n);
        for (int i = 0; i < n; ++i) a[i] = ModInt998244353::raw(buf[i]);
        return a;
    }
    void write(const Poly& a) {
        buf.resize(a.size());
        for (std::size_t i = 0; i < a.size(); ++i) buf[i] = a[i].val();
        stream.write_padded(buf.data(), buf.size(), 9);
    }
};

#endif
