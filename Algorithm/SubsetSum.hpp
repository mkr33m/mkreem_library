#ifndef MKREEM_SUBSET_SUM_HPP
#define MKREEM_SUBSET_SUM_HPP

#include "../DataStructure/DynamicBitset.hpp"
#include <algorithm>
#include <climits>
#include <memory>
#include <numeric>
#include <stdexcept>
#include <type_traits>
#include <vector>

namespace subset_sum_detail {

enum class Query { All, Exists, Max, Indices };

struct Group {
    int x, count, used = 0;
};

struct BitDP {
    using Word = std::uint64_t;
    DynamicBitset bits;
    int hi;
    // [left, right) は立ち得るビットが全て立った連続する語。ここへの書き込みは不要。
    int left = 0, right = 0;
    int stride;
    Word pattern = ~Word(0);

    BitDP(int limit, int covered, int output = 0) : hi(covered), stride(covered ? 1 : 0) {
        if (output > limit) bits.words.reserve((output >> 6) + 1);
        bits.resize(limit + 1);
        bits.set(0, covered + 1);
        right = (covered + 1) >> 6;
        // 末尾の範囲外への初到達を抑止。左シフトなので有効ビットに混入しない。
        if (bits.size() & 63) bits.words.back() |= ~DynamicBitset::through(limit);
    }

    template<bool Restore>
    void shift(int w, int id, int* parent, int low, int high) {
        hi += std::min(w, bits.size() - 1 - hi);
        const int d = w >> 6, s = w & 63, end = (hi >> 6) + 1;
        Word* b = bits.words.data();
        // 処理済みの重みが全て偶数などの場合、各語で立ち得るビットに絞る。
        if (!stride || (w & (stride - 1))) {
            stride = std::min(64, w & -w);
            pattern = stride == 64 ? 1 : ~Word(0) / ((Word(1) << stride) - 1);
            left = right = 0;
        }
        auto put = [&](int i, Word v) {
            if constexpr (Restore) {
                Word fresh = v & ~b[i];
                if (!fresh) return;
                b[i] |= v;
                if (fresh == ~Word(0)) {
                    std::fill_n(parent + (i << 6), 64, id);
                    return;
                }
                while (fresh) {
                    parent[(i << 6) + __builtin_ctzll(fresh)] = id;
                    fresh &= fresh - 1;
                }
            } else {
                b[i] |= v;
            }
        };
        // 上位から処理し、更新前の語だけを参照する。
        auto merge = [&](int l, int r) {
            if (!s) {
                for (int i = r - 1; i >= l; --i) put(i, b[i - d]);
            } else {
                for (int i = r - 1; i >= std::max(l, d + 1); --i)
                    put(i, (b[i - d] << s) | (b[i - d - 1] >> (64 - s)));
                if (l == d && l < r) put(d, b[0] << s);
            }
        };
        auto update = [&](int l, int r) {
            if (l >= right || r <= left) {
                merge(l, r);
            } else {
                if (r > right) merge(right, r);
                if (l < left) merge(l, left);
            }
        };
        // 既に選んだ k 個の和は [k*low, k*high]。語単位でも交わらない場合だけ分割。
        if (low >= 64 && (hi - w) / low <= 32) {
            const int kmax = (hi - w) / low;
            if (1LL * kmax * (high - low) <= low - 64) {
                for (int k = kmax; k >= 0; --k) {
                    const int last = int(std::min<long long>(hi, w + 1LL * k * high));
                    update((w + k * low) >> 6, (last >> 6) + 1);
                }
            } else {
                update(d, end);
            }
        } else {
            update(d, end);
        }

        // 先頭に穴があっても、中央から連続する区間を見つけて伸ばす。
        auto full = [&](int i) { return (b[i] & pattern) == pattern; };
        if (!right && full(end / 2)) left = right = end / 2;
        while (right < end && full(right)) ++right;
        while (left && full(left - 1)) --left;
    }

    void trim() { bits.trim(); }

    static Word reverse_bits(Word x) {
        constexpr Word m1 = 0x5555555555555555ULL, m2 = 0x3333333333333333ULL;
        constexpr Word m4 = 0x0f0f0f0f0f0f0f0fULL;
        x = ((x >> 1) & m1) | ((x & m1) << 1);
        x = ((x >> 2) & m2) | ((x & m2) << 2);
        x = ((x >> 4) & m4) | ((x & m4) << 4);
        return __builtin_bswap64(x);
    }

    static DynamicBitset single_word(int limit, Word word) {
        DynamicBitset out(limit + 1);
        out.words[0] = word & DynamicBitset::through(limit);
        return out;
    }

    // s と sum-s の可否は同じ。下半分を反転して上半分へ書く。
    DynamicBitset finish(int limit, int g, long long sum) {
        bits.trim();
        const int half = bits.size() - 1;
        const int last = limit / g;
        bits.resize(last + 1);
        if (half < last) {
            for (int i = half >> 6; i >= 0; --i) {
                const int j = int((sum - (i << 6)) >> 6);
                if (j > int(bits.words.size())) break;
                const int k = 63 - int(sum & 63);
                const Word v = reverse_bits(bits.words[i]);
                if (j < int(bits.words.size())) bits.words[j] |= v >> k;
                if (k && j > 0) bits.words[j - 1] |= v << (64 - k);
            }
            bits.trim();
        }
        if (g == 1) return std::move(bits);
        DynamicBitset out(limit + 1);
        // g 倍に戻す。全て立っている 64 個分は周期パターンをまとめて置く。
        Word block[64]{};
        if (g <= 64)
            for (int i = 0; i < 64; ++i) block[(i * g) >> 6] |= DynamicBitset::mask(i * g);
        for (int i = 0; i < int(bits.words.size()); ++i) {
            Word v = bits.words[i];
            if (g <= 64 && v == ~Word(0) && i + 1 < int(bits.words.size())) {
                std::copy_n(block, g, out.words.data() + i * g);
            } else {
                for (; v; v &= v - 1) out.set(((i << 6) + __builtin_ctzll(v)) * g);
            }
        }
        return out;
    }
};

// 左右の部分和をそれぞれソート済みのまま倍増させ、両端から突き合わせる。
// 各側は高々 18 個。目標と一致したときだけ選択したグループの個数を残す。
inline int meet(std::vector<Group>& groups, int goal, bool ceiling, int beyond) {
    // 和は 18 * INT_MAX 以下。下位 18 ビットには選んだ要素を保存する。
    using Entry = std::uint64_t;
    constexpr int shift = 18;
    int id[36], n = 0;
    for (int i = 0; i < int(groups.size()); ++i)
        for (int j = 0; j < groups[i].count; ++j) id[n++] = i;
    auto build = [&](int l, int r) {
        std::unique_ptr<Entry[]> data(new Entry[1 << (r - l)]);
        data[0] = 0;
        for (int i = l; i < r; ++i) {
            const int len = 1 << (i - l);
            const Entry add = (Entry(groups[id[i]].x) << shift) | len;
            // 大きい側の半分だけマージする。正の add により各反復の先頭で 0 <= j <= k。
            const Entry total = data[len - 1] + add;
            int k = len - 1, j = len - 1;
            if (len <= 512) {
                for (int p = 2 * len - 1; p >= len; --p) {
                    if (data[k] > data[j] + add) data[p] = data[k--];
                    else data[p] = data[j--] + add;
                }
            } else {
                for (int p = 2 * len - 1; p >= len; --p) {
                    const Entry x = data[k], y = data[j] + add;
                    data[p] = std::max(x, y);
                    k -= x > y;
                    j -= x <= y;
                }
            }
            // 補集合を取ると順序が逆になる。和とマスクを同時に復元できる。
            for (int p = 0; p < len; ++p) data[p] = total - data[2 * len - 1 - p];
        }
        return data;
    };
    const int mid = n / 2;
    auto a = build(0, mid), b = build(mid, n);
    int best = ceiling ? beyond : 0;
    for (int i = 0, j = (1 << (n - mid)) - 1; i < (1 << mid) && j >= 0; ) {
        const long long s = (a[i] >> shift) + (b[j] >> shift);
        if (s == goal) {
            for (int k = 0; k < n; ++k)
                if (k < mid ? (a[i] >> k) & 1 : (b[j] >> (k - mid)) & 1)
                    ++groups[id[k]].used;
            return goal;
        }
        if (s < goal) {
            if (!ceiling) best = std::max(best, int(s));
            ++i;
        } else {
            if (ceiling && s < best) best = int(s);
            --j;
        }
    }
    return best;
}

template<Query query, class T>
auto solve(const std::vector<T>& a, int limit) {
    static_assert(std::is_integral_v<T>, "subset sum requires integer weights");
    if (limit < 0) throw std::invalid_argument("subset sum: negative limit");
    if (limit == INT_MAX || a.size() > std::size_t(INT_MAX))
        throw std::length_error("subset sum: size exceeds int");

    using Weight = std::common_type_t<T, int>;
    constexpr bool restore = query == Query::Indices;
    constexpr bool list = query == Query::All;
    if constexpr (!restore) {
        if (limit < 64) {
            std::uint64_t word = 1;
            for (Weight x : a) {
                if constexpr (std::is_signed_v<T>)
                    if (x < 0) throw std::invalid_argument("subset sum: negative weight");
                if (x <= Weight(limit)) word |= word << int(x);
            }
            if constexpr (list) return BitDP::single_word(limit, word);
            if constexpr (query == Query::Exists) return bool((word >> limit) & 1);
            if constexpr (query == Query::Max)
                return limit - __builtin_clzll(word << (63 - limit));
        }
    }
    int smallest = INT_MAX, largest = 0, n = 0;
    long long sum = 0;
    // 全要素が正かつ範囲内なら、分岐のない集計だけで済む。
    if constexpr (std::is_same_v<T, int>) {
        for (int x : a) {
            sum += x;
            smallest = std::min(smallest, x);
            largest = std::max(largest, x);
        }
        if (smallest < 0) throw std::invalid_argument("subset sum: negative weight");
        if (smallest > 0 && largest <= limit) n = int(a.size());
    }
    if (!n) {
        sum = largest = 0;
        smallest = INT_MAX;
        for (Weight x : a) {
            if constexpr (std::is_signed_v<T>)
                if (x < 0) throw std::invalid_argument("subset sum: negative weight");
            if (!x || x > Weight(limit)) continue;
            ++n;
            sum += int(x);
            smallest = std::min(smallest, int(x));
            largest = std::max(largest, int(x));
        }
    }
    if constexpr (list) {
        if (smallest > limit / 2) {
            DynamicBitset out(limit + 1);
            out.set(0);
            for (Weight x : a)
                if (x <= Weight(limit)) out.set(int(x));
            return out;
        }
    } else if constexpr (query == Query::Max) {
        if (sum <= limit) return int(sum);
        if (smallest > limit / 2) return largest;
        if (largest == limit) return limit;
    } else if constexpr (query == Query::Exists) {
        if (limit == 0 || largest == limit || sum == limit) return true;
        if (sum < limit || smallest > limit / 2) return false;
    } else {
        if (limit == 0) return std::vector<int>{};
        if (largest == limit) return std::vector<int>{int(std::find(a.begin(), a.end(), T(limit)) - a.begin())};
        if (sum == limit) {
            if (n == int(a.size())) {
                std::vector<int> ans(n);
                std::iota(ans.begin(), ans.end(), 0);
                return ans;
            }
            std::vector<int> ans;
            ans.reserve(n);
            for (int i = 0; i < int(a.size()); ++i)
                if (a[i] && Weight(a[i]) <= Weight(limit)) ans.push_back(i);
            return ans;
        }
        if (sum < limit || smallest > limit / 2) return std::vector<int>{};
    }

    int g = std::gcd(smallest, largest);
    if (g != 1 && smallest != largest) {
        for (Weight x : a) {
            if (x && x <= Weight(largest)) g = std::gcd(g, int(x));
            if (g == 1) break;
        }
    }
    if constexpr (restore || query == Query::Exists) {
        if (limit % g) {
            if constexpr (restore) return std::vector<int>{};
            else return false;
        }
    }

    // 目標が総和に近いときは除く要素の和を求める。
    sum /= g;
    const int target = limit / g;
    int goal = target, cap = target;
    bool complement = false;
    if constexpr (list) {
        cap = int(std::min<long long>(cap, sum / 2));
    } else if constexpr (query == Query::Max) {
        // 除外和を D 以上にする。D 未満の値だけなら、初めて D に達する和は 2D 未満。
        if (2 * (sum - target) <= target) {
            complement = true;
            goal = int(sum - target);
            cap = 2 * goal - 1;
        }
    } else if (sum - target < target) {
        complement = true;
        cap = goal = int(sum - target);
    }

    auto value = [&](Weight x) { return x > Weight(largest) ? 0 : g == 1 ? int(x) : int(x) / g; };
    const int low = smallest / g, top = std::min(cap, largest / g);
    const int width = std::max(0, top - low + 1);
    int beyond = INT_MAX;
    std::vector<Group> groups;
    std::vector<int> freq;
    // 値域が広ければソートで圧縮。どちらの経路でも同じ値を必ずまとめる。
    if (top == 1 && smallest == largest) {
        groups.push_back({1, n});
    } else if (width <= 8LL * n) {
        freq.resize(width);
        if (n == int(a.size()) && g == 1 && top == largest) {
            for (Weight v : a) ++freq[int(v) - low];
        } else {
            for (Weight v : a) {
                int x = value(v);
                if (x > top) beyond = std::min(beyond, x);
                else if (x) ++freq[x - low];
            }
        }
        groups.reserve(std::min(n, width));
        for (int i = 0; i < width; ++i)
            if (freq[i]) groups.push_back({i + low, freq[i]});
    } else {
        std::vector<int> vals;
        vals.reserve(n);
        for (Weight v : a) {
            int x = value(v);
            if (x > top) beyond = std::min(beyond, x);
            else if (x) vals.push_back(x);
        }
        std::sort(vals.begin(), vals.end());
        groups.reserve(vals.size());
        for (int x : vals) {
            if (groups.empty() || groups.back().x != x) groups.push_back({x, 1});
            else ++groups.back().count;
        }
    }
    const int m = int(groups.size());
    auto indices = [&] {
        std::vector<int> ans;
        if (!freq.empty()) {
            for (const auto& q : groups) freq[q.x - low] = q.used;
        }
        for (int i = 0; i < int(a.size()); ++i) {
            int x = value(a[i]);
            if (!x) continue;
            bool use = false;
            if (x <= top) {
                int& rem = !freq.empty() ? freq[x - low] : std::lower_bound(groups.begin(), groups.end(),
                    x, [](const Group& q, int v) { return q.x < v; })->used;
                if (rem) --rem, use = true;
            }
            if (use != complement) ans.push_back(i);
        }
        return ans;
    };
    auto success = [&] {
        if constexpr (restore) return indices();
        else if constexpr (query == Query::Max) return target * g;
        else return true;
    };

    // 選べるのが高々 2 個なら、大きなビット列を更新するより直接調べる。
    if (m == 0 || groups.front().x > cap / 3) {
        if constexpr (list) {
            if (m <= (cap >> 6) && m <= (width >> 4) + 8) {
                BitDP dp(cap, 0, target);
                for (int i = 0; i < m; ++i) {
                    const int x = groups[i].x;
                    dp.bits.set(x);
                    for (int j = i + (groups[i].count == 1); j < m && groups[j].x <= cap - x; ++j)
                        dp.bits.set(x + groups[j].x);
                }
                return dp.finish(limit, g, sum);
            }
        } else if (query != Query::Max || !complement) {
            int best = m ? groups.back().x : 0;
            for (int i = 0, j = m - 1; i <= j; ) {
                int x = groups[i].x, y = groups[j].x;
                if (x > goal - y || (i == j && groups[i].count < 2)) {
                    --j;
                } else {
                    if (x + y == goal) {
                        ++groups[i].used;
                        ++groups[j].used;
                        return success();
                    }
                    best = std::max(best, x + y);
                    ++i;
                }
            }
            if (m && groups.back().x == goal) {
                ++groups.back().used;
                return success();
            }
            if constexpr (restore) return std::vector<int>{};
            else if constexpr (query == Query::Max) return best * g;
            else return false;
        } else if (m == 0) {
            if constexpr (query == Query::Max) return int((sum - beyond) * g);
        }
    }

    // 大きい値から埋め切れれば DP は不要。失敗した場合だけ厳密に解く。
    int cut = m, residual = goal;
    if constexpr (!list) {
        int need = goal;
        for (int i = m - 1; i >= 0 && need; --i) {
            auto& q = groups[i];
            if (q.x > need) continue;
            q.used = std::min(q.count, need / q.x);
            need -= q.used * q.x;
        }
        if (!need) return success();
        // 最小値から得た個数上限まで最大値を選んでも目標未満なら、貪欲解が最大。
        if ((query != Query::Max || !complement) &&
            1LL * (goal / groups.front().x) * groups.back().x < goal) {
            if constexpr (restore) return std::vector<int>{};
            else if constexpr (query == Query::Max) return (goal - need) * g;
            else return false;
        }
        for (auto& q : groups) q.used = 0;

        if constexpr (restore || query == Query::Exists) {
            // 単独でしか使えない値を外した結果、剰余だけで不可と分かる場合。
            if (groups.back().x > goal - groups.front().x) {
                int divisor = groups.front().x;
                for (const auto& q : groups) {
                    if (q.x > goal - groups.front().x || divisor == 1) break;
                    divisor = std::gcd(divisor, q.x);
                }
                if (goal % divisor != 0) {
                    if constexpr (restore) return std::vector<int>{};
                    else return false;
                }
            }
        }

        // 個数が少なく値域が広い場合だけ、DP の容量以内で半分全列挙する。
        if (n <= 36 && (1 << ((n + 1) / 2)) <= cap / (restore ? 24 : 128)) {
            const bool ceiling = query == Query::Max && complement;
            const int best = meet(groups, goal, ceiling, beyond);
            if constexpr (query == Query::Max) return int((ceiling ? sum - best : best) * g);
            else if constexpr (restore) return best == goal ? indices() : std::vector<int>{};
            else return best == goal;
        }

        // 大きい側を仮に選んでおく。独立な小さい側だけで残額を作れれば即終了。
        const int reserve = 4 * std::min(goal / 4, groups.front().x);
        while (cut > 0) {
            auto& q = groups[cut - 1];
            const int take = std::min(q.count, (residual - reserve) / q.x);
            if (take <= 0) break;
            --cut;
            residual -= take * q.x;
            if (take < q.count) break;
        }
    }

    // [0, covered] が隙間なく作れる間は個数をまとめて処理する。
    int first = 0, covered = 0;
    while (first < m && covered < cap && groups[first].x <= covered + 1) {
        auto& q = groups[first++];
        covered += int(std::min<long long>(cap - covered, 1LL * q.x * q.count));
    }
    if constexpr (list) {
        if (covered == cap && g == 1) {
            DynamicBitset out(limit + 1);
            out.set(0, int(std::min<long long>(sum, limit)) + 1);
            return out;
        }
    }
    BitDP dp(cap, covered, list ? target : 0);
    std::unique_ptr<int[]> parent;
    if constexpr (restore)
        if (covered < cap) parent.reset(new int[cap + 1]);

    auto recover = [&](int s) {
        if constexpr (restore) {
            // 同値の束は連続して処理する。新たに s が作れれば s-x も作れる。
            while (s > covered) {
                auto& q = groups[parent[s]];
                ++q.used;
                s -= q.x;
            }
            for (int j = first - 1; j >= 0 && s; --j) {
                auto& q = groups[j];
                q.used = std::min(q.count, s / q.x);
                s -= q.used * q.x;
            }
        }
    };
    bool done = false;
    for (int i = first; !done && i < m && covered < cap; ++i) {
        const auto& q = groups[i];
        if (dp.stride == 1 && dp.right == (cap >> 6) + 1 && (dp.left << 6) <= q.x) break;
        const int count = std::min(q.count, cap / q.x);
        for (int used = 0; used < count; ) {
            const int take = std::min(used + 1, count - used);
            dp.shift<restore>(q.x * take, i, parent.get(), groups.front().x, q.x);
            used += take;
            if constexpr (!list) {
                if (dp.bits.test(goal)) {
                    done = true;
                    break;
                }
                if (cut < m && i < cut && dp.bits.test(residual)) {
                    recover(residual);
                    if constexpr (restore) {
                        int rest = goal - residual;
                        for (int j = m - 1; j >= cut; --j) {
                            auto& r = groups[j];
                            r.used = std::min(r.count, rest / r.x);
                            rest -= r.used * r.x;
                        }
                    }
                    return success();
                }
            }
        }
    }
    if constexpr (list) {
        return dp.finish(limit, g, sum);
    } else if constexpr (query == Query::Max) {
        // 未使用ビットは find_last / find_next の範囲外に戻す。
        dp.trim();
        if (!complement) return dp.bits.find_last() * g;
        int x = dp.bits.find_next(goal - 1);
        return int((sum - (x < 0 ? beyond : x)) * g);
    } else if constexpr (restore) {
        if (!dp.bits.test(goal)) return std::vector<int>{};
        recover(goal);
        return indices();
    } else {
        return dp.bits.test(goal);
    }
}

} // namespace subset_sum_detail

// 各要素を高々 1 回使って作れる和を、0 から limit まで返す。
template<class T>
DynamicBitset subset_sum(const std::vector<T>& a, int limit) {
    return subset_sum_detail::solve<subset_sum_detail::Query::All>(a, limit);
}

template<class T>
bool subset_sum_exists(const std::vector<T>& a, int target) {
    return subset_sum_detail::solve<subset_sum_detail::Query::Exists>(a, target);
}

template<class T>
int subset_sum_max(const std::vector<T>& a, int limit) {
    return subset_sum_detail::solve<subset_sum_detail::Query::Max>(a, limit);
}

// 元の添字を昇順で返す。作れない場合と target == 0 の場合は空。
template<class T>
std::vector<int> subset_sum_indices(const std::vector<T>& a, int target) {
    return subset_sum_detail::solve<subset_sum_detail::Query::Indices>(a, target);
}

#endif // MKREEM_SUBSET_SUM_HPP
