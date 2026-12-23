#ifndef SparseTable_HPP
#define SparseTable_HPP

#include <algorithm>
#include <cassert>
#include <limits>
#include <utility>
#include <vector>

namespace sparse_table_detail {
template<class T> T minimum(const T& x, const T& y) { return std::min(x, y); }
inline int floor_log(unsigned n) {
    return std::numeric_limits<unsigned>::digits - 1 - __builtin_clz(n);
}
} // namespace sparse_table_detail

// op は結合的かつ冪等。区間を重ねてよいので単位元も可換性も不要。
template<class S, auto op = sparse_table_detail::minimum<S>>
class SparseTable {
    int n = 0;
    std::vector<std::vector<S>> rows;
public:
    SparseTable() = default;
    explicit SparseTable(std::vector<S> a) { build(std::move(a)); }
    void build(std::vector<S> a) {
        assert(a.size() <= static_cast<std::size_t>(std::numeric_limits<int>::max()));
        n = static_cast<int>(a.size());
        rows.clear();
        if (!n) return;
        rows.reserve(sparse_table_detail::floor_log(n) + 1);
        rows.push_back(std::move(a));
        for (int half = 1; half <= n / 2; half <<= 1) {
            int len = n - 2 * half + 1;
            const auto& prev = rows.back();
            std::vector<S> row;
            row.reserve(len);
            for (int i = 0; i < len; ++i) row.push_back(op(prev[i], prev[i + half]));
            rows.push_back(std::move(row));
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
