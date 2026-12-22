#ifndef KMPAutomaton_HPP
#define KMPAutomaton_HPP

#include "MP.hpp"
#include <array>
#include <cassert>
#include <climits>
#include <cstdint>
#include <stdexcept>
#include <type_traits>
#include <vector>

// 状態は現在の末尾に一致するパターンの最長接頭辞の長さ。
template<int Sigma, int Base = 0>
class KMPAutomaton {
    static_assert(Sigma > 0);
    std::vector<std::array<int, Sigma>> next_;

    template<class T>
    static int encode(T x) {
        static_assert(std::is_integral_v<T> && sizeof(T) <= sizeof(std::uint64_t));
        // AhoCorasick 同様、Base が非負のとき char は符号なしバイトとする。
        if constexpr (std::is_same_v<T, char> && Base >= 0)
            return encode(static_cast<unsigned char>(x));
        if constexpr (std::is_unsigned_v<T> && Base < 0)
            if (x > INT_MAX) return -1;
        const auto c = std::uint64_t(x) - std::uint64_t(Base);
        return c < Sigma ? int(c) : -1;
    }

public:
    template<class S>
    explicit KMPAutomaton(const S& pattern) {
        const auto fail = MP(pattern);
        next_.reserve(fail.size());
        next_.emplace_back();
        for (int i = 0; i + 1 < int(fail.size()); ++i) {
            const int c = encode(pattern[i]);
            if (c < 0) throw std::out_of_range("KMPAutomaton symbol");
            next_[i][c] = i + 1;
            // 失敗先の行を複製。受理状態にも行を用意し、重複一致を拾う。
            next_.push_back(next_[fail[i + 1]]);
        }
    }

    int size() const { return int(next_.size()); }
    bool is_accept(int state) const { return state == size() - 1; }
    int to(int state, int index) const {
        assert(0 <= state && state < size() && 0 <= index && index < Sigma);
        return next_[state][index];
    }
    template<class T>
    int step(int state, T x) const {
        const int c = encode(x);
        return c < 0 ? 0 : to(state, c);
    }

    // 行が遷移元、列が遷移先。既定では受理状態を除き、パターンを避ける列を数える。
    template<class T = long long>
    std::vector<std::vector<T>> transition_matrix(bool avoid = true) const {
        const int n = size() - int(avoid);
        std::vector<std::vector<T>> a(n, std::vector<T>(n, T(0)));
        for (int v = 0; v < n; ++v)
            for (int u : next_[v])
                if (u < n) a[v][u] += T(1);
        return a;
    }
};

#endif // KMPAutomaton_HPP
