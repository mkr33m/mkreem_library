#ifndef MKREEM_ONLINE_MP_HPP
#define MKREEM_ONLINE_MP_HPP

#include <algorithm>
#include <climits>
#include <iterator>
#include <stdexcept>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

namespace mp_online_detail {

template<class S>
decltype(auto) sequence(const S& s) {
    if constexpr (std::is_array_v<S> && std::is_same_v<std::remove_extent_t<S>, char>) {
        const auto end = std::find(s, s + std::extent_v<S>, '\0');
        return std::string_view(s, end - s);
    } else if constexpr (std::is_convertible_v<const S&, std::string_view>) {
        return std::string_view(s);
    } else {
        return (s);
    }
}

template<class S>
using Symbol = typename std::iterator_traits<decltype(std::begin(sequence(std::declval<const S&>())))>::value_type;

// fail[i] は長さ i の接頭辞の最長真 border。count[i] は空を除いた真 border の数。
template<class Derived>
class PrefixState {
protected:
    std::vector<int> fail_{-1}, count_{0};

    void reserve_state(int n) {
        if (n < 0 || n == INT_MAX) throw std::length_error("MP length");
        fail_.reserve(n + 1);
        count_.reserve(n + 1);
    }

    void push_state(int j) {
        fail_.push_back(j);
        count_.push_back(j ? count_[j] + 1 : 0);
    }

    template<class S>
    void init(const S& s) {
        auto&& a = sequence(s);
        if (std::size(a) >= INT_MAX) throw std::length_error("MP length");
        static_cast<Derived&>(*this).reserve(int(std::size(a)));
        append(std::begin(a), std::end(a));
    }

public:
    int size() const { return int(fail_.size()) - 1; }
    bool empty() const { return size() == 0; }
    const std::vector<int>& fail() const { return fail_; }
    int longest_border() const { return empty() ? 0 : fail_.back(); }
    int border_count() const { return count_.back(); }
    int min_period() const { return size() - longest_border(); }
    int repeat_count() const {
        const int p = min_period();
        return p == 0 ? 0 : (size() % p == 0 ? size() / p : 1);
    }
    bool is_primitive() const { return repeat_count() == 1; }

    template<class It>
    void append(It first, It last) {
        for (; first != last; ++first) static_cast<Derived&>(*this).push_back(*first);
    }

    template<class S>
    void append(const S& s) {
        auto&& a = sequence(s);
        append(std::begin(a), std::end(a));
    }
};

} // namespace mp_online_detail

// 末尾への追加は償却 O(1)。巻き戻しも行う場合は RollbackMP を使う。
template<class T = char>
class OnlineMP : public mp_online_detail::PrefixState<OnlineMP<T>> {
    std::vector<T> seq_;

public:
    using value_type = T;
    OnlineMP() = default;
    template<class S>
    explicit OnlineMP(const S& s) { this->init(s); }

    void reserve(int n) {
        this->reserve_state(n);
        seq_.reserve(n);
    }

    // 追加後の最長真 border の長さを返す。
    int push_back(const T& x) {
        if (this->size() == INT_MAX - 1) throw std::length_error("MP length");
        int j = this->fail_.back();
        while (j >= 0 && !(seq_[j] == x)) j = this->fail_[j];
        seq_.push_back(x);
        this->push_state(j + 1);
        return j + 1;
    }

    void clear() {
        seq_.clear();
        this->fail_.assign(1, -1);
        this->count_.assign(1, 0);
    }
};

template<class S>
OnlineMP(const S&) -> OnlineMP<mp_online_detail::Symbol<S>>;

#endif // MKREEM_ONLINE_MP_HPP
