#ifndef parallel_binary_search_HPP
#define parallel_binary_search_HPP

#include <limits>
#include <memory>
#include <numeric>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

namespace parallel_binary_search_detail {
inline void validate(int m, int q) {
    if (m < 0 || m == std::numeric_limits<int>::max() || q < 0)
        throw std::invalid_argument("parallel_binary_search: invalid update or query count");
}

template<class Apply>
inline void advance(Apply& apply, const int l, const int r) {
    if constexpr (std::is_invocable_v<Apply&, const int&>) {
        for (int i = l; i < r; ++i) apply(std::as_const(i));
    } else {
        if (l < r) apply(l, r);
    }
}

template<class Check>
inline bool test(Check& check, const int id, const int t) {
    if constexpr (std::is_invocable_v<Check&, const int&>) return bool(check(id));
    else return bool(check(id, t));
}

// 真なら左端、偽なら右端を進める。両端に同じ ID を書き、判定ごとの分岐を避ける。
template<class Check>
inline int split(Check& check, int mid, const int* ids, int* out, int first, int last) {
    int left = first, right = last;
    for (int i = first; i < last; ++i) {
        const int id = ids[i];
        const bool ok = parallel_binary_search_detail::test(check, id, mid);
        out[left] = out[right - 1] = id;
        left += ok;
        right -= !ok;
    }
    return left;
}

template<class Check>
inline void finish(Check& check, int lo, const int* ids, int* ans, int first, int last) {
    for (int i = first; i < last; ++i) {
        const int id = ids[i];
        ans[id] = lo + !parallel_binary_search_detail::test(check, id, lo);
    }
}

template<class Check>
inline std::vector<int> initial(int q, Check& check) {
    std::vector<int> ans(q);
    for (int i = 0; i < q; ++i) ans[i] = !parallel_binary_search_detail::test(check, i, 0);
    return ans;
}
} // namespace parallel_binary_search_detail

// 更新 [0,t) の後に check(id) が初めて真になる t。初期成立は 0、最後まで偽なら m+1。
// 各ラウンドで reset() して apply(i) を順に呼ぶ。apply(l,r) や check(id,t) も可。
template<class Reset, class Apply, class Check>
[[nodiscard]] std::vector<int> parallel_binary_search(int m, int q, Reset&& reset, Apply&& apply,
                                                       Check&& check) {
    namespace pbs = parallel_binary_search_detail;
    pbs::validate(m, q);
    if (!q) return {};
    if (!m) {
        reset();
        return pbs::initial(q, check);
    }
    std::vector<int> ans(q);
    // O(q) 領域。時刻ごとのバケットを作らず、判定に必要な最後の更新で止める。
    // 同じ候補区間 [lo,hi] の ID を連続させる。区間の先頭だけに次の境界を記録。
    struct Group { int lo, hi, end; };
    std::unique_ptr<Group[]> groups(new Group[q]);
    std::unique_ptr<int[]> ids(new int[q]), tmp(new int[q]);
    std::iota(ids.get(), ids.get() + q, 0);
    groups[0] = {0, m + 1, q};
    for (;;) {
        reset();
        bool pending = false;
        int t = 0;
        for (int first = 0; first < q; ) {
            const auto [lo, hi, last] = groups[first];
            if (lo < hi) {
                const int mid = lo + (hi - lo) / 2;
                pbs::advance(apply, t, mid);
                t = mid;
                if (hi == lo + 1) {
                    pbs::finish(check, lo, ids.get(), ans.data(), first, last);
                    groups[first] = {lo, lo, last};
                } else {
                    const int cut = pbs::split(check, mid, ids.get(), tmp.get(), first, last);
                    if (first < cut) {
                        groups[first] = {lo, mid, cut};
                        pending = true;
                    }
                    if (cut < last) {
                        groups[cut] = {mid + 1, hi, last};
                        if (mid + 1 == hi) {
                            for (int i = cut; i < last; ++i) ans[tmp[i]] = hi;
                        } else {
                            pending = true;
                        }
                    }
                }
            }
            first = last;
        }
        if (!pending) return ans;
        ids.swap(tmp);
    }
}

// 初期状態から開始し、正常終了時に復元する。各分割で右側を先に処理して更新を共有する。
template<class Apply, class Check, class Snapshot, class Rollback>
[[nodiscard]] std::vector<int> parallel_binary_search_rollback(int m, int q, Apply&& apply,
        Check&& check, Snapshot&& snapshot, Rollback&& rollback) {
    namespace pbs = parallel_binary_search_detail;
    pbs::validate(m, q);
    if (!q) return {};
    if (!m) return pbs::initial(q, check);
    std::vector<int> ans(q);
    std::unique_ptr<int[]> ids(new int[q]), tmp(new int[q]);
    std::iota(ids.get(), ids.get() + q, 0);
    // 右の再帰は [cut,last) しか書き換えないので、左半分の ID はそのまま使える。
    // 入り口と出口の状態は更新 [0,t) を適用済み。候補は両端を含む [lo,hi]。
    auto solve = [&](auto&& self, int lo, int hi, int t, int* src, int* dst,
                     int first, int last) -> void {
        if (lo == hi) {
            for (int i = first; i < last; ++i) ans[src[i]] = lo;
            return;
        }
        const int mid = lo + (hi - lo) / 2;
        auto token = snapshot();
        pbs::advance(apply, t, mid);
        if (hi == lo + 1) {
            pbs::finish(check, lo, src, ans.data(), first, last);
            rollback(std::move(token));
            return;
        }
        const int cut = pbs::split(check, mid, src, dst, first, last);
        if (cut < last) self(self, mid + 1, hi, mid, dst, src, cut, last);
        rollback(std::move(token));
        if (first < cut) self(self, lo, mid, t, dst, src, first, cut);
    };
    solve(solve, 0, m + 1, 0, ids.get(), tmp.get(), 0, q);
    return ans;
}

#endif // parallel_binary_search_HPP
