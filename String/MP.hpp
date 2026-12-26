#ifndef KMP_HPP
#define KMP_HPP

#include <algorithm>
#include <cassert>
#include <climits>
#include <cstring>
#include <iterator>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

namespace mp_detail {
template<class T, std::size_t N>
struct ArrayView {
    using value_type = T;
    const T* data;
    const T* begin() const { return data; }
    const T* end() const { return data + N; }
    std::size_t size() const { return N; }
    const T& operator[](std::size_t i) const { return data[i]; }
};

template<class S>
decltype(auto) view(const S& s) {
    if constexpr (std::is_array_v<S> && std::is_same_v<std::remove_extent_t<S>, char>) {
        const auto end = std::find(s, s + std::extent_v<S>, '\0');
        return std::string_view(s, end - s);
    } else if constexpr (std::is_convertible_v<const S&, std::string_view>) return std::string_view(s);
    else if constexpr (std::is_array_v<S>) return ArrayView<std::remove_extent_t<S>, std::extent_v<S>>{s};
    else return (s);
}

template<class S>
using Element = typename std::decay_t<decltype(view(std::declval<const S&>()))>::value_type;

template<class S>
using Result = std::conditional_t<std::is_convertible_v<const S&, std::string_view>,
                                  std::string, std::vector<Element<S>>>;

template<class S>
int length(const S& s) {
    if (s.size() >= INT_MAX) throw std::length_error("MP: sequence too long");
    return int(s.size());
}

template<class S>
Result<S> copy(const S& s) {
    const auto& a = view(s);
    return Result<S>(a.begin(), a.end());
}

// j は完全一致の直後なら呼び出し側で戻しておく。0 では失敗表を読まない。
template<class S, class X>
inline int advance(const S& p, const int* fail, int j, const X& x) {
    while (true) {
        if (p[j] == x) return j + 1;
        if (!j) return 0;
        j = fail[j];
        if (j < 0) return 0;
    }
}

template<class S>
void build(const S& p, std::vector<int>& f) {
    const int n = length(p);
    f.resize(n + 1);
    f[0] = -1;
    if (!n) return;
    f[1] = 0;
    int j = 0;
    for (int i = 1; i < n; ++i) {
        if (p[i] == p[j]) {
            ++j;
        } else {
            while (j) {
                j = f[j];
                if (p[i] == p[j]) {
                    ++j;
                    break;
                }
            }
        }
        f[i + 1] = j;
    }
}

inline std::vector<int> chain(const std::vector<int>& f, int j) {
    std::vector<int> result;
    for (; j > 0; j = f[j]) result.push_back(j);
    std::reverse(result.begin(), result.end());
    return result;
}
} // namespace mp_detail

// f[i] は長さ i の接頭辞の最長の真の border 長。従来通り f[0] = -1。
template<class S>
std::vector<int> MP(const S& s) {
    std::vector<int> f;
    mp_detail::build(mp_detail::view(s), f);
    return f;
}

template<class S>
std::vector<int> prefix_function(const S& s) {
    auto f = MP(s);
    f.erase(f.begin());
    return f;
}

// 有効な MP 表と Z 配列の変換。z[0] = n。各右端を初めて覆う区間を使う。
inline std::vector<int> z_to_mp(const std::vector<int>& z) {
    const int n = mp_detail::length(z);
    std::vector<int> f(n + 1);
    f[0] = -1;
    for (int i = 1; i < n; ++i) {
        if (z[i] < 0 || z[i] > n - i) throw std::invalid_argument("Z length");
        for (int k = z[i]; k && !f[i + k]; --k) f[i + k] = k;
    }
    return f;
}

namespace mp_detail {
inline void seed_z(const std::vector<int>& f, std::vector<int>& z) {
    const int n = int(z.size());
    for (int i = 1; i <= n; ++i) {
        const int len = f[i];
        if (unsigned(len) >= unsigned(i)) throw std::invalid_argument("MP length");
        const int start = i - len;
        // 短い一致では分岐を抑え、長い一致は同じ開始位置への書き込みをまとめる。
        // start >= 1 なので、後続の一致した値も必ず [0, i + 1) に入る。
        if (len >= 8) {
            while (i < n && f[i + 1] == i + 1 - start) ++i;
        }
        // len == 0 なら z[i] はまだ未使用。末尾の z[n] だけは書けない。
        if (start < n) z[start] = i - start;
    }
}

inline void propagate_z(std::vector<int>& z) {
    const int n = int(z.size());
    for (int i = 1; i < n;) {
        const int len = z[i];
        if (len <= 1) {
            ++i;
            continue;
        }
        const int l = i, r = i + len;
        // 伝播だけでは右端は伸びない。右端を越える一致から次の区間を始める。
        for (++i; i < r; ++i) {
            if (z[i] > r - i) break;
            z[i] = std::max(z[i], std::min(z[i - l], r - i));
        }
    }
}
} // namespace mp_detail

inline std::vector<int> mp_to_z(const std::vector<int>& f) {
    if (f.empty() || f[0] != -1 || f.size() > INT_MAX) throw std::invalid_argument("MP table");
    const int n = int(f.size()) - 1;
    std::vector<int> z(n);
    if (!n) return z;
    z[0] = n;
    mp_detail::seed_z(f, z);
    mp_detail::propagate_z(z);
    return z;
}

template<class T = char>
class KMP {
public:
    using Sequence = std::conditional_t<std::is_same_v<T, char>, std::string, std::vector<T>>;

private:
    Sequence p;
    std::vector<int> f;
    mutable std::vector<int> depth, shortest, fast, occurrences;

    int extent(int i) const {
        if (i == -1) return size();
        assert(0 <= i && i <= size());
        return i;
    }
    void require_pattern() const {
        if (empty()) throw std::invalid_argument("KMP: empty delimiter");
    }
    const std::vector<int>& counts() const {
        if (occurrences.empty()) {
            occurrences.assign(size() + 1, 1);
            for (int i = size(); i; --i) occurrences[f[i]] += occurrences[i];
        }
        return occurrences;
    }
    // 一致時には飛ばせない border があるため、通常の f は変更しない。
    const int* links() const { return fast.empty() ? f.data() : fast.data(); }

    template<bool Disjoint, class S, class F>
    void scan(const S& text, F emit) const {
        const auto& a = mp_detail::view(text);
        const int n = mp_detail::length(a), m = size();
        if (!m) {
            for (int i = 0; i <= n; ++i) if (!emit(i)) break;
            return;
        }
        if (m > n) return;
        const int* link = links();
        int j = 0;
        for (int i = 0; i < n; ++i) {
            if constexpr (std::is_same_v<T, char> &&
                          std::is_same_v<std::decay_t<decltype(a)>, std::string_view>) {
                // 部分一致がないときは先頭 8 バイトが等しい候補まで読み飛ばす。
                if (!j && m >= 8) {
                    while (i <= n - m && std::memcmp(a.data() + i, p.data(), 8)) ++i;
                    if (i > n - m) return;
                    i += 7;
                    j = 7;
                }
            }
            j = mp_detail::advance(p, link, j, a[i]);
            if (j == m) {
                if (!emit(i + 1 - m)) return;
                j = Disjoint ? 0 : f[m];
            }
        }
    }

    // 各終端で最長の一致だけを登録し、長さの降順で短い接頭辞に伝播する。
    enum class Stat { Count, First, Last };
    template<Stat mode, class S>
    std::vector<int> aggregate(const S& text) const {
        const auto& a = mp_detail::view(text);
        const int n = mp_detail::length(a), m = size();
        std::vector<int> ans(m + 1, mode == Stat::Count ? 0 : -1);
        auto add = [&](int j, int x) {
            if constexpr (mode == Stat::Count) ans[j] += x;
            else if constexpr (mode == Stat::Last) ans[j] = std::max(ans[j], x);
            else if (x >= 0 && (ans[j] < 0 || x < ans[j])) ans[j] = x;
        };
        add(0, mode == Stat::Count ? 1 : 0);
        int j = 0;
        for (int i = 0; i < n; ++i) {
            j = step(j, a[i]);
            add(j, mode == Stat::Count ? 1 : i + 1);
        }
        for (int i = m; i; --i) {
            add(f[i], ans[i]);
            if constexpr (mode != Stat::Count) if (ans[i] >= 0) ans[i] -= i;
        }
        return ans;
    }

public:
    KMP() : f(1, -1) {}
    explicit KMP(Sequence pattern) : p(std::move(pattern)), f(MP(p)) {}
    template<class S, std::enable_if_t<!std::is_same_v<std::decay_t<S>, KMP>, int> = 0>
    explicit KMP(const S& pattern) : KMP() { build(pattern); }

    template<class S>
    void build(const S& pattern) {
        const auto& a = mp_detail::view(pattern);
        mp_detail::length(a);
        p.assign(a.begin(), a.end());
        mp_detail::build(p, f);
        depth.clear();
        shortest.clear();
        occurrences.clear();
        fast.clear();
    }
    void reserve(int n) {
        if (n < 0 || n == INT_MAX) throw std::length_error("KMP: reserve");
        p.reserve(n);
        f.reserve(n + 1);
    }
    int size() const { return int(p.size()); }
    bool empty() const { return p.empty(); }
    const Sequence& pattern() const { return p; }
    const std::vector<int>& fail() const { return f; }
    int operator[](int i) const { return f[i]; }

    int longest_border(int i = -1) const { return std::max(0, f[extent(i)]); }
    int shortest_border(int i = -1) const {
        if (shortest.empty()) {
            shortest.resize(size() + 1);
            for (int k = 1; k <= size(); ++k) shortest[k] = f[k] ? shortest[f[k]] : k;
        }
        return shortest[longest_border(i)];
    }
    int border_count(int i = -1) const {
        if (depth.empty()) {
            depth.resize(size() + 1);
            for (int k = 1; k <= size(); ++k) depth[k] = depth[f[k]] + 1;
        }
        return depth[longest_border(i)];
    }
    std::vector<int> borders(int i = -1) const {
        return mp_detail::chain(f, longest_border(i));
    }
    int min_period(int i = -1) const {
        i = extent(i);
        return i ? i - f[i] : 0;
    }
    std::vector<int> periods(int i = -1) const {
        i = extent(i);
        std::vector<int> result;
        for (int j = f[i]; j >= 0; j = f[j]) result.push_back(i - j);
        return result;
    }
    int primitive_root_length(int i = -1) const {
        i = extent(i);
        const int d = min_period(i);
        return d && i % d == 0 ? d : i;
    }
    Sequence primitive_root(int i = -1) const {
        return Sequence(p.begin(), p.begin() + primitive_root_length(i));
    }
    int repeat_count(int i = -1) const {
        i = extent(i);
        return i ? i / primitive_root_length(i) : 0;
    }
    bool is_primitive(int i = -1) const { return repeat_count(i) == 1; }
    int min_append_for_repetition(int i = -1) const {
        i = extent(i);
        const int d = min_period(i);
        if (d == i) return i;
        const int extra = (d - i % d) % d;
        // q <= i-d の周期 q は d の倍数。その他は 2q 以上必要なので、
        // 2d < i < 3d のときだけ第 2 周期による 2 反復が改善し得る。
        if (i / d == 2 && extra) return std::min(extra, i - 2 * f[f[i]]);
        return extra;
    }

    std::vector<int> prefix_counts() const { return counts(); }
    template<class S> std::vector<int> prefix_counts(const S& text) const {
        return aggregate<Stat::Count>(text);
    }
    template<class S> std::vector<int> prefix_first_positions(const S& text) const {
        return aggregate<Stat::First>(text);
    }
    template<class S> std::vector<int> prefix_last_positions(const S& text) const {
        return aggregate<Stat::Last>(text);
    }
    std::vector<std::pair<int, int>> border_counts() const {
        std::vector<std::pair<int, int>> result;
        for (int i = longest_border(); i; i = f[i]) result.emplace_back(i, counts()[i]);
        std::reverse(result.begin(), result.end());
        return result;
    }
    int longest_border_at_least(int k) const {
        for (int i = longest_border(); i; i = f[i]) if (counts()[i] >= k) return i;
        return 0;
    }
    int longest_repeated_prefix(int k) const {
        const auto& a = counts();
        return int(std::partition_point(a.begin() + 1, a.end(), [k](int x) { return x >= k; })
                   - a.begin()) - 1;
    }

    std::vector<int> non_overlapping_border_lengths() const {
        std::vector<int> res(size() + 1);
        // 長さ i で有効な k から末尾を除くと、長さ i-1 でも k-1 が有効。
        int j = 0;
        for (int i = 2; i <= size(); ++i) {
            j = mp_detail::advance(p, f.data(), j, p[i - 1]);
            while (j > i / 2) j = f[j];
            res[i] = j;
        }
        return res;
    }
    std::vector<int> non_overlapping_border_counts() const {
        auto res = non_overlapping_border_lengths();
        border_count();
        for (int& x : res) x = depth[x];
        return res;
    }

    // 不一致が確定した文字と同じ比較を繰り返す遷移を省く。通常の検索でも任意。
    void prepare_search() const {
        if (!fast.empty()) return;
        fast.resize(size() + 1);
        fast[0] = -1;
        for (int i = 1; i < size(); ++i)
            fast[i] = p[i] == p[f[i]] ? fast[f[i]] : f[i];
        fast[size()] = f[size()];
    }
    template<class X>
    int step(int j, const X& x) const {
        assert(0 <= j && j <= size());
        if (empty()) return 0;
        return mp_detail::advance(p, links(), j == size() ? f[j] : j, x);
    }
    template<class S>
    std::vector<int> match_lengths(const S& text) const {
        const auto& a = mp_detail::view(text);
        const int n = mp_detail::length(a);
        std::vector<int> res(n + 1);
        for (int i = 0; i < n; ++i) res[i + 1] = step(res[i], a[i]);
        return res;
    }

    template<class S, class F>
    void for_each_match(const S& text, F&& emit) const {
        scan<false>(text, [&](int i) { emit(i); return true; });
    }
    template<class S> int find_first(const S& text) const {
        int pos = -1;
        scan<false>(text, [&](int i) { pos = i; return false; });
        return pos;
    }
    template<class S> int find_last(const S& text) const {
        int pos = -1;
        for_each_match(text, [&](int i) { pos = i; });
        return pos;
    }
    template<class S> bool contains(const S& text) const { return find_first(text) >= 0; }
    template<class S> int count(const S& text) const {
        int total = 0;
        for_each_match(text, [&](int) { ++total; });
        return total;
    }
    template<class S> int count_non_overlapping(const S& text) const {
        int total = 0;
        scan<true>(text, [&](int) { ++total; return true; });
        return total;
    }
    template<class S> std::vector<int> find_all(const S& text) const {
        std::vector<int> result;
        for_each_match(text, [&](int i) { result.push_back(i); });
        return result;
    }
    template<class S> std::vector<int> find_non_overlapping(const S& text) const {
        std::vector<int> result;
        scan<true>(text, [&](int i) { result.push_back(i); return true; });
        return result;
    }
    template<class S> std::vector<int> find_in_cyclic(const S& text) const {
        const auto& a = mp_detail::view(text);
        const int n = mp_detail::length(a), m = size();
        std::vector<int> result;
        if (!m) {
            for (int i = 0; i < std::max(1, n); ++i) result.push_back(i);
        } else if (n) {
            int j = 0, i = 0;
            for (long long k = 1LL - m; k < n; ++k) {
                j = step(j, a[i]);
                if (j == m) result.push_back(int(k));
                if (++i == n) i = 0;
            }
        }
        return result;
    }

    template<class S> auto split(const S& text) const {
        require_pattern();
        const auto& a = mp_detail::view(text);
        std::vector<mp_detail::Result<S>> result;
        int pos = 0;
        scan<true>(a, [&](int i) {
            result.emplace_back(a.begin() + pos, a.begin() + i);
            pos = i + size();
            return true;
        });
        result.emplace_back(a.begin() + pos, a.end());
        return result;
    }
    template<class S, class R> auto replace_all(const S& text, const R& replacement) const {
        require_pattern();
        const auto& a = mp_detail::view(text);
        const auto& b = mp_detail::view(replacement);
        mp_detail::Result<S> result;
        int pos = 0;
        scan<true>(a, [&](int i) {
            result.insert(result.end(), a.begin() + pos, a.begin() + i);
            result.insert(result.end(), b.begin(), b.end());
            pos = i + size();
            return true;
        });
        result.insert(result.end(), a.begin() + pos, a.end());
        return result;
    }

    // 左端の一致を順に削除。残った各文字の直後の状態を積んで連鎖に備える。
    template<class S> auto erase_all(const S& text) const {
        require_pattern();
        const auto& a = mp_detail::view(text);
        const int n = mp_detail::length(a), m = size();
        if (m > n) return mp_detail::copy(text);
        mp_detail::Result<S> result;
        result.reserve(n);
        std::vector<int> states;
        states.reserve(n + 1);
        states.push_back(0);
        const int* link = links();
        for (const auto& x : a) {
            const int j = mp_detail::advance(p, link, states.back(), x);
            if (j == m) {
                // 一致の最後の文字は積まない。
                result.erase(result.end() - (m - 1), result.end());
                states.resize(states.size() - (m - 1));
            } else {
                result.push_back(x);
                states.push_back(j);
            }
        }
        return result;
    }

    class Matcher {
        // 左辺値では表を借り、KMP("...").matcher() ではパターンも所有する。
        std::shared_ptr<const KMP> owner;
        const KMP* mp;
        int j = 0;
        long long total;
    public:
        explicit Matcher(const KMP& k) : mp(&k), total(k.empty()) {}
        explicit Matcher(KMP&& k) : owner(std::make_shared<KMP>(std::move(k))),
                                     mp(owner.get()), total(mp->empty()) {}
        int matched_length() const { return j; }
        long long count() const { return total; }
        void reset() { j = 0; total = mp->empty(); }
        template<class X> bool push_back(const X& x) {
            j = mp->step(j, x);
            const bool hit = j == mp->size();
            total += hit;
            return hit;
        }
        template<class S> int feed(const S& text) {
            const auto& a = mp_detail::view(text);
            mp_detail::length(a);
            const long long before = total;
            for (const auto& x : a) push_back(x);
            return int(total - before);
        }
    };
    Matcher matcher() const & { return Matcher(*this); }
    Matcher matcher() && { return Matcher(std::move(*this)); }
    Matcher matcher() const && { return Matcher(KMP(*this)); }
};

template<class S>
KMP(const S&) -> KMP<mp_detail::Element<S>>;

namespace mp_detail {
// a の必要な末尾だけを b に対して照合する。区切り記号は使わない。
template<class A, class B>
int suffix_match(const A& a, const B& b, const std::vector<int>& f) {
    const int n = length(a), m = length(b);
    int j = 0;
    for (int i = std::max(0, n - m); i < n; ++i) j = advance(b, f.data(), j, a[i]);
    return j;
}

template<class S>
struct Reverse {
    const S& s;
    std::size_t size() const { return s.size(); }
    decltype(auto) operator[](int i) const { return s[s.size() - 1 - i]; }
};

template<bool Suffix, bool Enumerate, class S>
auto palindromes(const S& s) {
    const auto& a = view(s);
    const Reverse<std::decay_t<decltype(a)>> rev{a};
    std::vector<int> f;
    int j;
    if constexpr (Suffix) {
        build(rev, f);
        j = suffix_match(a, rev, f);
    } else {
        build(a, f);
        j = suffix_match(rev, a, f);
    }
    if constexpr (Enumerate) return chain(f, j);
    else return j;
}
} // namespace mp_detail

template<class A, class B>
int overlap(const A& a, const B& b) {
    const auto& pattern = mp_detail::view(b);
    return mp_detail::suffix_match(mp_detail::view(a), pattern, MP(pattern));
}
template<class A, class B>
std::vector<int> overlaps(const A& a, const B& b) {
    const auto& pattern = mp_detail::view(b);
    const auto f = MP(pattern);
    return mp_detail::chain(f, mp_detail::suffix_match(mp_detail::view(a), pattern, f));
}

template<class A, class B>
void append_overlap(A& a, const B& b) {
    const auto& t = mp_detail::view(b);
    const int k = overlap(a, t);
    if (k < int(t.size())) a.insert(a.end(), t.begin() + k, t.end());
}
template<class A, class B>
auto merge_overlap(const A& a, const B& b) {
    auto result = mp_detail::copy(a);
    append_overlap(result, b);
    return result;
}
template<class V>
auto merge_overlaps(const V& words) {
    mp_detail::Result<typename V::value_type> result;
    std::vector<int> f;
    for (const auto& s : words) {
        const auto& t = mp_detail::view(s);
        mp_detail::build(t, f);
        const int k = mp_detail::suffix_match(result, t, f);
        if (k < int(t.size())) result.insert(result.end(), t.begin() + k, t.end());
    }
    return result;
}

template<class S> int longest_palindromic_prefix(const S& s) {
    return mp_detail::palindromes<false, false>(s);
}
template<class S> int longest_palindromic_suffix(const S& s) {
    return mp_detail::palindromes<true, false>(s);
}
template<class S> std::vector<int> palindromic_prefixes(const S& s) {
    return mp_detail::palindromes<false, true>(s);
}
template<class S> std::vector<int> palindromic_suffixes(const S& s) {
    return mp_detail::palindromes<true, true>(s);
}
template<class S> int min_append_palindrome(const S& s) {
    const auto& a = mp_detail::view(s);
    return mp_detail::length(a) - longest_palindromic_suffix(a);
}
template<class S> int min_prepend_palindrome(const S& s) {
    const auto& a = mp_detail::view(s);
    return mp_detail::length(a) - longest_palindromic_prefix(a);
}
template<class S> auto shortest_palindrome_append(const S& s) {
    const auto& a = mp_detail::view(s);
    const int k = min_append_palindrome(a);
    mp_detail::Result<S> result;
    result.reserve(a.size() + k);
    result.insert(result.end(), a.begin(), a.end());
    for (int i = k; i; --i) result.push_back(a[i - 1]);
    return result;
}
template<class S> auto shortest_palindrome_prepend(const S& s) {
    const auto& a = mp_detail::view(s);
    const int k = min_prepend_palindrome(a);
    mp_detail::Result<S> result;
    result.reserve(a.size() + k);
    for (int i = 0; i < k; ++i) result.push_back(a[a.size() - 1 - i]);
    result.insert(result.end(), a.begin(), a.end());
    return result;
}

// a を左に回して b と一致させる。空列では 0 回転だけを考える。
template<class A, class B>
int rotation_offset(const A& a, const B& b) {
    const auto& x = mp_detail::view(a);
    const auto& y = mp_detail::view(b);
    if (x.size() != y.size()) return -1;
    const int n = mp_detail::length(x);
    if (!n) return 0;
    const auto f = MP(y);
    int j = 0;
    for (int i = 0; i < n; ++i) j = mp_detail::advance(y, f.data(), j, x[i]);
    if (j == n) return 0;
    for (int i = 0; i < n - 1; ++i) {
        j = mp_detail::advance(y, f.data(), j, x[i]);
        if (j == n) return i + 1;
    }
    return -1;
}
template<class A, class B>
bool is_rotation(const A& a, const B& b) { return rotation_offset(a, b) >= 0; }
template<class A, class B>
std::vector<int> rotation_offsets(const A& a, const B& b) {
    if (mp_detail::view(a).size() != mp_detail::view(b).size()) return {};
    return KMP(b).find_in_cyclic(a);
}
template<class S>
int count_distinct_rotations(const S& s) {
    const auto f = MP(s);
    const int n = int(f.size()) - 1;
    if (!n) return 1;
    const int d = n - f[n];
    return n % d == 0 ? d : n;
}

#endif // KMP_HPP
