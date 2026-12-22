#ifndef is_prime_HPP
#define is_prime_HPP

#include <algorithm>
#include <array>
#include <cassert>
#include <cstdint>
#include <vector>

class IsPrime {
private:
    using Byte = unsigned char;
    int n_;
    std::vector<Byte> sieve_;
    std::vector<int> primes_;

    // 30i + r が 2, 3, 5 のいずれでも割り切れない 8 種類の r を 1 バイトに格納。
    static constexpr int residues[] = {1, 7, 11, 13, 17, 19, 23, 29};
    static constexpr auto mask = [] {
        std::array<Byte, 30> t{};
        for (int i = 0; i < 8; ++i) t[residues[i]] = 1 << i;
        return t;
    }();
    // 7, 11, 13 の倍数をあらかじめ取り除く。周期は 1001 バイト。
    static constexpr auto wheel = [] {
        std::array<Byte, 7 * 11 * 13> t{};
        for (auto& b : t) b = 255;
        for (int p : {7, 11, 13}) {
            for (int r : residues) {
                const Byte clear = static_cast<Byte>(~mask[p * r % 30]);
                for (int j = p * r / 30; j < int(t.size()); j += p) t[j] &= clear;
            }
        }
        return t;
    }();

    // 8 バイト単位の列挙で、立っているビットを 240i からの差に戻す。
    static constexpr auto values = [] {
        std::array<Byte, 64> t{};
        for (int i = 0; i < 64; ++i) t[i] = 30 * (i / 8) + residues[i % 8];
        return t;
    }();

    static std::uint64_t word(const Byte* s) {
        using U64 = std::uint64_t;
        return U64(s[0])       | U64(s[1]) <<  8 | U64(s[2]) << 16 | U64(s[3]) << 24
             | U64(s[4]) << 32 | U64(s[5]) << 40 | U64(s[6]) << 48 | U64(s[7]) << 56;
    }

    static int popcount(std::uint64_t x) {
#if defined(__GNUC__) || defined(__clang__)
        return __builtin_popcountll(x);
#else
        int count = 0;
        for (; x; x &= x - 1) ++count;
        return count;
#endif
    }

    static int first_bit(std::uint64_t x) {
#if defined(__GNUC__) || defined(__clang__)
        return __builtin_ctzll(x);
#else
        int j = 0;
        for (; !(x & 1); x >>= 1) ++j;
        return j;
#endif
    }

    void build(int size) {
        for (int i = 0; i < size; i += wheel.size())
            std::copy_n(wheel.data(), std::min(int(wheel.size()), size - i), sieve_.data() + i);
        sieve_[0] = 254; // 1 を除き、7, 11, 13 を復元。

        struct Prime {
            int p, k, pos[8];
            Byte clear[8];
        };
        std::vector<Prime> states;
        int p = 17;
        // 各素数の次の開始位置を持ち越し、同じ区間をキャッシュ内でふるう。
        constexpr int block = 1 << 15;
        for (int i = 0; i < size; i += block) {
            const int end = std::min(size, i + block);
            auto mark = [&](Prime& a) {
                int k = a.k;
                // p(30q + r) の格納先は k + pos[j]。q を 1 増やすと k は p 増える。
                const int stop = std::min(end, size - a.pos[7]);
                for (; k < stop; k += a.p) {
#if defined(__GNUC__) && __GNUC__ >= 8
#pragma GCC unroll 8
#endif
                    for (int j = 0; j < 8; ++j) sieve_[k + a.pos[j]] &= a.clear[j];
                }
                // 末尾の組だけは 8 個のうち一部が範囲外になる。
                if (end == size) {
                    for (int j = 0; j < 8 && k + a.pos[j] < size; ++j) sieve_[k + a.pos[j]] &= a.clear[j];
                }
                a.k = k;
            };
            for (Prime& a : states) mark(a);
            for (; 1LL * p * p < 30LL * end; p += 2) {
                if (!(sieve_[p / 30] & mask[p % 30])) continue;
                Prime a;
                a.p = p;
                a.k = p * (p / 30);
                // 最初の組で p² 未満の倍数は処理済み。
                for (int j = 0; j < 8; ++j) {
                    const int r = residues[j];
                    a.pos[j] = p * r / 30;
                    a.clear[j] = static_cast<Byte>(~mask[p * r % 30]);
                    if (r >= p % 30 && a.k + a.pos[j] < size) sieve_[a.k + a.pos[j]] &= a.clear[j];
                }
                a.k += p;
                mark(a);
                if (end < size) states.push_back(a);
            }
        }
        const int bits = std::upper_bound(residues, residues + 8, n_ % 30) - residues;
        sieve_[size - 1] &= (1 << bits) - 1;
    }

public:
    IsPrime(int N) : n_(std::max(N, 0)) {
        assert(N >= 0);
        if (N < 2) return;
        const int size = N / 30 + 1;
        sieve_.resize((size + 7) & ~7);
        build(size);

        // 必要な個数を先に数えて列挙中の再確保を避ける。
        int count = 1 + (N >= 3) + (N >= 5);
        for (int i = 0; i < size; i += 8) count += popcount(word(sieve_.data() + i));
        primes_.resize(count);
        int num = 0;
        for (int p : {2, 3, 5}) if (p <= N) primes_[num++] = p;
        for (int i = 0; i < size; i += 8) {
            auto w = word(sieve_.data() + i);
            while (w) {
                int j = first_bit(w);
                primes_[num++] = 30 * i + values[j];
                w &= w - 1;
            }
        }
    }

    bool is_prime(int x) const {
        if (static_cast<unsigned>(x) > static_cast<unsigned>(n_)) return false;
        if (x < 7) return x == 2 || x == 3 || x == 5;
        return sieve_[x / 30] & mask[x % 30];
    }
    int limit() const { return n_; }
    int count() const { return static_cast<int>(primes_.size()); }
    const std::vector<int>& get_primes() const& { return primes_; }
};

#endif // is_prime_HPP
