#include "String/MP.hpp"

#include <algorithm>
#include <cassert>
#include <climits>
#include <random>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

using namespace std;

namespace {

template<class S>
S part(const S& s, int l, int r) {
    return S(s.begin() + l, s.begin() + r);
}

template<class S>
S concat(S a, const S& b) {
    a.insert(a.end(), b.begin(), b.end());
    return a;
}

template<class S>
bool same(const S& a, int i, const S& b, int j, int len) {
    return equal(a.begin() + i, a.begin() + i + len, b.begin() + j);
}

template<class S>
vector<int> naive_overlaps(const S& a, const S& b) {
    vector<int> lengths;
    for (int k = 1; k <= (int)min(a.size(), b.size()); ++k) {
        if (same(a, (int)a.size() - k, b, 0, k)) lengths.push_back(k);
    }
    return lengths;
}

template<class S>
S naive_merge(const S& a, const S& b) {
    auto v = naive_overlaps(a, b);
    return concat(a, part(b, v.empty() ? 0 : v.back(), (int)b.size()));
}

template<class S>
void check_prefixes(const S& s) {
    const int n = (int)s.size();
    KMP mp(s);
    vector<int> fail(n + 1, -1), z(n), counts(n + 1);
    vector<int> disjoint(n + 1), disjoint_count(n + 1);
    vector<pair<int, int>> frequencies;
    counts[0] = n + 1;
    for (int i = 0; i < n; ++i) {
        while (i + z[i] < n && s[z[i]] == s[i + z[i]]) ++z[i];
        for (int k = 1; k <= z[i]; ++k) ++counts[k];
    }
    for (int i = 0; i <= n; ++i) {
        vector<int> borders, periods;
        for (int k = 1; k < i; ++k) {
            if (!same(s, 0, s, i - k, k)) continue;
            borders.push_back(k);
            if (i == n) frequencies.emplace_back(k, counts[k]);
            if (2 * k <= i) {
                disjoint[i] = k;
                ++disjoint_count[i];
            }
        }
        const int longest = borders.empty() ? 0 : borders.back();
        const int shortest = borders.empty() ? 0 : borders.front();
        if (i) fail[i] = longest;
        assert(mp.borders(i) == borders);
        assert(mp.longest_border(i) == longest);
        assert(mp.shortest_border(i) == shortest);
        assert(mp.border_count(i) == (int)borders.size());

        int root = i, extra = i;
        for (int p = 1; p <= i; ++p) {
            bool ok = true;
            for (int j = p; j < i; ++j) {
                if (s[j] != s[j % p]) ok = false;
            }
            if (!ok) continue;
            periods.push_back(p);
            if (i % p == 0) root = min(root, p);
            extra = min(extra, max(2, (i + p - 1) / p) * p - i);
        }
        assert(mp.periods(i) == periods);
        assert(mp.min_period(i) == (i ? periods.front() : 0));
        assert(mp.primitive_root_length(i) == root);
        assert(mp.primitive_root(i) == part(s, 0, root));
        assert(mp.repeat_count(i) == (i ? i / root : 0));
        assert(mp.is_primitive(i) == (i && root == i));
        assert(mp.min_append_for_repetition(i) == extra);
        if (i == n) {
            assert(mp.borders() == borders);
            assert(mp.longest_border() == longest);
            assert(mp.shortest_border() == shortest);
            assert(mp.border_count() == (int)borders.size());
            assert(mp.periods() == periods);
            assert(mp.min_period() == (i ? periods.front() : 0));
            assert(mp.primitive_root_length() == root);
            assert(mp.primitive_root() == part(s, 0, root));
            assert(mp.repeat_count() == (i ? i / root : 0));
            assert(mp.is_primitive() == (i && root == i));
            assert(mp.min_append_for_repetition() == extra);
        }
    }
    assert(MP(s) == fail);
    assert(mp.fail() == fail && mp.pattern() == s);
    assert(prefix_function(s) == vector<int>(fail.begin() + 1, fail.end()));
    assert(mp_to_z(fail) == z);
    assert(z_to_mp(z) == fail);
    assert(mp.non_overlapping_border_lengths() == disjoint);
    assert(mp.non_overlapping_border_counts() == disjoint_count);
    assert(mp.prefix_counts() == counts);
    assert(mp.border_counts() == frequencies);
    for (int k = 1; k <= n + 2; ++k) {
        int best_border = 0, best_prefix = 0;
        for (auto [len, cnt] : frequencies) {
            if (cnt >= k) best_border = len;
        }
        for (int j = 1; j <= n; ++j) {
            if (counts[j] >= k) best_prefix = j;
        }
        assert(mp.longest_border_at_least(k) == best_border);
        assert(mp.longest_repeated_prefix(k) == best_prefix);
    }
}

template<class S>
void check_palindromes(const S& s) {
    int n = (int)s.size();
    S rev(s.rbegin(), s.rend());
    vector<int> pref, suff;
    for (int k = 1; k <= n; ++k) {
        if (same(s, 0, rev, n - k, k)) pref.push_back(k);
        if (same(s, n - k, rev, 0, k)) suff.push_back(k);
    }
    int a = pref.empty() ? 0 : pref.back();
    int b = suff.empty() ? 0 : suff.back();
    assert(palindromic_prefixes(s) == pref);
    assert(palindromic_suffixes(s) == suff);
    assert(longest_palindromic_prefix(s) == a);
    assert(longest_palindromic_suffix(s) == b);
    assert(min_prepend_palindrome(s) == n - a);
    assert(min_append_palindrome(s) == n - b);
    assert(shortest_palindrome_prepend(s) == concat(part(rev, 0, n - a), s));
    assert(shortest_palindrome_append(s) == concat(s, part(rev, b, n)));

    vector<S> rotations;
    for (int i = 0; i < max(n, 1); ++i) {
        auto r = concat(part(s, i, n), part(s, 0, i));
        if (find(rotations.begin(), rotations.end(), r) == rotations.end()) rotations.push_back(r);
    }
    assert(count_distinct_rotations(s) == (int)rotations.size());
}

template<class S>
void check_pair(const S& p, const S& t) {
    const int m = (int)p.size(), n = (int)t.size();
    KMP mp(p);
    if ((n + m) % 2) mp.prepare_search();
    vector<int> counts(m + 1), first(m + 1, -1), last(m + 1, -1);
    vector<int> lengths(n + 1), matches, disjoint, cyclic, rotations;
    for (int i = 0; i <= n; ++i) {
        for (int k = 0; k <= min(m, n - i); ++k) {
            if (!same(p, 0, t, i, k)) break;
            ++counts[k];
            if (first[k] == -1) first[k] = i;
            last[k] = i;
            lengths[i + k] = max(lengths[i + k], k);
            if (k == m) {
                matches.push_back(i);
                if (disjoint.empty() || disjoint.back() + m <= i) disjoint.push_back(i);
            }
        }
    }
    for (int i = 0; i < max(1, n); ++i) {
        bool ok = n || !m;
        for (int k = 0; ok && k < m; ++k) ok = t[(i + k) % n] == p[k];
        if (ok) cyclic.push_back(i);
        if (n == m && concat(part(t, i, n), part(t, 0, i)) == p) rotations.push_back(i);
    }
    assert(mp.prefix_counts(t) == counts);
    assert(mp.prefix_first_positions(t) == first);
    assert(mp.prefix_last_positions(t) == last);
    assert(mp.match_lengths(t) == lengths);
    assert(mp.find_all(t) == matches);
    assert(mp.find_first(t) == first[m]);
    assert(mp.find_last(t) == last[m]);
    assert(mp.contains(t) == !matches.empty());
    assert(mp.count(t) == (int)matches.size());
    assert(mp.find_non_overlapping(t) == disjoint);
    assert(mp.count_non_overlapping(t) == (int)disjoint.size());
    assert(mp.find_in_cyclic(t) == cyclic);
    assert(rotation_offsets(t, p) == rotations);
    assert(rotation_offset(t, p) == (rotations.empty() ? -1 : rotations.front()));
    assert(is_rotation(t, p) == !rotations.empty());
    vector<int> reported;
    mp.for_each_match(t, [&](int pos) { reported.push_back(pos); });
    assert(reported == matches);

    auto state = mp.matcher();
    assert(state.count() == (m == 0) && state.matched_length() == 0);
    for (int i = 0; i < n; ++i) {
        bool hit = state.push_back(t[i]);
        assert(hit == (lengths[i + 1] == m));
        assert(state.matched_length() == lengths[i + 1]);
    }
    assert(state.count() == counts[m]);
    state.reset();
    assert(state.count() == (m == 0) && state.matched_length() == 0);
    int split_at = n / 2;
    int left = state.feed(part(t, 0, split_at));
    assert(state.matched_length() == lengths[split_at]);
    int right = state.feed(part(t, split_at, n));
    assert(state.count() == counts[m] && state.matched_length() == lengths.back());
    int expected_left = (int)count(lengths.begin() + 1, lengths.begin() + split_at + 1, m);
    assert(left == expected_left);
    assert(left + right + (m == 0) == (int)matches.size());
    mp.prepare_search();
    assert(mp.find_all(t) == matches);
    assert(mp.match_lengths(t) == lengths);
    assert(mp.prefix_counts(t) == counts);

    auto lens = naive_overlaps(t, p);
    assert(overlaps(t, p) == lens);
    assert(overlap(t, p) == lengths.back());
    S merged = naive_merge(t, p), tmp = t;
    assert(merge_overlap(t, p) == merged);
    append_overlap(tmp, p);
    assert(tmp == merged);
    assert(merge_overlaps(vector<S>{t, p, t}) == naive_merge(merged, t));
    if (!m) return;

    S erased;
    for (auto c : t) {
        erased.push_back(c);
        int j = (int)erased.size() - m;
        if (j >= 0 && same(erased, j, p, 0, m)) erased.resize(j);
    }
    assert(mp.erase_all(t) == erased);
    vector<S> pieces;
    int pos = 0;
    S replacement = part(p, 0, 1), replaced;
    for (int i : disjoint) {
        pieces.push_back(part(t, pos, i));
        replaced = concat(concat(replaced, pieces.back()), replacement);
        pos = i + m;
    }
    pieces.push_back(part(t, pos, n));
    replaced = concat(replaced, pieces.back());
    assert(mp.split(t) == pieces);
    assert(mp.replace_all(t, replacement) == replaced);
    S removed;
    for (const auto& piece : pieces) removed = concat(removed, piece);
    assert(mp.replace_all(t, S{}) == removed);
}

// 0 バイト・負数・極値を含む列でも区切り文字や座標圧縮が要らないことを確認する。
vector<long long> as_integers(const string& s) {
    static constexpr long long alphabet[] = {LLONG_MIN, LLONG_MAX, -1, 0, 1LL << 50};
    vector<long long> v;
    for (unsigned char c : s) v.push_back(alphabet[c % 5]);
    return v;
}

void stress() {
    const int n = 200000;
    string s(n, 'a');
    KMP mp(s);
    auto cnt = mp.prefix_counts();
    auto len = mp.non_overlapping_border_lengths();
    auto num = mp.non_overlapping_border_counts();
    for (int i = 0; i <= n; ++i) {
        assert(cnt[i] == n - i + 1);
        assert(len[i] == i / 2);
        assert(num[i] == i / 2);
    }
    assert(mp.longest_border_at_least(3) == n - 2);
    assert(mp_to_z(MP(s))[1] == n - 1);
    assert(z_to_mp(mp_to_z(MP(s))) == MP(s));
    assert(KMP(s + 'b').find_first(s + s + 'b') == n);
    assert(KMP(string("ab")).erase_all(s + string(n, 'b')).empty());
    assert(KMP(string("abc")).erase_all(string("aabcbc")).empty());
}

void check_reuse() {
    KMP mp("aaaaa");
    mp.reserve(100);
    mp.prepare_search();
    assert(mp.shortest_border() == 1 && mp.border_count() == 4);
    assert(mp.prefix_counts()[1] == 5);
    assert(mp.min_append_for_repetition() == 0);
    mp.build(string_view("ababa"));
    assert(mp.shortest_border() == 1 && mp.border_count() == 2);
    assert(mp.prefix_counts()[1] == 3);
    assert(mp.min_append_for_repetition() == 1);
    assert(mp.count("abababa") == 2);
    auto state = KMP("aba").matcher();
    int a = state.feed("ab"), b = state.feed("aba");
    assert(a == 0 && b == 2 && state.matched_length() == 3);
    mp.build("");
    assert(mp.empty() && mp.size() == 0 && mp[0] == -1);
    int errors = 0;
    try { mp.split("ab"); } catch (const invalid_argument&) { ++errors; }
    try { mp.replace_all("ab", "a"); } catch (const invalid_argument&) { ++errors; }
    try { mp.erase_all("ab"); } catch (const invalid_argument&) { ++errors; }
    assert(errors == 3);
}

} // namespace

int main() {
    assert((MP("ababa") == vector<int>{-1, 0, 0, 1, 2, 3}));
    assert(merge_overlaps(vector<string>{}).empty());
    const int numbers[] = {2, 0, 2, 0, 2};
    const int key[] = {2, 0, 2};
    assert(MP(numbers) == MP("ababa"));
    assert((KMP(key).find_all(numbers) == vector<int>{0, 2}));
    assert(shortest_palindrome_append(numbers) == vector<int>({2, 0, 2, 0, 2}));
    // 8 バイトの候補検査の境界と、部分一致から短い状態へ戻る場合。
    for (int len = 7; len <= 17; ++len) {
        string p(len, 'x');
        p.back() = 'y';
        check_pair(p, string(27, 'x') + 'y' + p);
        check_pair(p, string(80, 'z') + p);
        check_pair(p, string(47, 'z') + p.substr(1));
        check_pair(p, string(80, 'z'));
        check_pair(p, p);
        check_pair(p, p.substr(1));
        check_pair(string(len, 'a'), string(60, 'a'));
    }
    // 最小周期 7 を延ばすと 6 文字だが、周期 10 を選ぶと 5 文字で済む。
    check_prefixes(string("aabaabaaabaabaa"));
    check_reuse();
    vector<string> binary;
    for (int len = 0; len <= 8; ++len) {
        for (int mask = 0; mask < (1 << len); ++mask) {
            string s;
            for (int i = 0; i < len; ++i) s += char('a' + ((mask >> i) & 1));
            check_prefixes(s);
            check_palindromes(s);
            binary.push_back(s);
        }
    }
    for (const auto& p : binary) {
        if (p.size() > 6) continue;
        for (const auto& t : binary) check_pair(p, t);
    }
    mt19937 rng(20261223);
    for (int trial = 0; trial < 2000; ++trial) {
        const int sigma = 1 + rng() % 5;
        string p(rng() % 35, 0), t(rng() % 75, 0);
        for (char& x : p) x = char(rng() % sigma);
        for (char& x : t) x = char(rng() % sigma);
        check_prefixes(p);
        check_palindromes(p);
        check_pair(p, t);
        auto a = as_integers(p), b = as_integers(t);
        check_prefixes(a);
        check_palindromes(a);
        check_pair(a, b);
    }
    stress();
}
