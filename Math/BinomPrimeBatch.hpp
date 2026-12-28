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
        Mint off = R.pow(stride);
        table[0] = off.val();
        for (int j = 0; j < 8; ++j) {
            int* f = table.data() + 1 + j * len;
            V a = _mm256_set1_epi32(off.val());
            off *= Mint::raw(f[len - 1]) * rinv;
            for (int i = 0; i < len; i += 8) op.store(f + i, op.mul(a, op.load(f + i)));
        }
    }
    // R = 2^32。余りの項と 1 を計 7 個掛けると、Montgomery 積 7 回で x! R。
    // どちらの入力も 2m 未満なら積は 4m^2 < mR なので、途中の補正は不要。
    __attribute__((target("avx2"), always_inline))
    V factorial(const Mul& op, V x) const {
        V v[stride];
        v[0] = _mm256_i32gather_epi32(table.data(), _mm256_srli_epi32(x, 3), 4);
        const V r = _mm256_and_si256(x, _mm256_set1_epi32(stride - 1));
        const V one = _mm256_set1_epi32(1);
        for (int i = 1; i < stride; ++i) {
            const V j = _mm256_set1_epi32(i - 1);
            v[i] = _mm256_blendv_epi8(one, _mm256_sub_epi32(x, j), _mm256_cmpgt_epi32(r, j));
        }
        const V a = op.mul(v[0], v[1]);
        const V b = op.mul(v[2], v[3]);
        const V c = op.mul(v[4], v[5]);
        const V d = op.mul(v[6], v[7]);
        return op.mul(op.mul(a, b), op.mul(c, d));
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
            std::vector<Mint> den;
            for (std::size_t i = 0; i < q.size(); i += block) {
                const auto n = std::min(block, q.size() - i);
                den.resize(n);
                prepare(q.data() + i, int(n), out.data() + i, den.data());
                const auto inv = batch_inv(den);
                for (std::size_t j = 0; j < n; ++j) out[i + j] *= inv[j];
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
