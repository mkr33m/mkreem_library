#ifndef MKREEM_YOSUPO_MATRIX_IO_HPP
#define MKREEM_YOSUPO_MATRIX_IO_HPP

#include "../../../Math/ModInt.hpp"
#include <charconv>
#include <cstdint>
#include <cstdio>
#include <cstring>

// Library Checker の非負整数入力専用。行列の値は既に [0, mod) に入っている。
namespace matrix_io {

using Mint = ModInt998244353;

struct Input {
    char buf[1 << 16];
    int pos = 0, end = 0;

#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
    // リトルエンディアンで先頭 8 桁を 2 桁ずつ AB, CD, EF, GH にまとめる。
    static unsigned parse_eight(std::uint64_t word) {
        word -= 0x3030303030303030ULL;
        word = word * 10 + (word >> 8);
        // 上位 32 ビットに AB*10^6 + CD*10^4 + EF*100 + GH を作る。
        // 下位は AB*100 + CD <= 9999 で、上位への繰り上がりはない。
        constexpr std::uint64_t mask = 0x000000ff000000ffULL;
        const auto a = (word & mask) * ((1000000ULL << 32) + 100);
        const auto b = ((word >> 16) & mask) * ((10000ULL << 32) + 1);
        return unsigned((a + b) >> 32);
    }
#endif

    // 区切りの連続、または最大 19 桁と区切り 1 字が収まらないときだけ補充する。
    bool prepare() {
        while (true) {
            if (end - pos < 20) {
                end -= pos;
                std::memmove(buf, buf + pos, end);
                pos = 0;
                end += std::fread(buf + end, 1, sizeof(buf) - 8 - end, stdin);
                // ファイル末尾でも memcpy が未初期化領域に達しないようにする。
                std::memset(buf + end, 0, 8);
            }
            if (pos == end) return false;
            if (buf[pos] > ' ') return true;
            ++pos;
        }
    }

    template <class Int = int>
    Int read() {
        if ((end - pos < 20 || buf[pos] <= ' ') && !prepare()) return 0;
        Int x;
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
        std::uint64_t word;
        std::memcpy(&word, buf + pos, 8);
        // 各バイトが '0' 以上かつ '9' 以下かをまとめて調べる。
        if (((word - 0x3030303030303030ULL) | (word + 0x4646464646464646ULL)) &
            0x8080808080808080ULL) {
            x = buf[pos++] - '0';
        } else {
            x = parse_eight(word);
            pos += 8;
        }
#else
        x = buf[pos++] - '0';
#endif
        while (buf[pos] >= '0') x = x * 10 + (buf[pos++] - '0');
        if (pos < end) ++pos;  // 通常は区切りを 1 字だけ飛ばせば次の整数が始まる。
        return x;
    }

    template <class Matrix>
    void matrix(Matrix& a) {
        for (int i = 0; i < a.rows(); ++i)
            for (int j = 0; j < a.cols(); ++j)
                a(i, j) = Mint::raw(read());
    }
};

struct Output {
    char buf[1 << 16];
    int pos = 0;

    void flush() {
        std::fwrite(buf, 1, pos, stdout);
        pos = 0;
    }
    ~Output() { flush(); }

    void write(int x, char sep = '\n') {
        if (pos + 12 > int(sizeof(buf))) flush();
        if (x >= 10000000 && x < 1000000000) {
            // 8, 9 桁の剰余は先頭 1 桁の有無と、下位 8 桁の 2 桁ずつの変換で出力する。
            static constexpr char digits[] =
                "0001020304050607080910111213141516171819"
                "2021222324252627282930313233343536373839"
                "4041424344454647484950515253545556575859"
                "6061626364656667686970717273747576777879"
                "8081828384858687888990919293949596979899";
            const unsigned v = x;
            buf[pos] = char('0' + v / 100000000);
            pos += v >= 100000000;
            std::memcpy(buf + pos, digits + (v / 1000000 % 100) * 2, 2);
            std::memcpy(buf + pos + 2, digits + (v / 10000 % 100) * 2, 2);
            std::memcpy(buf + pos + 4, digits + (v / 100 % 100) * 2, 2);
            std::memcpy(buf + pos + 6, digits + (v % 100) * 2, 2);
            pos += 8;
        } else {
            pos = int(std::to_chars(buf + pos, buf + sizeof(buf), x).ptr - buf);
        }
        buf[pos++] = sep;
    }

    template <class Matrix>
    void matrix(const Matrix& a) {
        for (int i = 0; i < a.rows(); ++i)
            for (int j = 0; j < a.cols(); ++j)
                write(a(i, j).val(), j + 1 == a.cols() ? '\n' : ' ');
    }
};

inline Input in;
inline Output out;

} // namespace matrix_io

#endif // MKREEM_YOSUPO_MATRIX_IO_HPP
