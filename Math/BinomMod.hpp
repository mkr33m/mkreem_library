#ifndef binom_mod_HPP
#define binom_mod_HPP

#include <cassert>
#include <vector>

template <typename T>
struct BinomMod {
private:
    int MAX_N = -1;
    std::vector<T> factorial, factorial_inv;

public:
    BinomMod() = default;
    BinomMod(int MAX_N) : MAX_N(MAX_N) {
        assert(MAX_N >= 0);
        auto count = static_cast<std::size_t>(MAX_N) + 1;
        factorial.resize(count, T(0));
        factorial_inv.resize(count, T(0));
        factorial[0] = 1;
        for (int i = 0; i < MAX_N; ++i) {
            factorial[i + 1] = factorial[i] * (i + 1);
        }
        factorial_inv[MAX_N] = factorial[MAX_N].inv();
        for (int i = MAX_N - 1; i >= 0; i--) {
            factorial_inv[i] = factorial_inv[i + 1] * (i + 1);
        }
    }

    T val(int N, int K) {
        if (N < K || N < 0 || K < 0) {
            return T(0);
        }
        assert(N <= MAX_N);
        return factorial[N] * factorial_inv[K] * factorial_inv[N - K];
    }
};

#endif // binom_mod_HPP