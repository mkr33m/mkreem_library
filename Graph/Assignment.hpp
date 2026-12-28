#ifndef Assignment_HPP
#define Assignment_HPP

#include <algorithm>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

namespace assignment_detail {
template<class D, class T>
std::pair<long long, std::vector<int>> solve(const std::vector<std::vector<T>>& a, int n, int m) {
    std::vector<int> match(n, -1);
    auto result = [&]() {
        __int128 cost = 0;
        for (int i = 0; i < n; ++i) cost += a[i][match[i]];
        if (cost < std::numeric_limits<long long>::min() ||
            cost > std::numeric_limits<long long>::max())
            throw std::overflow_error("assignment: cost overflow");
        return std::make_pair(static_cast<long long>(cost), std::move(match));
    };

    // 正方 Monge 行列と逆 Monge 行列は、隣接 2 行の差を調べれば解が確定する。
    if (n == m) {
        bool ascending = true, descending = true;
        for (int i = 1; i < n && (ascending || descending); ++i) {
            D last = D(a[i][0]) - a[i - 1][0];
            for (int j = 1; j < m; ++j) {
                D cur = D(a[i][j]) - a[i - 1][j];
                ascending &= cur <= last;
                descending &= cur >= last;
                last = cur;
            }
        }
        if (ascending || descending) {
            for (int i = 0; i < n; ++i) match[i] = ascending ? i : n - 1 - i;
            return result();
        }
    }

    // 各マッチ済み行では a[i][j] - price[j] が割当先で最小となるよう保つ。
    // 正方なら全列を使うので、初期値に列最小値を使える。
    std::vector<D> price(m);
    std::vector<int> owner(m, -1);
    if (n == m) {
        auto low = a[0];
        for (int i = 1; i < n; ++i)
            for (int j = 0; j < m; ++j) low[j] = std::min(low[j], a[i][j]);
        std::copy(low.begin(), low.end(), price.begin());
    }

    // 最安と次点の差だけ列ポテンシャルを下げ、未割当行を減らす。
    // 追い出された行の再処理回数には上限を設ける。
    constexpr D inf = std::numeric_limits<D>::max();
    long long budget = 3LL * n;
    for (int pass = 0; pass < 12 && budget; ++pass) {
        bool changed = false;
        for (int i = 0; i < n && budget; ++i) if (match[i] < 0) {
            --budget;
            D best = inf, second = inf;
            int col = -1;
            for (int j = 0; j < m; ++j) {
                D x = D(a[i][j]) - price[j];
                if (x > second) continue;
                if (x < best || (x == best && owner[j] < 0)) {
                    second = best;
                    best = x;
                    col = j;
                    // 正方行列では補正費用は非負。空き列が 0 で並べば決まる。
                    if (n == m && second == 0 && owner[j] < 0) break;
                } else {
                    second = x;
                }
            }
            if (owner[col] >= 0) {
                if (best == second) continue;
                match[owner[col]] = -1;
            }
            price[col] -= second - best;
            match[i] = col;
            owner[col] = i;
            changed = true;
        }
        if (!changed) break;
    }

    // 残りは密グラフ用の最短増加路法。未確定列だけを連続した区間で管理する。
    std::vector<D> dist(m);
    std::vector<int> via(m), cols(m);
    std::iota(cols.begin(), cols.end(), 0);
    for (int root = 0; root < n; ++root) if (match[root] < 0) {
        // cols は前から確定済み、現在の最小距離、その他に分割する。
        int left = 0, right = 0;
        D best = inf;
        for (int j = 0; j < m; ++j) {
            via[j] = root;
            dist[j] = D(a[root][j]) - price[j];
        }
        int free_col = -1;
        while (free_col < 0) {
            if (left == right) {
                best = inf;
                for (int k = left; k < m; ++k) {
                    int j = cols[k];
                    if (dist[j] > best) continue;
                    if (dist[j] < best) {
                        right = left;
                        best = dist[j];
                    }
                    std::swap(cols[k], cols[right++]);
                }
                for (int k = left; k < right; ++k) if (owner[cols[k]] < 0) {
                    free_col = cols[k];
                    break;
                }
                if (free_col >= 0) break;
            }
            int j = cols[left++], i = owner[j];
            // マッチ済み行 i の割当先 j は最安なので、更新後も距離は best 以上。
            D offset = best - a[i][j] + price[j];
            const auto& row = a[i];
            for (int k = right; k < m; ++k) {
                int v = cols[k];
                D x = offset + row[v] - price[v];
                if (x >= dist[v]) continue;
                dist[v] = x;
                via[v] = i;
                if (x == best) {
                    if (owner[v] < 0) {
                        free_col = v;
                        break;
                    }
                    std::swap(cols[k], cols[right++]);
                }
            }
        }
        for (int k = 0; k < left; ++k) price[cols[k]] += dist[cols[k]] - best;
        while (free_col != -1) {
            int i = via[free_col];
            owner[free_col] = i;
            std::swap(match[i], free_col);
        }
    }
    return result();
}

}  // namespace assignment_detail

// 各行 i に相異なる列 p[i] を割り当て、総費用と p を返す。行数 <= 列数。
template<class T>
std::pair<long long, std::vector<int>> min_cost_assignment(const std::vector<std::vector<T>>& a) {
    static_assert(std::is_integral_v<T> && std::is_signed_v<T> && sizeof(T) <= 8);
    const int n = int(a.size());
    if (!n) return {0, {}};
    const int m = int(a[0].size());
    if (n > m) throw std::invalid_argument("assignment: too few columns");
    for (const auto& r : a)
        if (int(r.size()) != m) throw std::invalid_argument("assignment: ragged matrix");

    // 費用の絶対値を A とする。空き列の価格は初期値のままなので、割当先の
    // 補正費用は空き列以下 (<= 2A)。よって探索中の価格は [-3A,A]、
    // 確定距離の絶対値は 2A 以下、緩和候補の絶対値は 8A 以下となる。
    if constexpr (sizeof(T) > 4) {
        constexpr long long bound = std::numeric_limits<long long>::max() / 8;
        for (const auto& row : a)
            for (T x : row)
                if (x < -bound || x > bound) return assignment_detail::solve<__int128>(a, n, m);
    }
    return assignment_detail::solve<long long>(a, n, m);
}

#endif // Assignment_HPP
