#ifndef BinaryMatrix_HPP
#define BinaryMatrix_HPP

#include <algorithm>
#include <string>
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
#include <immintrin.h>
#endif
#include "Matrix.hpp"

class BinaryMatrix {
    using Word = std::uint64_t;
    int n = 0, m = 0, stride = 0;
    std::vector<Word> data;
    Word* ptr(int i) { return data.data() + std::size_t(i) * stride; }
    const Word* ptr(int i) const { return data.data() + std::size_t(i) * stride; }
    static Word mask(int j) { return Word(1) << (j % 64); }
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
    // 64 桁ずつ検査・変換する。'0' と '1' は最下位ビットだけが異なる。
    __attribute__((target("avx2")))
    static bool pack_words(const char* s, Word* dst, int words) {
        const auto zero = _mm256_set1_epi8('0'), one = _mm256_set1_epi8('1');
        for (int i = 0; i < words; ++i, s += 64) {
            auto lo = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(s));
            auto hi = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(s + 32));
            auto diff = _mm256_or_si256(_mm256_xor_si256(lo, zero), _mm256_xor_si256(hi, zero));
            if (!_mm256_testz_si256(diff, _mm256_set1_epi8(-2))) return false;
            unsigned l = _mm256_movemask_epi8(_mm256_cmpeq_epi8(lo, one));
            unsigned h = _mm256_movemask_epi8(_mm256_cmpeq_epi8(hi, one));
            dst[i] = (Word(h) << 32) | l;
        }
        return true;
    }
    __attribute__((target("avx2")))
    static void unpack_words(const Word* src, char* s, int words) {
        const auto index = _mm256_set_epi64x(0x0303030303030303LL, 0x0202020202020202LL,
                                              0x0101010101010101LL, 0);
        const auto bits = _mm256_set1_epi64x(0x8040201008040201ULL);
        for (int i = 0; i < words; ++i) {
            for (int j : {0, 32}) {
                auto x = _mm256_set1_epi32(int(src[i] >> j));
                auto y = _mm256_and_si256(_mm256_shuffle_epi8(x, index), bits);
                auto digits = _mm256_sub_epi8(_mm256_set1_epi8('0'), _mm256_cmpeq_epi8(y, bits));
                _mm256_storeu_si256(reinterpret_cast<__m256i*>(s + 64*i + j), digits);
            }
        }
    }
#endif
    bool read_row(const std::string& s, Word* dst) const {
        int j = 0;
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
        if (__builtin_cpu_supports("avx2")) {
            if (!pack_words(s.data(), dst, m / 64)) return false;
            j = m / 64 * 64;
        }
#endif
        while (j < m) {
            Word x = 0;
            int len = std::min(m - j, 64);
            for (int b = 0; b < len; ++b) {
                unsigned d = s[j+b] - '0';
                if (d > 1) return false;
                x |= Word(d) << b;
            }
            dst[j/64] = x;
            j += len;
        }
        return true;
    }
    void write_row(int i, std::string& s) const {
        int j = 0;
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
        if (m >= 64 && __builtin_cpu_supports("avx2")) {
            unpack_words(ptr(i), s.data(), m / 64);
            j = m / 64 * 64;
        }
#endif
        for (; j < m; ++j) s[j] = char('0' + get(i, j));
    }
    static void add_row(Word* dst, const Word* src, int words) {
        for (int k = 0; k < words; ++k) dst[k] ^= src[k];
    }
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
    __attribute__((target("avx2")))
    static void add_four_avx2(Word* dst, const Word* a, const Word* b,
                              const Word* c, const Word* d, int words) {
        int k = 0;
        for (; k <= words - 4; k += 4) {
            auto x = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(a + k));
            auto y = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(b + k));
            auto z = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(c + k));
            auto w = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(d + k));
            auto v = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(dst + k));
            auto sum = _mm256_xor_si256(_mm256_xor_si256(x, y), _mm256_xor_si256(z, w));
            _mm256_storeu_si256(reinterpret_cast<__m256i*>(dst + k), _mm256_xor_si256(v, sum));
        }
        for (; k < words; ++k) dst[k] ^= a[k] ^ b[k] ^ c[k] ^ d[k];
    }
#endif
    // M4RM と M4RI で 8 列 × 4 表を共有し、更新先の行の読み書きを 1 回にまとめる。
    void add_four(Word* dst, const Word* table, unsigned x, int first) const {
        const Word* a = table + (x & 255) * stride + first;
        const Word* b = table + (256 + ((x >> 8) & 255)) * stride + first;
        const Word* c = table + (512 + ((x >> 16) & 255)) * stride + first;
        const Word* d = table + (768 + (x >> 24)) * stride + first;
        dst += first;
        const int words = stride - first;
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
        if (__builtin_cpu_supports("avx2")) return add_four_avx2(dst, a, b, c, d, words);
#endif
        for (int k = 0; k < words; ++k) dst[k] ^= a[k] ^ b[k] ^ c[k] ^ d[k];
    }
    void swap_rows(int i, int j) {
        if (i != j) std::swap_ranges(ptr(i), ptr(i) + stride, ptr(j));
    }
    // 表の添字はピボット列に立っているビットそのもの。欠けた列の圧縮は不要。
    void build_table(Word* table, int start, int col, unsigned bits) const {
        int first = col / 64;
        unsigned done = 0;
        while (bits) {
            unsigned bit_value = bits & -bits;
            auto* src = ptr(start++);
            unsigned subset = 0;
            for (;;) {
                auto* dst = table + std::size_t(subset | bit_value) * stride;
                auto* prev = table + std::size_t(subset) * stride;
                for (int k = first; k < stride; ++k) dst[k] = prev[k] ^ src[k];
                if (subset == done) break;
                subset = (subset - done) & done;
            }
            done |= bit_value;
            bits ^= bit_value;
        }
    }

    // 32 列以内のマスクだけで独立な行を選び、小ブロック内を簡約してから一括消去する。
    void panel(int col, int width, bool reduced, std::vector<int>& pivots, std::vector<Word>& table) {
        int start = int(pivots.size()), end = start;
        int first = col / 64;
        unsigned columns = width == 32 ? ~0u : (1u << width) - 1;
        unsigned basis[32] = {};
        for (int i = start; i < n && end - start < width; ++i) {
            unsigned x = (ptr(i)[first] >> (col % 64)) & columns;
            while (x) {
                int b = __builtin_ctz(x);
                if (!basis[b]) {
                    basis[b] = x;
                    swap_rows(i, end++);
                    break;
                }
                x ^= basis[b];
            }
        }
        if (start == end) return;
        unsigned bits = 0;
        for (int j = col; j < col + width; ++j) {
            int r = int(pivots.size()), p = r;
            while (p < end && !get(p, j)) ++p;
            if (p == end) continue;
            swap_rows(p, r);
            for (int i = start; i < end; ++i)
                if (i != r && get(i, j)) add_row(ptr(i) + first, ptr(r) + first, stride - first);
            bits |= 1u << (j - col);
            pivots.push_back(j);
        }
        int pivot = start;
        for (int j = 0; j < width; j += 8) {
            unsigned subset = (bits >> j) & 255;
            build_table(table.data() + (j / 8) * 256 * stride, pivot, col, subset);
            pivot += __builtin_popcount(subset);
        }
        for (int i = reduced ? 0 : end; i < n; ++i) {
            if (i == start) i = end;
            if (i == n) break;
            auto* dst = ptr(i);
            unsigned x = (dst[first] >> (col % 64)) & bits;
            if (x && width == 32) add_four(dst, table.data(), x, first);
            else if (x) add_row(dst + first, table.data() + std::size_t(x)*stride + first, stride-first);
        }
    }

    std::vector<int> eliminate(int limit, bool reduced) {
        std::vector<int> pivots;
        if (!n || !limit) return pivots;
        if (n >= 256 && limit >= 256 && stride <= 4096) {
            bool group = n >= 768 && stride <= 128;
            std::vector<Word> table((group ? 1024 : 256) * stride);
            int j = 0;
            if (group) {
                for (; j <= limit - 32 && int(pivots.size()) < n; j += 32)
                    panel(j, 32, reduced, pivots, table);
            }
            while (j < limit && int(pivots.size()) < n) {
                int len = std::min(limit - j, 8);
                panel(j, len, reduced, pivots, table);
                j += len;
            }
        } else {
            for (int j = 0; j < limit && int(pivots.size()) < n; ++j) {
                int r = int(pivots.size()), p = r;
                while (p < n && !get(p, j)) ++p;
                if (p == n) continue;
                swap_rows(r, p);
                int first = j / 64;
                for (int i = reduced ? 0 : r + 1; i < n; ++i)
                    if (i != r && get(i, j)) add_row(ptr(i) + first, ptr(r) + first, stride-first);
                pivots.push_back(j);
            }
        }
        return pivots;
    }

    BinaryMatrix extended(int extra) const {
        BinaryMatrix a(n, matrix_detail::dimension(std::size_t(m) + extra));
        if (stride)
            for (int i = 0; i < n; ++i) std::copy_n(ptr(i), stride, a.ptr(i));
        return a;
    }
    std::vector<std::vector<int>> null_basis(int limit, const std::vector<int>& pivots) const {
        return matrix_detail::null_basis(*this, limit, pivots, 0, 1, [](int x) { return x; });
    }

public:
    using Vector = std::vector<int>;
    using Basis = std::vector<Vector>;

    class Reference {
        Word& w;
        Word b;
    public:
        Reference(Word& w, Word b) : w(w), b(b) {}
        operator bool() const { return (w & b) != 0; }
        Reference& operator=(bool x) {
            if (x) w |= b;
            else w &= ~b;
            return *this;
        }
        Reference& operator=(const Reference& x) { return *this = bool(x); }
    };
    template <typename Self>
    struct Row {
        Self& a;
        int i;
        decltype(auto) operator[](int j) const { return a(i, j); }
    };

    BinaryMatrix() = default;
    BinaryMatrix(int n, int m) : n(n), m(m), stride(m / 64 + (m % 64 != 0)),
                                 data(matrix_detail::area(n, stride)) {
        if (m < 0) throw std::length_error("negative columns");
    }
    explicit BinaryMatrix(const std::vector<std::string>& a)
        : BinaryMatrix(matrix_detail::dimension(a.size()), a.empty() ? 0 : matrix_detail::dimension(a[0].size())) {
        for (int i = 0; i < n; ++i) {
            if (a[i].size() != std::size_t(m)) throw std::invalid_argument("ragged matrix");
            if (m && !read_row(a[i], ptr(i))) throw std::invalid_argument("invalid bit");
        }
    }
    static BinaryMatrix identity(int n) {
        BinaryMatrix a(n, n);
        for (int i = 0; i < n; ++i) a.set(i, i, true);
        return a;
    }
    int rows() const { return n; }
    int cols() const { return m; }
    bool get(int i, int j) const {
        assert(0 <= i && i < n && 0 <= j && j < m);
        return (ptr(i)[j / 64] & mask(j)) != 0;
    }
    Reference operator()(int i, int j) {
        assert(0 <= i && i < n && 0 <= j && j < m);
        return {ptr(i)[j / 64], mask(j)};
    }
    bool operator()(int i, int j) const { return get(i, j); }
    Row<BinaryMatrix> operator[](int i) { return {*this, i}; }
    Row<const BinaryMatrix> operator[](int i) const { return {*this, i}; }
    void set(int i, int j, bool x) { (*this)(i, j) = x; }
    bool operator==(const BinaryMatrix& b) const { return n == b.n && m == b.m && data == b.data; }
    bool operator!=(const BinaryMatrix& b) const { return !(*this == b); }

    BinaryMatrix& operator+=(const BinaryMatrix& b) {
        assert(n == b.n && m == b.m);
        for (std::size_t i = 0; i < data.size(); ++i) data[i] ^= b.data[i];
        return *this;
    }
    friend BinaryMatrix operator+(BinaryMatrix a, const BinaryMatrix& b) { a += b; return a; }
    BinaryMatrix operator*(const BinaryMatrix& b) const {
        assert(m == b.n);
        BinaryMatrix c(n, b.m);
        if (!n || !m || !b.m) return c;
        int count = 0;
        if (n >= 128 && m >= 64 && b.stride <= 4096) {
            // 先頭列だけが 0 のときも同じワードに偏らないように調べる。
            for (int i = 0; i < 64; ++i) {
                auto pos = (data.size() / 64 * i + data.size() % 64 * i / 64 + 17*i) % data.size();
                count += __builtin_popcountll(data[pos]);
            }
        }
        if (count >= 800) {
            // M4RM。行数が少ないときは 4 ビット表に抑える。
            int width = n >= 768 ? 8 : 4;
            // 4 組を同時に処理すると、結果行列への読み書きは 1/4 になる。
            const int pitch = (1 << width) * b.stride;
            const bool group = width == 8 && b.stride <= 128;
            std::vector<Word> table(pitch * (group ? 4 : 1));
            int j = 0;
            if (group) {
                for (; j <= m - 32; j += 32) {
                    for (int t = 0; t < 4; ++t)
                        b.build_table(table.data() + t*pitch, j + t*8, 0, 255);
                    for (int i = 0; i < n; ++i) {
                        unsigned x = ptr(i)[j/64] >> (j%64);
                        c.add_four(c.ptr(i), table.data(), x, 0);
                    }
                }
            }
            while (j < m) {
                int len = std::min(width, m - j);
                unsigned bits = (1u << len) - 1;
                b.build_table(table.data(), j, 0, bits);
                for (int i = 0; i < n; ++i) {
                    unsigned x = (ptr(i)[j/64] >> (j%64)) & bits;
                    if (x) add_row(c.ptr(i), table.data() + x * b.stride, b.stride);
                }
                j += len;
            }
        } else {
            for (int i = 0; i < n; ++i)
                for (int k = 0; k < stride; ++k)
                    for (Word x = ptr(i)[k]; x; x &= x-1)
                        add_row(c.ptr(i), b.ptr(64*k + __builtin_ctzll(x)), b.stride);
        }
        return c;
    }
    BinaryMatrix& operator*=(const BinaryMatrix& b) { return *this = *this * b; }
    template <typename I>
    BinaryMatrix pow(I k) const {
        assert(n == m);
        return matrix_detail::power(*this, matrix_detail::exponent(k));
    }
    Vector apply(const Vector& v) const {
        assert(v.size() == std::size_t(m));
        std::vector<Word> x(stride);
        for (int j = 0; j < m; ++j)
            if (v[j] & 1) x[j/64] |= mask(j);
        Vector y(n);
        for (int i = 0; i < n; ++i) {
            Word s = 0;
            for (int k = 0; k < stride; ++k) s ^= ptr(i)[k] & x[k];
            y[i] = __builtin_parityll(s);
        }
        return y;
    }
    friend Vector mat_mul_vec(const BinaryMatrix& a, const Vector& x) { return a.apply(x); }

    BinaryMatrix transpose() const {
        BinaryMatrix b(m, n);
        if (!m || !n) return b;
        if (std::min(n, m) < 32) {
            for (int i = 0; i < n; ++i)
                for (int j = 0; j < m; ++j) b(j, i) = get(i, j);
            return b;
        }
        // 64 × 64 タイルを 6 段のビット交換で転置。端は 0 埋め。
        for (int r = 0; r < b.stride; ++r) {
            for (int c = 0; c < stride; ++c) {
                Word tile[64] = {};
                for (int i = 0; i < std::min(n - 64*r, 64); ++i) tile[i] = ptr(64*r+i)[c];
                Word low = 0xffffffffULL;
                for (int s = 32; s; s >>= 1) {
                    for (int i = 0; i < 64; i += 2*s) {
                        for (int j = i; j < i+s; ++j) {
                            Word t = ((tile[j] >> s) ^ tile[j+s]) & low;
                            tile[j] ^= t << s;
                            tile[j+s] ^= t;
                        }
                    }
                    low ^= low << (s >> 1);
                }
                for (int j = 0; j < std::min(m - 64*c, 64); ++j) b.ptr(64*c+j)[r] = tile[j];
            }
        }
        return b;
    }
    BinaryMatrix gaussian_elimination() const {
        BinaryMatrix a = *this;
        a.eliminate(m, false);
        return a;
    }
    BinaryMatrix rref() const {
        BinaryMatrix a = *this;
        a.eliminate(m, true);
        return a;
    }
    int rank() const {
        if (!m || !n) return 0;
        BinaryMatrix a = *this;
        return int(a.eliminate(m, false).size());
    }
    int det() const { assert(n == m); return rank() == n; }
    std::optional<BinaryMatrix> inv() const {
        assert(n == m);
        BinaryMatrix a = extended(m);
        for (int i = 0; i < n; ++i) a.set(i, m + i, true);
        if (int(a.eliminate(m, true).size()) != n) return std::nullopt;
        BinaryMatrix b(n, n);
        int shift = m % 64;
        for (int i = 0; i < n; ++i) {
            const Word* src = a.ptr(i) + m/64;
            for (int k = 0; k < stride; ++k) {
                Word x = src[k] >> shift;
                if (shift && m/64+k+1 < a.stride) x |= src[k+1] << (64-shift);
                b.ptr(i)[k] = x;
            }
        }
        return b;
    }
    std::optional<LinearSolution<int>> solve(const Vector& b) const {
        assert(b.size() == std::size_t(n));
        BinaryMatrix a = extended(1);
        for (int i = 0; i < n; ++i) a.set(i, m, b[i] & 1);
        auto pivots = a.eliminate(m, true);
        for (int i = int(pivots.size()); i < n; ++i)
            if (a.get(i, m)) return std::nullopt;
        Vector x(m);
        for (int i = 0; i < int(pivots.size()); ++i) x[pivots[i]] = a.get(i, m);
        return LinearSolution<int>{std::move(x), a.null_basis(m, pivots)};
    }
    Basis kernel() const {
        BinaryMatrix a = *this;
        auto pivots = a.eliminate(m, true);
        return a.null_basis(m, pivots);
    }
    Basis image() const {
        BinaryMatrix a = *this;
        Basis basis;
        for (int j : a.eliminate(m, false)) {
            Vector v(n);
            for (int i = 0; i < n; ++i) v[i] = get(i, j);
            basis.emplace_back(std::move(v));
        }
        return basis;
    }
    friend std::istream& operator>>(std::istream& in, BinaryMatrix& a) {
        if (!a.m || !a.n) return in;
        std::string s;
        std::vector<Word> row(a.stride);
        for (int i = 0; i < a.n; ++i) {
            if (!(in >> s) || s.size() != std::size_t(a.m) || !a.read_row(s, row.data())) {
                in.setstate(std::ios::failbit);
                break;
            }
            std::copy(row.begin(), row.end(), a.ptr(i));
        }
        return in;
    }
    friend std::ostream& operator<<(std::ostream& out, const BinaryMatrix& a) {
        std::string s(a.m, '0');
        for (int i = 0; i < a.n; ++i) {
            if (i) out << '\n';
            a.write_row(i, s);
            out << s;
        }
        return out;
    }
};

#endif // BinaryMatrix_HPP
