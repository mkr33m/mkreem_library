#include "../Algorithm/LIS.cpp"
#include "../Algorithm/LIS.hpp"
#include "../Algorithm/OnlineLIS.hpp"
#include "../Algorithm/RollbackLIS.hpp"
#include <array>
#include <climits>
#include <cstdlib>
#include <iostream>
#include <list>
#include <random>
#include <sstream>
#include <string>

namespace {
using V = std::vector<int>;
void check_at(int line, bool ok) {
    if (!ok) {
        std::cerr << "LIS regression failed at line " << line << "\n";
        std::abort();
    }
}

#define check(...) check_at(__LINE__, (__VA_ARGS__))

template<bool Strict, class Compare>
void exhaustive(const V& a, Compare cmp) {
    int n = int(a.size());
    auto fits = [&](int i, int j) { return Strict ? cmp(a[i], a[j]) : !cmp(a[j], a[i]); };
    auto inc = [&](const V& idx) {
        for (int j = 1; j < int(idx.size()); ++j)
            if (idx[j-1] >= idx[j] || !fits(idx[j-1], idx[j])) return false;
        return true;
    };
    auto mountain = [&](const V& idx) {
        int j = 1, m = int(idx.size());
        while (j < m && fits(idx[j-1], idx[j])) ++j;
        while (j < m && fits(idx[j], idx[j-1])) ++j;
        return j >= m;
    };
    auto less_values = [&](const V& x, const V& y) {
        return std::lexicographical_compare(x.begin(), x.end(), y.begin(), y.end(), cmp);
    };

    int best = -1, some = 0, every = 0, peak = 0, width = 0, optimum = 0;
    std::uint64_t count = 0;
    V earliest, lex, values, l(n), r(n), weights(n);
    for (int i = 0; i < n; ++i) weights[i] = (i * 7 + n) % 9 - 4;
    V idx, val;
    for (int mask = 0; mask < (1 << n); ++mask) {
        idx.clear();
        val.clear();
        int sum = 0;
        for (int i = 0; i < n; ++i) if ((mask >> i) & 1) {
            idx.push_back(i);
            val.push_back(a[i]);
            sum += weights[i];
        }
        int m = int(idx.size());
        if (mountain(idx)) peak = std::max(peak, m);
        bool anti = true;
        for (int j = 1; j < m; ++j) if (fits(idx[j-1], idx[j])) anti = false;
        if (anti) width = std::max(width, m);
        if (!inc(idx)) continue;
        optimum = std::max(optimum, sum);
        if (m) {
            l[idx.back()] = std::max(l[idx.back()], m);
            r[idx.front()] = std::max(r[idx.front()], m);
        }
        if (m < best) continue;
        if (m > best) {
            best = m;
            some = 0;
            every = mask;
            count = 0;
            earliest = lex = idx;
            values = val;
        }
        ++count;
        some |= mask;
        every &= mask;
        earliest = std::min(earliest, idx);
        if (less_values(val, values) || (val == values && idx < lex)) {
            lex = idx;
            values = val;
        }
    }

    check(lis_length<Strict>(a, cmp) == best);
    check(lis_length<Strict>(a.begin(), a.end(), cmp) == best);
    check(lis_count<Strict>(a, cmp) == count);
    check(lis_ending_lengths<Strict>(a, cmp) == l);
    check(lis_starting_lengths<Strict>(a, cmp) == r);
    auto indices = lis_indices<Strict>(a, cmp);
    check(int(indices.size()) == best && inc(indices));
    check(lis_values<Strict>(a, cmp) == values);
    check(lis_lexicographic_values<Strict>(a, cmp) == values);
    check(lis_lexicographic_indices<Strict>(a, cmp) == lex);
    check(lis_earliest_indices<Strict>(a, cmp) == earliest);
    auto m = lis_membership<Strict>(a, cmp);
    check(m.possible == lis_possible<Strict>(a, cmp));
    check(m.essential == lis_essential<Strict>(a, cmp));
    for (int i = 0; i < n; ++i) {
        check(m.possible[i] == bool((some >> i) & 1));
        check(m.essential[i] == bool((every >> i) & 1));
    }
    auto w = weighted_lis<Strict>(a, weights, cmp);
    check(w.weight == optimum && inc(w.indices));
    int sum = 0;
    for (int i : w.indices) sum += weights[i];
    check(sum == optimum);
    auto b = bitonic_indices<Strict>(a, cmp);
    check(bitonic_length<Strict>(a, cmp) == peak && int(b.size()) == peak);
    check(std::is_sorted(b.begin(), b.end()) && std::adjacent_find(b.begin(), b.end()) == b.end());
    check(mountain(b));
    V used(n);
    auto groups = lis_partition<Strict>(a, cmp);
    check(int(groups.size()) == width);
    for (auto& g : groups) {
        check(inc(g));
        for (int i : g) check(!used[i]++);
    }
    check(std::count(used.begin(), used.end(), 1) == n);
}

using Points = std::vector<std::pair<int, int>>;
template<bool X, bool Y>
void points(const Points& a) {
    auto ok = [](auto p, auto q) {
        return (X ? p.first < q.first : p.first <= q.first) &&
               (Y ? p.second < q.second : p.second <= q.second);
    };
    Points b = a;
    std::sort(b.begin(), b.end());
    int n = int(b.size()), best = 0;
    V dp(n, 1);
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < i; ++j) if (ok(b[j], b[i])) dp[i] = std::max(dp[i], dp[j] + 1);
        best = std::max(best, dp[i]);
    }
    auto idx = lis_2d_indices<X, Y>(a);
    check(int(idx.size()) == best && lis_2d_length<X, Y>(a) == best);
    V seen(n);
    for (int i : idx) check(!seen[i]++);
    for (int i = 1; i < best; ++i) check(ok(a[idx[i-1]], a[idx[i]]));
}

template<bool Strict, class T, class Compare>
void compare(const std::vector<T>& a, Compare cmp) {
    std::vector<T> tails;
    V expected;
    OnlineLIS<T, Strict, Compare> online(cmp);
    RollbackLIS<T, Strict, Compare> history(cmp);
    online.reserve(int(a.size()));
    history.reserve(int(a.size()));
    for (auto x : a) {
        auto it = Strict ? std::lower_bound(tails.begin(), tails.end(), x, cmp)
                         : std::upper_bound(tails.begin(), tails.end(), x, cmp);
        int k = int(it - tails.begin()) + 1;
        if (it == tails.end()) tails.push_back(x);
        else *it = x;
        expected.push_back(k);
        check(online.push(x) == k && history.push(x) == k);
    }
    check(lis_ending_lengths<Strict>(a, cmp) == expected);
    check(lis_length<Strict>(a, cmp) == int(tails.size()));
    check(online.tails() == tails && history.tails() == tails);
    check(online.size() == int(a.size()) && history.size() == online.size());
    history.rollback(0);
    online.clear();
    check(online.empty() && history.empty() && history.length() == 0);
}

struct Mod {
    int x;
    explicit Mod(int v) : x(v % 7) {}
    void operator+=(Mod y) { x = (x + y.x) % 7; }
};

template<class Exception, class F>
void fails(F f) {
    try { f(); } catch (const Exception&) { return; }
    check(false);
}

// 最初の 64 個だけ見て値域を推測したとき、後から反対側の端点が来る場合。
template<class T>
void domain_edges() {
    const T lo = std::numeric_limits<T>::lowest(), hi = std::numeric_limits<T>::max();
    std::vector<T> a(65), b(65);
    for (int delta = 1; delta <= 65; ++delta) {
        for (int i = 0; i < 64; ++i) {
            a[i] = i % 2 ? hi : T(hi - delta);
            b[i] = i % 2 ? lo : T(lo + delta);
        }
        a.back() = lo;
        b.back() = hi;
        check(lis_length(a) == 2 && lis_length(b, std::greater<>()) == 2);
    }
}

void edge_cases() {
    domain_edges<signed char>();
    domain_edges<unsigned char>();
    domain_edges<short>();
    domain_edges<unsigned short>();
    domain_edges<int>();
    domain_edges<unsigned>();
    domain_edges<long long>();
    domain_edges<unsigned long long>();
    V a{3, 1, 2, 2, 5};
    check(LIS(a) == 3 && LIS<int, false>(a) == 4);
    check(lis_length(std::string("abcabc")) == 3);
    check(lis_length<false>(std::array<int, 4>{4, 3, 3, 1}, std::greater<>()) == 4);
    check(lis_length(std::vector<bool>{true, false, true}) == 2);
    int raw[]{5, 4, 6, 7};
    check(lis_length(raw) == 3 && lis_length(raw + 1, raw + 3) == 2);
    std::list<int> list(a.begin(), a.end());
    check(lis_length(list) == 3 && lis_ending_lengths(list) == lis_ending_lengths(a));
    check(lis_indices(a.begin()+1, a.end()) == V({0, 2, 3}));
    check(lis_starting_lengths(list.begin(), list.end()) == lis_starting_lengths(a));
    check(lis_values(list.begin(), list.end()) == V({1, 2, 5}));
    std::istringstream input("3 1 2 2 5");
    check(lis_length<false>(std::istream_iterator<int>(input), std::istream_iterator<int>()) == 4);
    struct Key { int x; explicit Key(int x) : x(x) {} };
    auto cmp = [](const Key& a, const Key& b) { return a.x < b.x; };
    std::vector<Key> keys{Key(3), Key(1), Key(1), Key(4)};
    check(lis_length(keys, cmp) == 2 && lis_count(keys, cmp) == 3);
    check(lis_lexicographic_indices(keys, cmp) == V({1, 3}));
    RollbackLIS<Key, true, decltype(cmp)> r(cmp);
    r.push(keys[0]);
    r.push(keys[1]);
    r.pop();
    check(r.tails().back().x == 3);
    r.clear();
    check(r.empty());
    check(lis_2d_length(Points{{1, 2}, {0, 3}}, std::greater<>()) == 2);

    V pairs;
    for (int i = 0; i < 64; ++i) {
        pairs.push_back(i);
        pairs.push_back(i);
    }
    fails<std::overflow_error>([&] { lis_count(pairs); });
    check(lis_count<true, Mod>(pairs).x == 2);
    for (int i = -100; i < 0; ++i) pairs.push_back(i);
    check(lis_count(pairs) == 1);
    check(weighted_lis(V{1, 2}, V{INT_MAX, INT_MAX}).weight == 2LL * INT_MAX);
    check(weighted_lis(V{1}, V{-3}).indices.empty());
    fails<std::invalid_argument>([] { weighted_lis(V{0}, V{}); });
    fails<std::overflow_error>([] { weighted_lis(V{0, 1}, std::vector<long long>{LLONG_MAX, 1}); });
}

template<bool Strict>
void rollback(std::mt19937& rng) {
    RollbackLIS<int, Strict> r;
    V a;
    for (int i = 0; i < 15000; ++i) {
        if (a.empty() || rng() % 5 < 4) {
            int x = int(rng() % 23);
            r.push(x);
            a.push_back(x);
        } else if (rng() & 1) {
            int mark = int(rng() % (r.snapshot() + 1));
            r.rollback(mark);
            a.resize(mark);
        } else {
            a.pop_back();
            r.pop();
        }
        OnlineLIS<int, Strict> fresh;
        fresh.append(a.begin(), a.end());
        check(r.tails() == fresh.tails() && r.size() == int(a.size()));
        check(r.length() == lis_length<Strict>(a));
    }
}
} // namespace

int main() {
    edge_cases();
    for (int n = 0, lim = 1; n <= 8; ++n, lim *= 3) {
        for (int code = 0; code < lim; ++code) {
            V a(n);
            int mask = code;
            for (int& x : a) {
                x = mask % 3 - 1;
                mask /= 3;
            }
            exhaustive<true>(a, std::less<>());
            exhaustive<false>(a, std::less<>());
            if (n <= 6) {
                exhaustive<true>(a, std::greater<>());
                exhaustive<false>(a, std::greater<>());
            }
        }
    }
    std::mt19937 rng(12345);
    rollback<true>(rng);
    rollback<false>(rng);
    for (int t = 0; t < 1000; ++t) {
        Points a(rng() % 30);
        for (auto& p : a) p = {rng() % 7, rng() % 6};
        points<true, true>(a);
        points<true, false>(a);
        points<false, true>(a);
        points<false, false>(a);
    }
    for (int t = 0; t < 900; ++t) {
        V a(rng() % 1025);
        for (int& x : a) x = t % 2 ? int(rng()) : int(rng() % (1 + t % 83));
        if (a.size() > 100 && t % 3 == 0) {
            a[a.size() - 2] = INT_MIN;
            a.back() = INT_MAX;
        }
        compare<true>(a, std::less<>());
        compare<false>(a, std::less<>());
        compare<true>(a, std::greater<>());
        compare<false>(a, std::greater<>());
    }
    for (int n : {63, 64, 65, 127, 128, 511, 512, 513, 1023, 1024, 1025, 500000}) {
        V a(n);
        std::iota(a.begin(), a.end(), 0);
        compare<true>(a, std::less<>());
        std::reverse(a.begin(), a.end());
        compare<true>(a, std::less<>());
        std::shuffle(a.begin(), a.end(), rng);
        compare<true>(a, std::less<>());
        std::vector<unsigned long long> b(n);
        for (auto& x : b) x = ULLONG_MAX - rng() % 64;
        compare<true>(b, std::greater<>());
        compare<true>(b, std::less<>());
        if (n > 64) b.back() = 0;
        compare<false>(b, std::less<>());
        compare<true>(b, std::greater<>());
        std::vector<signed char> c(n);
        for (auto& x : c) x = static_cast<signed char>(-128 + int(rng() % 64));
        compare<true>(c, std::less<>());
        compare<true>(c, std::greater<>());
    }
    std::cout << "LIS tests passed\n";
}
