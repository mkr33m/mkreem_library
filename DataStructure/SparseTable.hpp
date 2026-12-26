#ifndef SparseTable_HPP
#define SparseTable_HPP

#include <algorithm>
#include <cassert>
#include <limits>
#include <memory>
#include <type_traits>
#include <utility>
#include <vector>

namespace sparse_table_detail {
template<class T> T minimum(const T& x, const T& y) { return std::min(x, y); }
template<class T>
inline constexpr bool is_int128_v =
#ifdef __SIZEOF_INT128__
    std::is_same_v<std::remove_cv_t<T>, __int128> ||
    std::is_same_v<std::remove_cv_t<T>, unsigned __int128>;
#else
    false;
#endif
inline int floor_log(unsigned n) {
    return std::numeric_limits<unsigned>::digits - 1 - __builtin_clz(n);
}
} // namespace sparse_table_detail

// op は結合的かつ冪等。区間を重ねてよいので単位元も可換性も不要。
template<class S, auto op = sparse_table_detail::minimum<S>>
class SparseTable {
    int n = 0;
    // 算術型の各段は構築後に変更しない。コピーで共有しても build は別の段を作る。
    static constexpr bool numeric =
        (std::is_arithmetic_v<S> || sparse_table_detail::is_int128_v<S>) && !std::is_same_v<S, bool>;
    using Row = std::conditional_t<numeric, std::shared_ptr<const S[]>, std::vector<S>>;
    std::vector<Row> rows;
public:
    SparseTable() = default;
    explicit SparseTable(std::vector<S> a) { build(std::move(a)); }
    void build(std::vector<S> a) {
        assert(a.size() <= static_cast<std::size_t>(std::numeric_limits<int>::max()));
        n = static_cast<int>(a.size());
        rows.clear();
        if (!n) return;
        rows.reserve(sparse_table_detail::floor_log(n) + 1);
        if constexpr (numeric) {
            // 最下段は入力 vector の所有権ごと移し、データ部分を指す。
            auto base = std::make_shared<std::vector<S>>(std::move(a));
            rows.emplace_back(base, base->data());
        } else {
            rows.push_back(std::move(a));
        }
        for (int half = 1; half <= n / 2; half <<= 1) {
            int len = n - 2 * half + 1;
            const auto& prev = rows.back();
            if constexpr (numeric) {
                // 直後に全要素を上書きするので、値初期化と push_back の分岐を省く。
                std::shared_ptr<S[]> row(new S[len]);
                for (int i = 0; i < len; ++i) row[i] = op(prev[i], prev[i + half]);
                rows.push_back(std::move(row));
            } else {
                // ユーザー定義型にデフォルト構築や代入を要求しない。
                std::vector<S> row;
                row.reserve(len);
                for (int i = 0; i < len; ++i) row.push_back(op(prev[i], prev[i + half]));
                rows.push_back(std::move(row));
            }
        }
    }
    int size() const { return n; }
    bool empty() const { return n == 0; }
    S get(int i) const { assert(0 <= i && i < n); return rows[0][i]; }
    S prod(int l, int r) const {
        assert(0 <= l && l < r && r <= n);
        int k = sparse_table_detail::floor_log(r - l);
        return op(rows[k][l], rows[k][r - (1 << k)]);
    }
    S all_prod() const { return prod(0, n); }
};

#endif // SparseTable_HPP
