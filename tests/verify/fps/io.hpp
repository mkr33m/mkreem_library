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
        std::size_t words = a.size(), extra = 0;
#if defined(__linux__) && defined(MADV_HUGEPAGE) && !defined(CONVOLUTION_PORTABLE)
        constexpr std::size_t page = 1u << 21, block = page / sizeof(std::uint32_t);
        if (words >= block / 2) {
            extra = block - 1;
            words = (words + extra) & ~extra;
        }
#endif
        std::unique_ptr<std::uint32_t[]> storage(new std::uint32_t[words + extra]);
        auto buf = storage.get();
#if defined(__linux__) && defined(MADV_HUGEPAGE) && !defined(CONVOLUTION_PORTABLE)
        if (extra) {
            buf += (-reinterpret_cast<std::uintptr_t>(buf) & (page - 1)) / sizeof(*buf);
            ::madvise(buf, words * sizeof(*buf), MADV_HUGEPAGE);
        }
#endif
        for (std::size_t i = 0; i < a.size(); ++i) buf[i] = a[i].val();
        stream.write_padded(buf, a.size(), 9);
    }
};

#endif
