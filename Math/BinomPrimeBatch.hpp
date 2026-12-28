#ifndef BinomPrimeBatch_HPP
#define BinomPrimeBatch_HPP

#include <algorithm>
#include <cstddef>
#include <stdexcept>
#include <utility>
#include <vector>
#include "ModInt.hpp"

#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__)) && !defined(MODINT_PORTABLE)
#define BINOM_BATCH_AVX2
#endif

// 法は素数。構築時と同じ法で 0 <= n <= max_n < mod の二項係数をまとめて計算する。
template<class Mint>
class BinomPrimeBatch {
    using Query = std::pair<int, int>;
    const int limit, mod;
    std::vector<Mint> fact, inv_fact;

#ifdef BINOM_BATCH_AVX2
    using V = __m256i;
    using Mul = modular::detail::BatchMul;
    std::vector<int> table;
    unsigned ri = 0, r2 = 0, r4 = 0, r6 = 0;
    static constexpr int stride = 8;

    // j 番目の 8 項の積は j の 8 次多項式。8 区間に分け、前進差分を並列に進める。
    __attribute__((target("avx2")))
    void build() {
        const Mul op = Mul::make(mod);
        const int len = (limit / stride + 63) / 64 * 8;
        table.resize(8 * len + 1);
        const Mint R = Mint(1ULL << 32);
        unsigned init[stride + 1][8];
        for (int l = 0; l < 8; ++l) {
            Mint d[stride + 1];
            for (int i = 0; i <= stride; ++i) {
                d[i] = R;
                for (int j = 1; j <= stride; ++j) d[i] *= unsigned(l * len + i) * stride + j;
            }
            for (int i = 1; i <= stride; ++i)
                for (int j = stride; j >= i; --j) d[j] -= d[j - 1];
            for (int i = 0; i <= stride; ++i) init[i][l] = d[i].val();
        }
        V d[stride + 1];
        for (int j = 0; j <= stride; ++j) d[j] = op.load(init[j]);
        V p = _mm256_set1_epi32(R.val());
        for (int i = 0; i < len; ++i) {
            p = op.mul(p, d[0]);
            for (int j = 0; j < stride; ++j) {
                const V t = _mm256_add_epi32(d[j], d[j + 1]);
                d[j] = _mm256_min_epu32(t, _mm256_sub_epi32(t, op.m));
            }
            unsigned vals[8];
            op.store(vals, p);
            for (int j = 0; j < 8; ++j) table[1 + j * len + i] = vals[j];
        }
        // 区間の左端までの積を掛け、table[j] = (8j)! R^8 にそろえる。
        const Mint rinv = R.inv();
        ri = rinv.val();
        r2 = (2 * rinv).val();
        r4 = (4 * rinv).val();
        r6 = (6 * rinv).val();
        Mint off = R.pow(stride);
        table[0] = off.val();
        for (int j = 0; j < 8; ++j) {
            int* f = table.data() + 1 + j * len;
            V a = _mm256_set1_epi32(off.val());
            off *= Mint::raw(f[len - 1]) * rinv;
            for (int i = 0; i < len; i += 8) op.store(f + i, op.mul(a, op.load(f + i)));
        }
    }
    // 8j 以降の端数を両端から対にする。残りが 6 項なら隣の対の積は
    // 最初の対の積 + 4 と + 6。4 項なら + 2。奇数個なら末尾を別に掛ける。
    // 対の欠けた箇所も 1/R として扱い、必ず x! R を返す。
    __attribute__((target("avx2"), always_inline))
    V factorial(const Mul& op, V x) const {
        const V start = _mm256_i32gather_epi32(table.data(), _mm256_srli_epi32(x, 3), 4);
        const V one = _mm256_set1_epi32(1), unit = _mm256_set1_epi32(ri);
        const V r = _mm256_and_si256(x, _mm256_set1_epi32(7));
        const V odd = _mm256_and_si256(x, one);
        const V first = _mm256_add_epi32(_mm256_sub_epi32(x, r), one);
        const V last = _mm256_sub_epi32(x, odd);
        const V single = _mm256_blendv_epi8(one, x, _mm256_cmpeq_epi32(odd, one));
        V p = op.mul(first, last);
        p = _mm256_min_epu32(p, _mm256_sub_epi32(p, op.m));
        const V six = _mm256_cmpgt_epi32(r, _mm256_set1_epi32(5));
        const V offset = _mm256_blendv_epi8(_mm256_set1_epi32(r2), _mm256_set1_epi32(r4), six);
        const V a = _mm256_blendv_epi8(unit, p, _mm256_cmpgt_epi32(r, one));
        const V b = _mm256_blendv_epi8(unit, _mm256_add_epi32(p, offset),
                                      _mm256_cmpgt_epi32(r, _mm256_set1_epi32(3)));
        const V c = _mm256_blendv_epi8(unit, _mm256_add_epi32(p, _mm256_set1_epi32(r6)), six);
        return op.mul(op.mul(start, single), op.mul(op.mul(a, b), c));
    }

    __attribute__((target("avx2")))
    void prepare(const Query* q, int n, Mint* a, Mint* b) const {
        const Mul op = Mul::make(mod);
        constexpr int ahead = 32;
        for (int i = 0; i < n; i += 8) {
            const int len = std::min(n - i, 8);
            alignas(32) int nn[8] = {}, kk[8] = {};
            for (int j = 0; j < len; ++j) {
                nn[j] = q[i + j].first;
                kk[j] = q[i + j].second;
            }
            const V x = op.load(nn), y = op.load(kk);
            const V k = _mm256_min_epu32(x, y);
            const V good = _mm256_cmpeq_epi32(k, y);
            const V valid = _mm256_cmpeq_epi32(x, _mm256_min_epu32(x, _mm256_set1_epi32(limit)));
            if (_mm256_movemask_epi8(valid) != -1) throw std::out_of_range("n outside factorial table");
            // 不正な n で先読み用のポインタを作らない。
            if (i + ahead + 8 <= n) {
                for (int j = i + ahead; j < i + ahead + 8; ++j) {
                    const unsigned u = q[j].first, z = std::min(u, unsigned(q[j].second));
                    if (u > unsigned(limit)) throw std::out_of_range("n outside factorial table");
                    __builtin_prefetch(table.data() + u / stride);
                    __builtin_prefetch(table.data() + z / stride);
                    __builtin_prefetch(table.data() + (u - z) / stride);
                }
            }
            const V num = _mm256_and_si256(factorial(op, x), good);
            // 分子・分母には同じ R が残るので商では打ち消し合う。
            const V den = op.mul(factorial(op, k), factorial(op, _mm256_sub_epi32(x, k)));
            op.store(nn, num);
            op.store(kk, den);
            for (int j = 0; j < len; ++j) {
                a[i + j] = Mint::raw(nn[j]);
                b[i + j] = Mint::raw(kk[j]);
            }
        }
    }
#endif

public:
    explicit BinomPrimeBatch(int max_n) : limit(max_n), mod(Mint::mod()) {
        if (limit < 0 || limit >= mod || mod < 2) throw std::invalid_argument("bad factorial limit");
#ifdef BINOM_BATCH_AVX2
        if (limit >= 65536 && mod < (1 << 30) && (mod & 1) && __builtin_cpu_supports("avx2")) {
            build();
            return;
        }
#endif
        fact.resize(limit + 1);
        inv_fact.resize(limit + 1);
        fact[0] = 1;
        for (int i = 1; i <= limit; ++i) fact[i] = fact[i - 1] * Mint::raw(i);
        inv_fact[limit] = fact[limit].inv();
        for (int i = limit; i; --i) inv_fact[i - 1] = inv_fact[i] * Mint::raw(i);
    }
    std::vector<Mint> comb(const std::vector<Query>& q) const {
        if (Mint::mod() != mod) throw std::logic_error("modulus changed");
        std::vector<Mint> out(q.size());
#ifdef BINOM_BATCH_AVX2
        if (!table.empty()) {
            constexpr std::size_t block = 3072;
            std::vector<Mint> num, den;
            std::vector<Query> valid;
            std::vector<int> pos;
            for (std::size_t i = 0; i < q.size(); i += block) {
                const int n = int(std::min(block, q.size() - i));
                // 結果が自明なクエリが多ければ、残りだけまとめて計算する。
                int zeros = 0;
                if (n >= 256) {
                    for (int j = 0; j < 64; ++j)
                        zeros += unsigned(q[i + j].second) > unsigned(q[i + j].first);
                }
                if (zeros < 16) {
                    den.resize(n);
                    prepare(q.data() + i, n, out.data() + i, den.data());
                    const auto inv = batch_inv(den);
                    for (int j = 0; j < n; ++j) out[i + j] *= inv[j];
                } else {
                    valid.resize(n);
                    pos.resize(n);
                    int count = 0;
                    for (int j = 0; j < n; ++j) {
                        const auto [x, y] = q[i + j];
                        if (unsigned(x) > unsigned(limit)) throw std::out_of_range("n outside factorial table");
                        valid[count] = q[i + j];
                        pos[count] = j;
                        count += unsigned(y) <= unsigned(x);
                    }
                    den.resize(count);
                    num.resize(count);
                    prepare(valid.data(), count, num.data(), den.data());
                    const auto inv = batch_inv(den);
                    for (int j = 0; j < count; ++j) out[i + pos[j]] = num[j] * inv[j];
                }
            }
            return out;
        }
#endif
        for (std::size_t i = 0; i < q.size(); ++i) {
            const auto [n, k] = q[i];
            if (unsigned(n) > unsigned(limit)) throw std::out_of_range("n outside factorial table");
            if (unsigned(k) <= unsigned(n)) out[i] = fact[n] * inv_fact[k] * inv_fact[n - k];
        }
        return out;
    }
};

#ifdef BINOM_BATCH_AVX2
#undef BINOM_BATCH_AVX2
#endif
#endif // BinomPrimeBatch_HPP
