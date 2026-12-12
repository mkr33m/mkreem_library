#include "../String/RollingHash.hpp"
#include "../String/DequeRollingHash.hpp"
#include "../String/DynamicRollingHash.hpp"
#include "../String/EditableRollingHash.hpp"

#include <iostream>
#include <numeric>

HashValue hash_from_another_translation_unit();
const void* powers_from_another_translation_unit();
void test_rolling_hash_2d();

namespace {
using U = unsigned long long;
constexpr U P = (1ULL << 61) - 1;
std::mt19937_64 rng(123456789);
int pick(int n) { return static_cast<int>(rng() % n); }

std::string random_string(int n) {
    std::string s(n, 0);
    for (char& c : s) c = static_cast<char>(pick(5) * 63);
    return s;
}
std::pair<int, int> range(int n) {
    int a = pick(n + 1), b = pick(n + 1);
    if (a > b) std::swap(a, b);
    return {a, b};
}
std::string reversed(std::string s) {
    std::reverse(s.begin(), s.end());
    return s;
}
U naive(const std::string& s, U base) {
    __uint128_t v = 0;
    for (unsigned char c : s) v = (v * base + c) % P;
    return static_cast<U>(v);
}
template<class F>
void rejects(F f) {
    try { f(); } catch (const std::invalid_argument&) { return; }
    assert(false);
}

void arithmetic() {
    static_assert(std::is_same_v<decltype(RollingHash("").get(0, 0)), U>);
    for (U a : {0ULL, 1ULL, 1ULL << 31, P / 2, P - 1})
        for (U b : {0ULL, 1ULL, (1ULL << 31) - 1, P - 2, P - 1})
            assert(RollingHash::mul(a, b) == static_cast<__uint128_t>(a) * b % P);
    for (int i = 0; i < 200000; ++i) {
        const U a = rng() % P, b = rng() % P;
        assert(RollingHash::mul(a, b) == static_cast<__uint128_t>(a) * b % P);
    }
    using Range = U (RollingHash::*)(int, int) const;
    static_assert(std::is_same_v<decltype(&RollingHash::get), Range>);
    static_assert(std::is_same_v<decltype(&RollingHash::get_rev), Range>);
    RollingHash a = std::string("abc");
    RollingHash literal = {"abc"};
    assert(literal.value() == a.value());
    assert(a.value() == hash_from_another_translation_unit());
    assert(&a.context().powers() == powers_from_another_translation_unit());
    RollingHashContext<> ctx(1000000007);
    RollingHash b("abc", ctx);
    ctx.prepare(100);
    assert(&ctx.inverse_powers() == &b.context().inverse_powers());
    assert(RollingHash::mul(ctx.power(100), ctx.inverse_power(100)) == 1);
    const auto c = RollingHashContext<>::from_seed(300);
    assert(c.base() == RollingHashContext<>::from_seed(300).base());
    RollingHash d("abc", c);
    assert(b.value() != d.value());
    rejects([&] { b.lcp(d, 0, 3, 0, 3); });
    rejects([&] { b.concat(b.value(), d.value()); });
    rejects([&] { b.find(d); });
    rejects([] { RollingHashContext<> bad(1); });
    rejects([] { RollingHashContext<2> bad({256, 256}); });
    assert(b.connect(1, 2, 10000) == (ctx.power(10000) + 2) % P);
    assert(b.repeat(b.value(), 1ULL << 40).len == 3ULL << 40);
    assert(ctx.powers().size() == 101);
    bool overflow = false;
    try { b.repeat(b.value(), ULLONG_MAX); } catch (const std::length_error&) { overflow = true; }
    assert(overflow);
    const RollingHash nulls(std::string("\0x", 2));
    assert(nulls.all_hash() == nulls.suffix(1));
    assert(nulls.value() != nulls.value(1, 2));
    std::string bytes;
    for (int i = 0; i < 256; ++i) bytes += static_cast<char>(i);
    RollingHash actual(bytes, ctx);
    for (int i = 0; i < 256; ++i) {
        assert(actual.at(i) == bytes[i]);
        assert(actual.get(i, i + 1) == static_cast<U>(i));
    }
    assert(actual.all_hash() == naive(bytes, ctx.base()));
    assert(actual.compare(0, 1, 255, 256) < 0);
    const std::string long_run(10000, 'x');
    RollingHash long_a(long_run + 'a'), long_b(long_run + 'b');
    assert(long_a.LCP(long_b, 0, 10001, 0, 10001) == 10000);
    assert(long_a.lcp(0, 1) == 9999 && long_a.lcs(9999, 10000) == 9999);
    a.clear();
    a.reserve(200000);
    for (int i = 0; i < 200000; ++i) a.rebuild("a");
    assert(a.size() == 200000 && a.is_palindrome(0, 200000));
    while (!a.empty()) a.pop_back();
    assert(a.all_hash() == 0);
}

template<class R>
void static_queries() {
    const auto ctx = R::Context::from_seed(8549);
    for (int it = 0; it < 2000; ++it) {
        const std::string s = random_string(pick(61)), t = random_string(pick(50));
        const int n = static_cast<int>(s.size());
        R a(s, ctx), b(t, ctx), growing(ctx);
        const int cut = pick(n + 1);
        growing.append(std::string_view(s).substr(0, cut));
        for (int i = cut; i < n; ++i) growing.push_back(s[i]);
        assert(growing.value() == a.value());
        const auto [l, r] = range(n);
        const auto [p, q] = range(b.size());
        const auto x = s.substr(l, r - l), y = t.substr(p, q - p);
        assert(a.get(l, r) == R::hash_of(x, ctx));
        assert(growing.get_reversed(l, r) == R::hash_of(reversed(x), ctx));
        assert(a.get_rev(l, r) == R::hash_of(reversed(s).substr(l, r - l), ctx));
        assert(a.is_palindrome(l, r) == (x == reversed(x)));
        assert(a.equal(b, l, r, p, q) == (x == y));
        const int m = static_cast<int>(std::min(x.size(), y.size()));
        int pre = 0, suf = 0;
        while (pre < m && x[pre] == y[pre]) ++pre;
        while (suf < m && x[x.size() - suf - 1] == y[y.size() - suf - 1]) ++suf;
        assert(a.lcp(b, l, r, p, q) == pre && a.lcs(b, l, r, p, q) == suf);
        assert(a.compare(b, l, r, p, q) == (x > y) - (x < y));
        assert(a.less(b, l, r, p, q) == (x < y));
        assert(a.concat(a.value(0, cut), a.value(cut, n)) == a.value());
        assert(a.connect(a.prefix(cut), a.suffix(n - cut), n - cut) == a.all_hash());
        assert(a.remove_prefix(a.value(), a.value(0, cut)) == a.value(cut, n));
        assert(a.remove_suffix(a.value(), a.value(cut, n)) == a.value(0, cut));
        assert(a.replace(l, r, b.value(p, q)) == a.value_of(s.substr(0, l) + y + s.substr(r)));
        const std::string sub = random_string(r - l);
        assert(a.replace(a.value(), l, a.value(l, r), a.value_of(sub)) ==
               a.value_of(s.substr(0, l) + sub + s.substr(r)));
        int k = pick(11);
        std::string copies;
        for (int j = 0; j < k; ++j) copies += x;
        assert(a.repeat(a.value(l, r), k) == a.value_of(copies));
        const long long shift = it % 3 == 0 ? LLONG_MIN : pick(301) - 150;
        const int z = x.empty() ? 0 : static_cast<int>((shift % (r - l) + r - l) % (r - l));
        assert(a.rotate_hash(l, r, shift) == a.value_of(x.substr(z) + x.substr(0, z)));
        const std::string pat = it % 2 ? x : y;
        std::vector<int> matches;
        for (int i = 0; i <= n; ++i) if (s.compare(i, pat.size(), pat) == 0) matches.push_back(i);
        assert(a.find_all(pat) == matches && a.count(a.value_of(pat)) == matches.size());
        assert(a.contains(R(pat, ctx)) == !matches.empty());
        const auto pos = s.find(pat, cut);
        assert(a.find(pat, cut) == (pos == s.npos ? -1 : static_cast<int>(pos)));
    }
}

template<class R>
void check_ranges(const R& h, const std::string& s) {
    using Ref = BasicRollingHash<char, std::is_same_v<typename R::hash_type, U> ? 1 : 2>;
    assert(h.size() == static_cast<int>(s.size()));
    assert(h.all_hash() == Ref::hash_of(s, h.context()));
    const auto [l, r] = range(h.size());
    const auto part = s.substr(l, r - l);
    assert(h.get(l, r) == Ref::hash_of(part, h.context()));
    assert(h.get_reversed(l, r) == Ref::hash_of(reversed(part), h.context()));
    assert(h.is_palindrome(l, r) == (part == reversed(part)));
    if (!s.empty()) {
        const int i = pick(h.size());
        assert(h.at(i) == s[i]);
    }
}

template<int K>
void updates() {
    const auto ctx = RollingHashContext<K>::from_seed(10);
    std::string s;
    BasicDequeRollingHash<char, K> dq(ctx);
    BasicEditableRollingHash<char, K> edit(ctx);
    for (int i = 0; i < 15000; ++i) {
        const char c = static_cast<char>(rng());
        if (s.empty() || pick(2)) {
            if (pick(2)) { dq.push_back(c); s += c; }
            else { dq.push_front(c); s.insert(s.begin(), c); }
        } else if (pick(2)) {
            assert(dq.front() == s.front());
            dq.pop_front();
            s.erase(s.begin());
        } else {
            assert(dq.back() == s.back());
            dq.pop_back();
            s.pop_back();
        }
        using Ref = MultiRollingHash<K>;
        assert(dq.all_hash() == Ref::hash_of(s, ctx));
        assert(dq.reversed_hash() == Ref::hash_of(reversed(s), ctx));
        assert(dq.is_palindrome() == (s == reversed(s)));
    }
    dq.clear();
    assert(dq.empty() && dq.is_palindrome());
    for (int n = 0; n < 90; ++n) {
        s = random_string(n);
        BasicDynamicRollingHash<char, K> point(s, ctx);
        edit = BasicEditableRollingHash<char, K>(s, ctx);
        check_ranges(point, s);
        check_ranges(edit, s);
        for (int j = 0; j < 100 && n; ++j) {
            const int i = pick(n);
            const char c = static_cast<char>(pick(5));
            point.set(i, c);
            s[i] = c;
            check_ranges(point, s);
        }
    }
    edit.clear();
    s.clear();
    for (int it = 0; it < 30000; ++it) {
        const auto [l, r] = range(edit.size());
        const char c = static_cast<char>(pick(5));
        switch (pick(7)) {
            case 0: edit.insert(l, c); s.insert(s.begin() + l, c); break;
            case 1: {
                const auto t = random_string(pick(15));
                edit.insert(l, t);
                s.insert(l, t);
                break;
            }
            case 2: edit.erase(l, r); s.erase(l, r - l); break;
            case 3: edit.reverse(l, r); std::reverse(s.begin() + l, s.begin() + r); break;
            case 4: edit.assign(l, r, c); std::fill(s.begin() + l, s.begin() + r, c); break;
            case 5: if (l < r) { edit.set(l, c); s[l] = c; } break;
            case 6: edit.reverse(0, edit.size()); s = reversed(s); break;
        }
        check_ranges(edit, s);
        if (it % 137 == 0) {
            auto copy = edit;
            copy.insert(0, c);
            check_ranges(copy, c + s);
            for (int i = 0; i < edit.size(); ++i) assert(edit.at(i) == s[i]);
        }
    }
}

void sequences() {
    const auto ctx = RollingHashContext<2>::from_seed(17);
    std::vector<long long> a{LLONG_MIN, -1, 0, 1, static_cast<long long>(P), LLONG_MAX, -1, 0};
    SequenceRollingHash<long long, 2> h(a, ctx);
    assert(!h.equal(2, 3, 4, 5) && h.equal(1, 3, 6, 8));
    assert(h.compare(0, 1, 5, 6) < 0 && h.lcp(1, 6) == 2);
    BasicEditableRollingHash<long long, 2> e(a, ctx);
    BasicDynamicRollingHash<long long, 2> d(a, ctx);
    BasicDequeRollingHash<long long, 2> q(a, ctx);
    assert(h.value() == e.value() && d.value() == q.value());
    e.assign(1, 7, LLONG_MIN);
    for (int i = 1; i < 7; ++i) d.set(i, LLONG_MIN);
    assert(e.value() == d.value());
    const std::vector<U> large{ULLONG_MAX, ULLONG_MAX - P, 0};
    SequenceRollingHash<U> u(large);
    assert(!u.equal(0, 1, 1, 2));
    SequenceRollingHash<int> ints({1, 2, 3, 1, 2, 3});
    assert(ints.equal(0, 3, 3, 6));
    ForwardRollingHash f("ababa");
    assert(f.find_all("aba") == std::vector<int>({0, 2}));
    assert(f.all_hash() == RollingHash::hash_of("ababa"));
    f.append("xyz");
    f.pop_back();
    assert(f.lcp(0, 2) == 3 && f.lcs(3, 5) == 3);
}
} // namespace

int main() {
    arithmetic();
    static_queries<RollingHash>();
    static_queries<DoubleRollingHash>();
    static_queries<TripleRollingHash>();
    updates<1>();
    updates<2>();
    sequences();
    test_rolling_hash_2d();
    std::cout << "RollingHash tests passed\n";
}
