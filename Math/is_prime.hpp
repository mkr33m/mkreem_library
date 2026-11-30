#ifndef is_prime_HPP
#define is_prime_HPP

#include <vector>

class IsPrime {
private:
    int N;
    std::vector<bool> is_prime_;
    std::vector<int> primes_;

public:
    IsPrime(int N) : N(N), is_prime_(static_cast<std::size_t>(N) + 1, true), primes_() {
        is_prime_[0] = false;
        if (N >= 1) {
            is_prime_[1] = false;
        }
        
        for (int i = 2; i <= N / i; ++i) {
            if (!is_prime_[i]) {
                continue;
            }
            for (long long j = 1LL * i * i; j <= N; j += i) {
                is_prime_[j] = false;
            }
        }

        for (std::size_t i = 2; i < is_prime_.size(); ++i) {
            if (is_prime_[i]) {
                primes_.push_back((int)i);
            }
        }
    }

    bool is_prime(int x) {
        return is_prime_[x];
    }
    const std::vector<int>& get_primes() const& {
        return primes_;
    }
};

#endif // is_prime_HPP