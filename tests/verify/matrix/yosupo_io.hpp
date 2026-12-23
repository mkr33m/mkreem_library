#ifndef MKREEM_YOSUPO_MATRIX_IO_HPP
#define MKREEM_YOSUPO_MATRIX_IO_HPP

#include <atcoder/modint>
#include <charconv>
#include <cstdio>
#include <cstring>

// Library Checker の非負整数入力専用。行列の値は既に [0, mod) に入っている。
namespace matrix_io {

using Mint = atcoder::modint998244353;

struct Input {
    char buf[1 << 16];
    int pos = 0, end = 0;

    template <class Int = int>
    Int read() {
        // 最大 19 桁と区切りをまとめて確保し、桁ごとのバッファ境界判定を省く。
        while (true) {
            if (end - pos < 20) {
                end -= pos;
                std::memmove(buf, buf + pos, end);
                pos = 0;
                end += std::fread(buf + end, 1, sizeof(buf) - 1 - end, stdin);
                buf[end] = '\0';
            }
            if (pos == end) return 0;
            if (buf[pos] > ' ') break;
            ++pos;
        }
        Int x = buf[pos++] - '0';
        while (buf[pos] >= '0') x = x * 10 + (buf[pos++] - '0');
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
        char* end = std::to_chars(buf + pos, buf + sizeof(buf), x).ptr;
        *end++ = sep;
        pos = int(end - buf);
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
