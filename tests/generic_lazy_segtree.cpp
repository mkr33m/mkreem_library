#include "../DataStructure/LazySegtree.hpp"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <numeric>
#include <random>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#define CHECK(expr) do { if (!(expr)) { std::fprintf(stderr, "line %d: %s\n", __LINE__, #expr); std::abort(); } } while (false)

std::mt19937 rng(20261228);
int pick(int n) { return int(rng() % n); }

using I = long long;
struct Affine {
    I a, b;
    Affine(I a, I b) : a(a), b(b) {}
    bool operator==(const Affine& f) const { return a == f.a && b == f.b; }
};
Affine identity() { return {1, 0}; }
I sum(I a, I b) { return a + b; }
I zero() { return 0; }
I act(const Affine& f, I x, int len) {
    CHECK(len > 0);
    return f.a * x + f.b * len;
}
Affine compose(const Affine& f, const Affine& g) {
    return {f.a * g.a, f.a * g.b + f.b};
}
bool at_most_ten(I x) { return x <= 10; }
using Seg = LazySegtree<I, sum, zero, Affine, act, compose>;

void boundaries() {
    Seg empty;
    CHECK(empty.empty() && empty.all_prod() == 0 && empty.to_vector().empty());
    for (int n : {-1, (1 << 30) + 1}) {
        try {
            Seg bad(n);
            CHECK(false);
        } catch (const std::length_error&) {}
    }

    for (int p = 1; p <= 65536; p *= 2) {
        for (int n : {p - 1, p, p + 1}) {
            Seg seg(n, 3);
            seg.apply(0, n, {0, 2});
            seg.apply(0, n, {2, 1});
            CHECK(seg.all_prod() == 5LL * n);
            for (int i = 0; i <= n; ++i) {
                CHECK(seg.max_right<at_most_ten>(i) == std::min(i + 2, n));
                CHECK(seg.min_left<at_most_ten>(i) == std::max(0, i - 2));
                CHECK(seg.prod(0, i) == 5LL * i && seg.prod(i, n) == 5LL * (n - i));
            }
        }
    }
}

// 子、親、根の順で未伝播の作用を重ね、書き戻しなしですべての部分積を読む。
void const_queries() {
    constexpr int n = 13;
    LazySegtree<I, sum, zero, Affine, act, compose, identity> seg(n, 2);
    const auto& view = seg;
    std::vector<I> a(n, 2);
    auto apply = [&](int l, int r, Affine f) {
        seg.apply(l, r, f);
        for (int i = l; i < r; ++i) a[i] = f.a * a[i] + f.b;
    };
    auto check = [&] {
        CHECK(view.all_prod() == std::accumulate(a.begin(), a.end(), 0LL));
        for (int i = 0; i < n; ++i) {
            CHECK(view.get(i) == a[i]);
            for (int j = i; j <= n; ++j)
                CHECK(view.prod(i, j) == std::accumulate(a.begin() + i, a.begin() + j, 0LL));
        }
    };
    apply(2, 4, {0, 5});
    apply(0, 8, {1, 3});
    apply(8, n, {2, 1});
    apply(0, n, {-1, 9});
    apply(1, n, identity());
    check();
    apply(0, n, {-1, 9}); // 根の作用を打ち消す
    check();
    seg.apply(n - 1, identity());
    CHECK(seg.to_vector() == a);
}

void affine_sum() {
    using Action = LazyAction<I, sum, zero, Affine, act, compose, identity>;
    for (int n : {0, 1, 2, 3, 5, 7, 8, 9, 15, 16, 17, 31, 32, 33, 63, 64, 65, 101, 257}) {
        std::vector<I> a(n);
        for (I& x : a) x = pick(20);
        LazySegtreeFor<Action> seg(a);
        CHECK(seg.size() == n && seg.empty() == (n == 0));
        for (int step = 0; step < 1800; ++step) {
            int l = pick(n + 1), r = pick(n + 1);
            if (l > r) std::swap(l, r);
            if (step % 5 == 0) l = 0;
            if (step % 7 == 0) r = n;
            int t = pick(10);
            if (t <= 3) {
                Affine f{pick(2), pick(20)};
                seg.apply(l, r, f);
                for (int i = l; i < r; ++i) a[i] = f.a * a[i] + f.b;
            } else if (t <= 6 && n) {
                int i = pick(n);
                if (t == 4) {
                    a[i] = pick(20);
                    seg.set(i, a[i]);
                }
                if (t == 5) {
                    seg.apply(i, {1, 7});
                    a[i] += 7;
                }
                if (t == 6) CHECK(seg.get(i) == a[i]);
            } else if (t == 7) {
                CHECK(seg.prod(l, r) == std::accumulate(a.begin() + l, a.begin() + r, 0LL));
            } else {
                I limit = pick(n * 20 + 1);
                auto ok = [limit](I x) { return x <= limit; };
                int right = l, left = r;
                I x = 0, y = 0;
                while (right < n && ok(x + a[right])) x += a[right++];
                while (left && ok(y + a[left - 1])) y += a[--left];
                CHECK(seg.max_right(l, ok) == right && seg.min_left(r, ok) == left);
            }
            CHECK(seg.all_prod() == std::accumulate(a.begin(), a.end(), 0LL));
            if (step % 113 == 0) CHECK(seg.to_vector() == a);
            if (step % 407 == 0) {
                seg.apply(0, n, {1, 3});
                seg.clear();
                std::fill(a.begin(), a.end(), 0);
                CHECK(seg.to_vector() == a);
            }
        }
        CHECK(seg.to_vector() == a);
    }
}

// 積も作用の合成も非可換。S と F に既定構築・等値比較を用意しない。
struct Substitute {
    struct S {
        std::string str;
        explicit S(std::string str) : str(std::move(str)) {}
    };
    struct F {
        char table[2];
        F(char a, char b) : table{a, b} {}
        char operator()(char c) const { return table[c - 'a']; }
    };
    static S op(const S& x, const S& y) { return S(x.str + y.str); }
    static S e() { return S(""); }
    static S mapping(const F& f, S x) {
        for (char& c : x.str) c = f(c);
        return x;
    }
    static F composition(const F& f, const F& g) { return {f(g('a')), f(g('b'))}; }
    static F id() { return {'a', 'b'}; } // F が比較できないときは未作用を別に管理
};

void ordered_strings() {
    using S = Substitute::S;
    for (int n : {1, 5, 13, 32, 67}) {
        LazySegtreeFor<Substitute> seg(n);
        CHECK(seg.prod(0, n).str.empty());
        std::string a(n, 'a');
        for (int i = 0; i < n; ++i) {
            a[i] = char('a' + pick(2));
            seg.set(i, S(a.substr(i, 1)));
        }
        for (int step = 0; step < 600; ++step) {
            int l = pick(n), r = l + 1 + pick(n - l);
            if (step % 3 == 0) {
                l = 0;
                r = n;
            }
            Substitute::F f{char('a' + pick(2)), char('a' + pick(2))};
            seg.apply(l, r, f);
            for (int i = l; i < r; ++i) a[i] = f(a[i]);
            int x = pick(n + 1), y = x + pick(n + 1 - x);
            const std::string target = a.substr(x, y - x);
            CHECK(seg.max_right(x, [&](const S& s) {
                return target.compare(0, s.str.size(), s.str) == 0;
            }) == y);
            CHECK(seg.min_left(y, [&](const S& s) {
                return s.str.size() <= target.size() &&
                       target.compare(target.size() - s.str.size(), s.str.size(), s.str) == 0;
            }) == x);
            CHECK(seg.prod(x, y).str == target && seg.all_prod().str == a);
        }
        auto v = seg.to_vector();
        for (int i = 0; i < n; ++i) CHECK(v[i].str == a.substr(i, 1));
    }
}

bool both(bool a, bool b) { return a && b; }
bool yes() { return true; }
bool assign(bool f, bool) { return f; }

int main() {
    boundaries();
    const_queries();
    affine_sum();
    ordered_strings();

    // e() が S{} と異なり、false も有効な作用。末尾の空きには適用しない。
    LazySegtree<bool, both, yes, bool, assign, assign> seg(std::vector<bool>(5, true));
    seg.apply(0, 5, false);
    seg.apply(1, 5, true);
    CHECK(seg.prod(1, 5) && !seg.get(0) && !seg.all_prod());
    seg.set(0, true);
    CHECK(seg.all_prod());
    seg.apply(0, 5, false);
    seg.clear();
    CHECK(seg.prod(2, 2) && seg.to_vector() == std::vector<bool>(5, true));
}
