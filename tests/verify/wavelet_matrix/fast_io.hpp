#ifndef MKREEM_WAVELET_MATRIX_VERIFY_FAST_IO_HPP
#define MKREEM_WAVELET_MATRIX_VERIFY_FAST_IO_HPP

#include <charconv>
#include <cstdio>
#include <cstdlib>
#include <cstring>

// Library Checker の対象 7 問では、入力はすべて 0 以上 10^9 以下の整数。
class WaveletIO {
    static constexpr int capacity = 1 << 16;
    char in_[capacity + 1], out_[capacity];
    int pos_ = 0, end_ = 0, used_ = 0;

    void refill() {
        end_ -= pos_;
        std::memmove(in_, in_ + pos_, end_);
        pos_ = 0;
        end_ += int(std::fread(in_ + end_, 1, capacity - end_, stdin));
        in_[end_] = '\0';
        if (!end_) std::abort();
    }

    int next() {
        // 最大 10 桁と区切りを確保し、桁ごとの末尾判定を省く。
        for (;;) {
            if (end_ - pos_ < 11) refill();
            if (in_[pos_] >= '0') break;
            ++pos_;
        }
        int x = 0;
        do {
            x = x * 10 + (in_[pos_++] - '0');
        } while (in_[pos_] >= '0');
        return x;
    }

    void flush() {
        std::fwrite(out_, 1, used_, stdout);
        used_ = 0;
    }

public:
    ~WaveletIO() { flush(); }

    template <class... Args>
    void read(Args&... xs) {
        ((xs = next()), ...);
    }

    template <class T>
    void write(T x, char sep = '\n') {
        if (capacity - used_ < 21) flush();
        char* p = std::to_chars(out_ + used_, out_ + capacity, x).ptr;
        *p++ = sep;
        used_ = int(p - out_);
    }
};

#endif // MKREEM_WAVELET_MATRIX_VERIFY_FAST_IO_HPP
