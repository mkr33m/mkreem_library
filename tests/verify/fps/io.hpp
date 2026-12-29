#ifndef FPS_TEST_IO_HPP
#define FPS_TEST_IO_HPP

#include "../../../Others/FastIO.hpp"
#include <memory>

using Poly = FPS<ModInt998244353>;

struct SeriesIO {
    FastIO stream;
    SeriesIO() { stream.try_map_input(); }

    Poly read(int n) {
        Poly a(n);
        constexpr int block = 4096;
        alignas(64) std::uint32_t tmp[block];
        for (int i = 0; i < n; i += block) {
            int k = std::min(n - i, block);
            stream.read_n(tmp, k);
            for (int j = 0; j < k; ++j) a[i + j] = ModInt998244353::raw(tmp[j]);
        }
        return a;
    }
    void write(const Poly& a) {
        std::unique_ptr<std::uint32_t[]> buf(new std::uint32_t[a.size()]);
        for (std::size_t i = 0; i < a.size(); ++i) buf[i] = a[i].val();
        stream.write_padded(buf.get(), a.size(), 9);
    }
};

#endif
