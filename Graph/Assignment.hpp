#ifndef Assignment_HPP
#define Assignment_HPP

#include <algorithm>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

// 各行 i に相異なる列 p[i] を割り当て、総費用と p を返す。行数 <= 列数。
template<class T>
std::pair<long long, std::vector<int>> min_cost_assignment(const std::vector<std::vector<T>>& a) {
    static_assert(std::is_integral_v<T> && std::is_signed_v<T> && sizeof(T) <= 8);
    using D = std::conditional_t<(sizeof(T) <= 4), long long, __int128>;
    const int n = int(a.size());
    if (!n) return {0, {}};
    const int m = int(a[0].size());
    if (n > m) throw std::invalid_argument("assignment: too few columns");
    for (const auto& r : a)
        if (int(r.size()) != m) throw std::invalid_argument("assignment: ragged matrix");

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
        for (int j = 0; j < m; ++j) price[j] = a[0][j];
        for (int i = 1; i < n; ++i)
            for (int j = 0; j < m; ++j) price[j] = std::min(price[j], D(a[i][j]));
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
                if (x < best || (x == best && owner[j] < 0)) {
                    second = best;
                    best = x;
                    col = j;
                } else if (x < second) {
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
        int row = root, left = 0;
        D offset = 0;
        while (true) {
            int pick = -1;
            D best = inf;
            for (int k = left; k < m; ++k) {
                int j = cols[k];
                D x = offset + a[row][j] - price[j];
                if (!left || x < dist[j]) {
                    dist[j] = x;
                    via[j] = row;
                }
                if (dist[j] < best || (dist[j] == best && owner[j] < 0)) {
                    best = dist[j];
                    pick = k;
                }
            }
            int j = cols[pick];
            if (owner[j] < 0) {
                for (int k = 0; k < left; ++k) price[cols[k]] += dist[cols[k]] - best;
                while (j != -1) {
                    int i = via[j];
                    owner[j] = i;
                    std::swap(match[i], j);
                }
                break;
            }
            std::swap(cols[left++], cols[pick]);
            row = owner[j];
            offset = best - a[row][j] + price[j];
        }
    }
    return result();
}

#endif // Assignment_HPP
