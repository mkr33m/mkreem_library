#include <algorithm>
#include <cstdlib>
#include <limits>
#include <numeric>
#include <random>
#include <string>
#include <vector>
#include "../DataStructure/Segtree.hpp"

#include <cstdio>
#define check(ok) do { if (!(ok)) { std::fprintf(stderr, "failed at %d\n", __LINE__); std::abort(); } } while (false)
long long sum(long long a, long long b) { return a + b; }
long long zero() { return 0; }
bool at_most_ten(long long x) { return x <= 10; }
std::string concat(const std::string& a, const std::string& b) { return a + b; }
std::string empty_string() { return {}; }
bool both(bool a, bool b) { return a && b; }
bool yes() { return true; }

int calls;
long long counted_sum(long long a, long long b) { ++calls; return a + b; }
long long counted_max(long long a, long long b) { ++calls; return std::max(a, b); }

struct NoDefault {
    int x;
    explicit NoDefault(int x) : x(x) {}
};
NoDefault nd_op(const NoDefault& a, const NoDefault& b) { return NoDefault(a.x + b.x); }
NoDefault nd_e() { return NoDefault(0); }

struct Affine { unsigned a, b; };
constexpr unsigned mod = 998244353;
Affine compose(Affine x, Affine y) {
    return {unsigned(static_cast<unsigned long long>(x.a) * y.a % mod),
            unsigned((static_cast<unsigned long long>(x.b) * y.a + y.b) % mod)};
}
Affine identity() { return {1, 0}; }
bool equal(Affine x, Affine y) { return x.a == y.a && x.b == y.b; }

// 各高さで、最後の実要素が左の子・右の子になる場合を両方試す。
void check_boundaries() {
    for (int power = 1; power <= (1 << 17); power *= 2) {
        for (int n : {power - 1, power, power + 1}) {
            Segtree<long long, sum, zero> s(n);
            Segtree<long long, sum, zero> ones(std::vector<long long>(n, 1));
            if (!n) continue;
            s.set(n - 1, 5);
            s.add(n - 1, 2);
            s.set(0, 1);
            check(s.all_prod() == (n == 1 ? 1 : 8));
            for (int i = 0; i <= n; ++i) {
                check(ones.prod(0, i) == i && ones.prod(i, n) == n - i);
                check(s.prod(i, n) == (i == 0 ? s.all_prod() : i == n ? 0 : 7));
                check(ones.max_right<at_most_ten>(i) == std::min(n, i + 10));
                check(ones.min_left<at_most_ten>(i) == std::max(0, i - 10));
            }
        }
    }
    // 末尾のパディングを含む部分木なら、実データが非 2 冪長でも 1 ノードで済む。
    Segtree<long long, counted_sum, zero> s(std::vector<long long>(13, 1));
    calls = 0;
    check(s.prod(8, 13) == 5 && calls == 0);
    check(s.prod(7, 13) == 6 && calls == 1);

    // 2 段上の最大値が変わらなくても、それより下の更新は残る。
    Segtree<long long, counted_max, zero> m(129);
    m.set(3, 10);
    calls = 0;
    m.set(0, 4);
    check(calls == 2 && m.get(0) == 4 && m.prod(0, 2) == 4 && m.all_prod() == 10);
    m.set(3, 1);
    check(m.all_prod() == 4);
    m.add(128, 8);
    check(m.all_prod() == 8);
}

int main() {
    check_boundaries();
    Segtree<long long, sum, zero> empty;
    check(empty.empty() && empty.size() == 0 && empty.prod(0, 0) == 0 && empty.all_prod() == 0);
    check(empty.max_right<at_most_ten>(0) == 0 && empty.min_left<at_most_ten>(0) == 0);
    bool rejected = false;
    try { Segtree<long long, sum, zero> invalid(-1); } catch (const std::length_error&) { rejected = true; }
    check(rejected);
    rejected = false;
    try { Segtree<long long, sum, zero> invalid(std::numeric_limits<int>::max()); }
    catch (const std::length_error&) { rejected = true; }
    check(rejected);
    Segtree<bool, both, yes> bits(std::vector<bool>{true, false, true});
    check(!bits.all_prod() && bits.prod(2, 3));
    bits.set(1, true);
    bits.add(0, false);
    check(!bits.all_prod() && bits.prod(1, 3));
    Segtree<NoDefault, nd_op, nd_e> nd(std::vector<NoDefault>{NoDefault(1), NoDefault(2), NoDefault(3)});
    nd.set(1, NoDefault(5));
    check(nd.prod(0, 2).x == 6 && nd.all_prod().x == 9);
    std::mt19937 rng(81723);
    for (int n = 0; n <= 130; ++n) {
        std::vector<long long> a(n);
        std::vector<std::string> b(n);
        std::vector<Affine> c(n);
        for (auto& x : c) x = {unsigned(rng() % mod), unsigned(rng() % mod)};
        for (int i = 0; i < n; ++i) { a[i] = rng() % 10; b[i] = std::string(1, char('a' + rng() % 26)); }
        calls = 0;
        Segtree<long long, counted_sum, zero> count(a);
        check(calls == std::max(0, n - 1));
        calls = 0;
        count.all_prod();
        check(calls == 0);
        for (int l = 0; l <= n; ++l) for (int r = l; r <= n; ++r) {
            calls = 0;
            check(count.prod(l, r) == std::accumulate(a.begin() + l, a.begin() + r, 0LL));
            int nodes = 0, L = l, R = r;
            while (L < R) { if (L & 1) { ++nodes; ++L; } if (R & 1) { ++nodes; --R; } L >>= 1; R >>= 1; }
            check(calls <= std::max(0, nodes - 1));
        }
        Segtree<long long, sum, zero> s(a);
        Segtree<std::string, concat, empty_string> t(b);
        Segtree<Affine, compose, identity> affine(c);
        const auto& cs = s;
        const auto& ct = t;
        for (int q = 0; q < 300; ++q) {
            if (n && q % 3 == 0) {
                int i = rng() % n;
                long long x = rng() % 10;
                std::string ch(1, char('a' + rng() % 26));
                if (q % 2) { a[i] = x; b[i] = ch; s.set(i, x); t.set(i, ch); }
                else { a[i] += x; b[i] += ch; s.add(i, x); t.add(i, ch); }
                Affine f{unsigned(rng() % mod), unsigned(rng() % mod)};
                if (q % 2) { c[i] = f; affine.set(i, f); }
                else { c[i] = compose(c[i], f); affine.add(i, f); }
                check(equal(affine.get(i), c[i]));
                check(cs.get(i) == a[i] && ct.get(i) == b[i]);
            }
            int l = rng() % (n + 1), r = rng() % (n + 1);
            if (l > r) std::swap(l, r);
            long long total = 0;
            std::string word, all;
            for (int i = l; i < r; ++i) { total += a[i]; word += b[i]; }
            for (const auto& x : b) all += x;
            check(cs.prod(l, r) == total && ct.prod(l, r) == word);
            Affine composed = identity();
            for (int i = l; i < r; ++i) composed = compose(composed, c[i]);
            check(equal(affine.prod(l, r), composed));
            check(cs.all_prod() == std::accumulate(a.begin(), a.end(), 0LL) && ct.all_prod() == all);
            long long limit = rng() % 150;
            auto pred = [&](long long x) { return x <= limit; };
            int rr = l, ll = r;
            for (total = 0; rr < n && total + a[rr] <= limit; ++rr) total += a[rr];
            for (total = 0; ll > 0 && total + a[ll - 1] <= limit; --ll) total += a[ll - 1];
            check(cs.max_right(l, pred) == rr && cs.min_left(r, pred) == ll);
            // 長さだけでなく文字列の順序も判定する非可換モノイドの探索。
            auto prefix = [&](const std::string& x) { return word.compare(0, x.size(), x) == 0; };
            auto suffix = [&](const std::string& x) { return x.size() <= word.size() && word.compare(word.size() - x.size(), x.size(), x) == 0; };
            check(ct.max_right(l, prefix) == r && ct.min_left(r, suffix) == l);
        }
    }
}
