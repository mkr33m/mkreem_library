#ifndef MKREEM_SEQUENCE_DP_HPP
#define MKREEM_SEQUENCE_DP_HPP

#include <algorithm>
#include <cassert>
#include <cstdint>
#include <map>
#include <type_traits>
#include <utility>
#include <vector>
#include "sequence_view.hpp"

namespace mkreem_sequence_detail {
using Word = std::uint64_t;

template<class S>
struct Slice {
    const S& a;
    int l, r;
    int size() const { return r - l; }
    decltype(auto) operator[](int i) const { return a[l + i]; }
    Slice prefix(int i) const { return {a, l, l + i}; }
    Slice suffix(int i) const { return {a, l + i, r}; }
    template<bool Reverse>
    decltype(auto) at(int i) const { return a[Reverse ? r - i - 1 : l + i]; }
};

template<class A, class B, class F>
auto orient(const A& a, const B& b, F f) {
    const Slice<A> x{a, 0, length(a)};
    const Slice<B> y{b, 0, length(b)};
    if (x.size() >= y.size()) return f(x, y, false);
    return f(y, x, true);
}

// 復元時は前向き・後ろ向きの計算と左右の再帰で同じ領域を使う。
struct Workspace {
    std::vector<Word> state, masks;
    std::vector<int> next, profiles;
};

// 短い列の各記号の出現位置をビット列にする。
// 整数列では異なる記号数が大きくても、低頻度の記号を連結リストで持ち O(m) 語に抑える。
template<bool Reverse, class A, class B, class F>
void match_rows(Slice<A> a, Slice<B> b, int words, Workspace& work, F consume) {
    using Key = std::common_type_t<Element<A>, Element<B>>;
    static_assert(std::is_integral_v<Key> && sizeof(Key) <= 8,
                  "expected string or sequence of integers up to 64 bits");
    const int m = b.size();
    auto get = [&](int i) { return Key(b.template at<Reverse>(i)); };
    auto query = [&](int i) { return Key(a.template at<Reverse>(i)); };
    Key lo = get(0), hi = lo;
    if constexpr (sizeof(Key) != 1) {
        for (int i = 1; i < m; ++i) {
            lo = std::min(lo, get(i));
            hi = std::max(hi, get(i));
        }
    }
    if constexpr (sizeof(Key) == 1) lo = 0;
    if (sizeof(Key) == 1 || Word(hi) - Word(lo) < 256) {
        if (words == 1) {
            Word masks[256]{};
            for (int i = 0; i < m; ++i) masks[Word(get(i)) & 255] |= Word(1) << i;
            const Word zero = 0;
            for (int i = 0; i < a.size(); ++i) {
                const Word k = Word(query(i));
                consume(sizeof(Key) == 1 || k - Word(lo) < 256 ? &masks[k & 255] : &zero);
            }
            return;
        }
        std::size_t offset[256]{}, used = words;
        for (int j = 0; j < m; ++j) {
            auto& start = offset[Word(get(j)) & 255];
            if (!start) {
                start = used;
                used += words;
            }
        }
        auto& masks = work.masks;
        masks.assign(used, 0);
        for (int j = 0; j < m; ++j) {
            masks[offset[Word(get(j)) & 255] + j / 64] |= Word(1) << (j % 64);
        }
        for (int i = 0; i < a.size(); ++i) {
            const Word k = Word(query(i));
            const auto start = sizeof(Key) == 1 || k - Word(lo) < 256 ? offset[k & 255] : 0;
            consume(masks.data() + start);
        }
        return;
    }
    struct Row {
        int head = -1, count = 0;
        std::size_t start = 0;
    };
    std::map<Key, Row> index;
    auto& next = work.next;
    next.resize(m);
    std::size_t used = words;
    for (int j = 0; j < m; ++j) {
        Row& row = index[get(j)];
        next[j] = row.head;
        row.head = j;
        if (++row.count == words) {
            row.start = used;
            used += words;
        }
    }
    auto& masks = work.masks;
    masks.assign(used, 0);
    auto write = [&](const Row& row) {
        for (int j = row.head; j >= 0; j = next[j]) {
            masks[row.start + j / 64] |= Word(1) << (j % 64);
        }
    };
    for (const auto& entry : index) if (entry.second.start) write(entry.second);
    for (int i = 0; i < a.size(); ++i) {
        const auto it = index.find(query(i));
        if (it == index.end()) {
            consume(masks.data());
        } else {
            const Row& row = it->second;
            if (!row.start) write(row);
            consume(masks.data() + row.start);
            if (!row.start) {
                for (int j = row.head; j >= 0; j = next[j]) masks[j / 64] = 0;
            }
        }
    }
}

// DP 最終行の横方向の差分を格納する。編集距離は +1/-1、LCS は増加しない位置を 1 にする。
template<bool Edit, bool Reverse, bool Single, class A, class B>
int score_words(Slice<A> a, Slice<B> b, Workspace& work, int* profile) {
    const int m = b.size(), words = Single ? 1 : (m - 1) / 64 + 1;
    Word local[2]{};
    Word* pos = local;
    if constexpr (!Single) {
        work.state.assign(std::size_t(words) * (Edit ? 2 : 1), 0);
        pos = work.state.data();
    }
    Word* neg = pos + words;
    std::fill_n(pos, words, ~Word(0));
    match_rows<Reverse>(a, b, words, work, [&](const Word* match) {
        Word carry = 0;
        [[maybe_unused]] Word plus = 1, minus = 0;
        for (int j = 0; j < words; ++j) {
            const Word p = pos[j], eq = match[j];
            const Word sum = p + (p & eq) + carry;
            // 桁上がりの式 (a & b) | ((a | b) & ~sum) に a=p, b=p&eq を代入。
            carry = (p & (eq | ~sum)) >> 63;
            if constexpr (Edit) {
                // Myers 法。加算と左右の差分のシフトはそれぞれ独立に桁を渡す。
                const Word x = eq | neg[j], y = (sum ^ p) | eq;
                const Word ph = neg[j] | ~(y | p), mh = p & y;
                const Word h = (ph << 1) | plus, l = (mh << 1) | minus;
                plus = ph >> 63;
                minus = mh >> 63;
                pos[j] = l | ~(x | h);
                neg[j] = h & x;
            } else {
                pos[j] = sum | (p & ~eq);
            }
        }
    });
    int ans = Edit ? a.size() : 0;
    if (profile) {
        profile[0] = ans;
        for (int i = 0; i < m; ++i) {
            const int p = (pos[i / 64] >> (i % 64)) & 1;
            if constexpr (Edit) ans += p - int((neg[i / 64] >> (i % 64)) & 1);
            else ans += 1 - p;
            profile[i + 1] = ans;
        }
    } else {
        for (int j = 0; j < words; ++j) {
            const Word valid = j + 1 == words ? ~Word(0) >> ((64 - m % 64) % 64) : ~Word(0);
            if constexpr (Edit) {
                ans += __builtin_popcountll(pos[j] & valid) - __builtin_popcountll(neg[j] & valid);
            } else {
                ans += __builtin_popcountll(~pos[j] & valid);
            }
        }
    }
    return ans;
}

template<bool Edit, bool Reverse = false, class A, class B>
int score(Slice<A> a, Slice<B> b, Workspace& work, int* profile) {
    assert(b.size() > 0);
    // 1 語なら状態をローカルに置き、語間の桁上がりをコンパイル時に除く。
    if (b.size() <= 64) return score_words<Edit, Reverse, true>(a, b, work, profile);
    return score_words<Edit, Reverse, false>(a, b, work, profile);
}

template<bool Edit, bool Reverse = false, class A, class B>
int score(Slice<A> a, Slice<B> b, int* profile = nullptr) {
    Workspace work;
    return score<Edit, Reverse>(a, b, work, profile);
}

// 上限が小さいときは編集回数ごとに各対角線で最も先に到達できる位置だけを更新。
template<class A, class B>
int bounded(Slice<A> a, Slice<B> b, int k) {
    const int n = a.size(), m = b.size();
    assert(n - m <= k && k < n);
    if (k > std::max(32, m / 32)) {
        return std::min(k + 1, score<true>(a, b));
    }
    // 共通接頭辞は除去済み。端の外へ進んだ仮想的な経路では一致を延ばさない。
    std::vector<long long> buf(2 * k + 3, -1);
    auto* far = buf.data() + k + 1;
    far[0] = 0;
    for (int d = 1; d <= k; ++d) {
        long long left = -1;
        for (int t = -d; t <= d; ++t) {
            long long x = std::max(std::max(left, far[t]) + 1, far[t + 1]);
            left = far[t];
            while (x < n && x - t < m && a[int(x)] == b[int(x - t)]) ++x;
            far[t] = x;
            if (t == n - m && x >= n) return d;
        }
    }
    return k + 1;
}

template<bool Edit, class A, class B>
int distance(Slice<A> a, Slice<B> b, int k = -1) {
    const int m = b.size();
    if constexpr (Edit) {
        if (k >= 0 && a.size() - m > k) return k + 1;
    }
    while (a.l < a.r && b.l < b.r && a[0] == b[0]) {
        ++a.l;
        ++b.l;
    }
    while (a.l < a.r && b.l < b.r && a.a[a.r - 1] == b.a[b.r - 1]) {
        --a.r;
        --b.r;
    }
    if constexpr (Edit) {
        if (k >= 0 && k < a.size()) return bounded(a, b, k);
        return b.size() ? score<true>(a, b) : a.size();
    } else {
        return m - b.size() + (b.size() ? score<false>(a, b) : 0);
    }
}

// Hirschberg 法。各再帰に DP の行を残さず、短い列の長さに比例する作業領域で復元。
template<bool Edit, class A, class B, class F>
void trace(Slice<A> a, Slice<B> b, F& emit, Workspace& work) {
    while (a.l < a.r && b.l < b.r && a[0] == b[0]) {
        emit(a.l++, b.l++);
    }
    const int end = a.r;
    while (a.l < a.r && b.l < b.r && a.a[a.r - 1] == b.a[b.r - 1]) {
        --a.r;
        --b.r;
    }
    const int n = a.size(), m = b.size();
    if (n <= 1 || m <= 1) {
        int p = -1, q = -1;
        if (n && m) {
            for (int i = 0; i < n && p < 0; ++i) {
                for (int j = 0; j < m; ++j) if (a[i] == b[j]) {
                    p = a.l + i;
                    q = b.l + j;
                    break;
                }
            }
            if (Edit && p < 0) {
                p = a.l;
                q = b.l;
            }
        }
        if constexpr (Edit) {
            while (a.l < p) emit(a.l++, -1);
            while (b.l < q) emit(-1, b.l++);
        }
        if (p >= 0) emit(p, q);
        if constexpr (Edit) {
            if (p >= 0) { ++a.l; ++b.l; }
            while (a.l < a.r) emit(a.l++, -1);
            while (b.l < b.r) emit(-1, b.l++);
        }
    } else {
        const int mid = n / 2;
        // 最初の分割で最大幅が決まる。分割位置を選んだ後は両方の行を上書きできる。
        if (work.profiles.empty()) work.profiles.resize(2 * std::size_t(m + 1));
        int* f = work.profiles.data();
        int* g = f + (m + 1);
        score<Edit>(a.prefix(mid), b, work, f);
        score<Edit, true>(a.suffix(mid), b, work, g);
        auto value = [&](int j) { return static_cast<long long>(f[j]) + g[m - j]; };
        int cut = 0;
        for (int j = 1; j <= m; ++j) {
            if (Edit ? value(j) < value(cut) : value(j) > value(cut)) cut = j;
        }
        trace<Edit>(a.prefix(mid), b.prefix(cut), emit, work);
        trace<Edit>(a.suffix(mid), b.suffix(cut), emit, work);
    }
    for (int i = 0; i < end - a.r; ++i) emit(a.r + i, b.r + i);
}

template<bool Edit, class A, class B, class F>
void trace(Slice<A> a, Slice<B> b, F& emit) {
    Workspace work;
    trace<Edit>(a, b, emit, work);
}
} // namespace mkreem_sequence_detail

#endif // MKREEM_SEQUENCE_DP_HPP
