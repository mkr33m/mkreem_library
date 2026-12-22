#ifndef MKREEM_ROLLBACK_MP_HPP
#define MKREEM_ROLLBACK_MP_HPP

#include "OnlineMP.hpp"
#include <array>
#include <cstdint>

// 小さな固定アルファベット [Base, Base + Sigma) 用。
// 追加は償却 O(Sigma)、末尾削除は O(1)。reserve 済みなら追加も最悪 O(Sigma)。
template<int Sigma, int Base = 0, class T = char>
class RollbackMP : public mp_online_detail::PrefixState<RollbackMP<Sigma, Base, T>> {
    static_assert(Sigma > 0 && std::is_integral_v<T>);
    std::vector<std::array<int, Sigma>> next_;

    template<class U>
    static int index(U x) {
        static_assert(std::is_integral_v<U> && sizeof(U) <= sizeof(std::uint64_t));
        if constexpr (std::is_same_v<U, char> && Base >= 0)
            return index(static_cast<unsigned char>(x));
        // Base が負の場合、巨大な符号なし整数を負数の表現と取り違えない。
        if constexpr (std::is_unsigned_v<U> && Base < 0)
            if (x > INT_MAX) throw std::out_of_range("RollbackMP symbol");
        const auto c = std::uint64_t(x) - std::uint64_t(Base);
        if (c >= Sigma) throw std::out_of_range("RollbackMP symbol");
        return int(c);
    }

public:
    using value_type = T;
    RollbackMP() = default;
    template<class S>
    explicit RollbackMP(const S& s) { this->init(s); }

    void reserve(int n) {
        this->reserve_state(n);
        next_.reserve(n);
    }

    // 入力型のまま範囲を検査し、追加後の最長真 border の長さを返す。
    template<class U = T>
    int push_back(U x) {
        const int c = index(x), n = this->size();
        if (n == INT_MAX - 1) throw std::length_error("MP length");
        // 状態 n の遷移は fail[n] の行を継承する。上書き前の c 列が fail[n+1]。
        if (n == 0) next_.emplace_back();
        else next_.push_back(next_[this->fail_.back()]);
        const int j = next_.back()[c];
        next_.back()[c] = n + 1;
        this->push_state(j);
        return j;
    }

    void pop_back() {
        if (this->empty()) throw std::out_of_range("RollbackMP pop_back");
        next_.pop_back();
        this->fail_.pop_back();
        this->count_.pop_back();
    }

    // mark は現在の履歴上の長さ。切り捨てた別の枝は復元しない。
    int snapshot() const { return this->size(); }
    void rollback(int mark) {
        if (mark < 0 || mark > this->size()) throw std::out_of_range("RollbackMP mark");
        next_.resize(mark);
        this->fail_.resize(mark + 1);
        this->count_.resize(mark + 1);
    }
    void clear() { rollback(0); }
};

#endif // MKREEM_ROLLBACK_MP_HPP
