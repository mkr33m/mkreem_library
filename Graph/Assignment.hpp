#ifndef Assignment_HPP
#define Assignment_HPP

#include <algorithm>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
#include <immintrin.h>
#endif

namespace assignment_detail {

struct Candidates {
    static constexpr int capacity = 48;
    int size = 0;
    int cols[capacity];
};

#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
__attribute__((target("avx2")))
inline bool collect(const int* row, const int* low, int m, unsigned cutoff, Candidates& out) {
    // low は列最小値。差は [0, UINT_MAX] に収まるので符号なしで比較する。
    const auto bound = _mm256_set1_epi32(int(cutoff));
    int j = 0;
    for (; j <= m - 32; j += 32) {
        unsigned mask = 0;
        for (int k = 0; k < 32; k += 8) {
            const auto x = _mm256_loadu_si256((const __m256i*)(row + j + k));
            const auto y = _mm256_loadu_si256((const __m256i*)(low + j + k));
            const auto d = _mm256_sub_epi32(x, y);
            const auto pick = _mm256_cmpeq_epi32(_mm256_min_epu32(d, bound), d);
            mask |= unsigned(_mm256_movemask_ps(_mm256_castsi256_ps(pick))) << k;
        }
        for (; mask; mask &= mask - 1) {
            if (out.size == Candidates::capacity) return false;
            out.cols[out.size++] = j + __builtin_ctz(mask);
        }
    }
    for (; j < m; ++j) {
        if (unsigned(row[j]) - unsigned(low[j]) > cutoff) continue;
        if (out.size == Candidates::capacity) return false;
        out.cols[out.size++] = j;
    }
    return true;
}
#endif

template<class D, class T>
std::vector<Candidates> shortlist(const std::vector<std::vector<T>>& a,
                                  const std::vector<T>& low, int n, D& cutoff) {
    // 3 行を標本に、各行で十数列程度が残る閾値を見積もる。
    // 閾値は速さにだけ影響する。候補が多すぎるときは通常の探索を使う。
    if (n < 192) return {};
    std::vector<D> sample(n);
    for (int i : {0, n / 3, 2 * (n / 3)}) {
        for (int j = 0; j < n; ++j) sample[j] = D(a[i][j]) - low[j];
        std::nth_element(sample.begin(), sample.begin() + 12, sample.end());
        cutoff += sample[12];
    }
    cutoff /= 3;
    if (!cutoff) return {};
    std::vector<Candidates> lists(n);
    for (int i = 0; i < n; ++i) {
        auto& out = lists[i];
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
        if constexpr (std::is_same_v<T, int>) {
            if (__builtin_cpu_supports("avx2")) {
                if (!collect(a[i].data(), low.data(), n, unsigned(cutoff), out)) return {};
                continue;
            }
        }
#endif
        for (int j = 0; j < n; ++j) {
            if (D(a[i][j]) - low[j] > cutoff) continue;
            if (out.size == Candidates::capacity) return {};
            out.cols[out.size++] = j;
        }
    }
    return lists;
}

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
    D cutoff = 0;
    std::vector<Candidates> lists;
    std::vector<D> price(m);
    std::vector<int> owner(m, -1);
    if (n == m) {
        auto low = a[0];
        for (int i = 1; i < n; ++i)
            for (int j = 0; j < m; ++j) low[j] = std::min(low[j], a[i][j]);
        std::copy(low.begin(), low.end(), price.begin());
        lists = shortlist(a, low, n, cutoff);
    }

    // 最安と次点の差だけ列ポテンシャルを下げ、未割当行を減らす。
    // 追い出された行の再処理回数には上限を設ける。
    constexpr D inf = std::numeric_limits<D>::max();
    long long budget = 3LL * n;
    for (int pass = 0; pass < (lists.empty() ? 12 : 64) && budget; ++pass) {
        bool changed = false;
        for (int i = 0; i < n && budget; ++i) if (match[i] < 0) {
            --budget;
            D best = inf, second = inf;
            int col = -1;
            auto scan = [&](const int* ids, int len) {
                for (int k = 0; k < len; ++k) {
                    int j = ids ? ids[k] : k;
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
            };
            if (!lists.empty()) scan(lists[i].cols, lists[i].size);
            // 列価格は下がるだけなので、候補外の補正費用は常に cutoff より大きい。
            if (lists.empty() || second > cutoff) {
                col = -1;
                best = second = inf;
                scan(nullptr, m);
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

    std::vector<D> dist(m);
    std::vector<int> via(m), cols(m);
    constexpr int block = 32;
    std::vector<D> mins(lists.empty() ? 0 : (m - 1) / block + 1);
    // cols[0,left) は処理済み、[left,right) は同じ距離で確定した未処理の列。
    // 候補探索ではブロックごとに、次に確定しうる距離の下限を管理する。
    auto augment = [&](int root, auto sparse) {
        int left = 0, right = 0;
        D best = inf, bound = inf;
        for (int j = 0; j < m; ++j) {
            via[j] = root;
            dist[j] = D(a[root][j]) - price[j];
        }
        if (sparse) {
            std::fill(mins.begin(), mins.end(), inf);
            for (int j = 0; j < m; ++j) mins[j / block] = std::min(mins[j / block], dist[j]);
        }
        int free_col = -1;
        while (free_col < 0) {
            if (left == right) {
                if (sparse) {
                    best = *std::min_element(mins.begin(), mins.end());
                    if (best > bound) return false;
                    for (int b = 0; b < int(mins.size()); ++b) if (mins[b] == best) {
                        D next = inf;
                        for (int j = b * block; j < m && j / block == b; ++j) {
                            if (dist[j] == best) cols[right++] = j;
                            if (dist[j] > best) next = std::min(next, dist[j]);
                        }
                        mins[b] = next;
                    }
                    // 同距離での緩和により、ブロックの最小値が古くなっていた場合。
                    if (left == right) continue;
                } else {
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
                }
                for (int k = left; k < right; ++k) if (owner[cols[k]] < 0) {
                    free_col = cols[k];
                    break;
                }
                if (free_col >= 0) break;
            }
            int j = cols[left++], i = owner[j];
            D offset = best - a[i][j] + price[j];
            const auto& row = a[i];
            if (sparse) {
                // 省いた緩和先の距離は必ず offset + cutoff より大きい。
                // 最短性を保証できなくなったら、価格も割当も変えずに戻る。
                bound = std::min(bound, offset + cutoff);
                if (best > bound) return false;
            }
            int end = sparse ? lists[i].size : m;
            for (int k = sparse ? 0 : right; k < end; ++k) {
                int v = sparse ? lists[i].cols[k] : cols[k];
                D x = offset + row[v] - price[v];
                if (x >= dist[v]) continue;
                dist[v] = x;
                via[v] = i;
                if (sparse && x > best) mins[v / block] = std::min(mins[v / block], x);
                if (x == best) {
                    if (owner[v] < 0) {
                        free_col = v;
                        break;
                    }
                    if (sparse) cols[right++] = v;
                    else std::swap(cols[k], cols[right++]);
                }
            }
        }
        for (int k = 0; k < left; ++k) price[cols[k]] += dist[cols[k]] - best;
        while (free_col != -1) {
            int i = via[free_col];
            owner[free_col] = i;
            std::swap(match[i], free_col);
        }
        return true;
    };
    std::iota(cols.begin(), cols.end(), 0);
    for (int root = 0; root < n; ++root) if (match[root] < 0) {
        if (!lists.empty()) {
            if (augment(root, std::true_type{})) continue;
            lists.clear();
            std::iota(cols.begin(), cols.end(), 0);
        }
        augment(root, std::false_type{});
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
