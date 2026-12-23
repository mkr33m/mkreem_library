#ifndef Compression_HPP
#define Compression_HPP

#include <algorithm>
#include <array>
#include <cassert>
#include <limits>
#include <numeric>
#include <type_traits>
#include <utility>
#include <vector>

namespace compression_detail {
inline int size_of(std::size_t n) {
    assert(n <= static_cast<std::size_t>(std::numeric_limits<int>::max()));
    return static_cast<int>(n);
}
template<class T>
void normalize(std::vector<T>& a) {
    if (!std::is_sorted(a.begin(), a.end())) std::sort(a.begin(), a.end());
    a.erase(std::unique(a.begin(), a.end(),
        [](const T& x, const T& y) { return !(x < y) && !(y < x); }), a.end());
}

// rank[i] は a[i] の順位。必要なときだけ逆変換表も保存する。
template<class T>
std::vector<int> ranks(const std::vector<T>& a, std::vector<T>* values = nullptr) {
    const int n = size_of(a.size());
    if (!n) return {};
    std::vector<int> rank(n);
    if (std::is_sorted(a.begin(), a.end())) {
        if (values) values->push_back(a[0]);
        for (int i = 1; i < n; ++i) {
            bool diff = a[i - 1] < a[i];
            rank[i] = rank[i - 1] + diff;
            if (diff && values) values->push_back(a[i]);
        }
        return rank;
    }
    std::vector<int> order;
    if constexpr (std::is_integral_v<T> && !std::is_same_v<T, bool> && sizeof(T) <= 8) {
        using U = std::make_unsigned_t<T>;
        auto [lo, hi] = std::minmax_element(a.begin(), a.end());
        U base = U(*lo), span = U(U(*hi) - base);
        auto key = [&](int i) { return U(U(a[i]) - base); };
        // 値域が狭いときはソートも二分探索も不要。
        if (static_cast<unsigned long long>(span) < 2ULL * a.size()) {
            std::vector<int> id(std::size_t(span) + 1, -1);
            for (int i = 0; i < n; ++i) id[key(i)] = i;
            int next = 0;
            for (int& j : id) if (j >= 0) {
                if (values) values->push_back(a[j]);
                j = next++;
            }
            for (int i = 0; i < n; ++i) rank[i] = id[key(i)];
            return rank;
        }
        if (n >= 1024) {
            // 8 bit ずつ安定に基数ソート。rank のバッファを作業領域に使う。
            order.resize(n);
            std::iota(order.begin(), order.end(), 0);
            for (unsigned shift = 0; span; span >>= 8, shift += 8) {
                std::array<int, 256> count{};
                auto digit = [&](int i) { return (key(i) >> shift) & 255u; };
                for (int i = 0; i < n; ++i) ++count[digit(i)];
                int sum = 0;
                for (int& c : count) { int k = c; c = sum; sum += k; }
                for (int i : order) rank[count[digit(i)]++] = i;
                order.swap(rank);
            }
        }
    }
    if (order.empty()) {
        order.resize(n);
        std::iota(order.begin(), order.end(), 0);
        std::sort(order.begin(), order.end(), [&](int x, int y) { return a[x] < a[y]; });
    }
    int k = -1, prev = -1;
    for (int i : order) {
        if (prev < 0 || a[prev] < a[i]) {
            ++k;
            if (values) values->push_back(a[i]);
        }
        rank[i] = k;
        prev = i;
    }
    return rank;
}
} // namespace compression_detail

template<class T>
std::vector<int> compress(const std::vector<T>& a) {
    return compression_detail::ranks(a);
}

template<class T>
std::pair<std::vector<int>, std::vector<T>> compress_with_values(const std::vector<T>& a) {
    std::vector<T> values;
    auto rank = compression_detail::ranks(a, &values);
    return {std::move(rank), std::move(values)};
}

template<class T>
class Compression {
    std::vector<T> keys;
public:
    Compression() = default;
    explicit Compression(std::vector<T> a) : keys(std::move(a)) {
        compression_detail::normalize(keys);
    }
    template<class... Rest>
    Compression(const std::vector<T>& a, const std::vector<T>& b, const Rest&... rest) {
        keys.reserve(a.size() + b.size() + (std::size_t{} + ... + rest.size()));
        auto append = [&](const auto& v) { keys.insert(keys.end(), v.begin(), v.end()); };
        append(a);
        append(b);
        (append(rest), ...);
        compression_detail::normalize(keys);
    }
    int size() const { return compression_detail::size_of(keys.size()); }
    bool empty() const { return keys.empty(); }
    const std::vector<T>& values() const { return keys; }
    typename std::vector<T>::const_reference operator[](int i) const {
        assert(0 <= i && i < size());
        return keys[i];
    }
    int lower_bound(const T& x) const {
        return int(std::lower_bound(keys.begin(), keys.end(), x) - keys.begin());
    }
    int upper_bound(const T& x) const {
        return int(std::upper_bound(keys.begin(), keys.end(), x) - keys.begin());
    }
    int index(const T& x) const {
        int i = lower_bound(x);
        return i == size() || x < keys[i] ? -1 : i;
    }
    bool contains(const T& x) const { return index(x) >= 0; }
    std::vector<int> encode(const std::vector<T>& a) const {
        std::vector<int> ids;
        ids.reserve(a.size());
        for (const auto& x : a) ids.push_back(index(x));
        return ids;
    }
    std::vector<T> decode(const std::vector<int>& ids) const {
        std::vector<T> a;
        a.reserve(ids.size());
        for (int i : ids) a.push_back((*this)[i]);
        return a;
    }
};

#endif // Compression_HPP
