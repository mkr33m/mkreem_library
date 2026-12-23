#include "../DataStructure/ImplicitTreap.hpp"
#include "../DataStructure/SWAG.hpp"
#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <deque>
#include <iostream>
#include <numeric>
#include <random>
#include <string>
#include <utility>
#include <vector>

#define CHECK(expr) do { if (!(expr)) { std::cerr << __LINE__ << ": " #expr "\n"; std::abort(); } } while (false)

std::mt19937 rng(5035382);
int pick(int n) { return int(rng() % n); }

std::string concat(const std::string& a, const std::string& b) { return a + b; }
std::string blank() { return {}; }
std::string letter() { return std::string(1, char('a' + pick(26))); }
struct Affine {
    int a, b;
    Affine(int a, int b) : a(a), b(b) {}
};
Affine id() { return {1, 0}; }
Affine compose(Affine f, Affine g) { return {f.a * g.a % 26, (f.a * g.b + f.b) % 26}; }
std::string transform(Affine f, std::string s) {
    for (char& c : s) c = char('a' + (f.a * (c - 'a') + f.b) % 26);
    return s;
}

void test_treap() {
    using Sequence = ImplicitTreap<std::string, concat, blank, Affine, transform, compose, id>;
    for (int round = 0; round < 40; ++round) {
        std::vector<std::string> a(pick(80));
        for (auto& x : a) x = letter();
        Sequence seq(a, rng());
        CHECK(seq.to_vector() == a);
        for (int j = 0; j < 2000; ++j) {
            int n = int(a.size()), l = pick(n + 1), r = pick(n + 1);
            if (l > r) std::swap(l, r);
            if (pick(8) == 0) l = 0, r = n;
            const int k = n ? pick(n) : 0;
            int type = pick(18);
            if (n > 100) type = 2;
            if (type == 0) {
                auto x = letter();
                seq.insert(l, x);
                a.insert(a.begin() + l, x);
            } else if (type == 1) {
                std::vector<std::string> b(pick(12));
                for (auto& x : b) x = letter();
                seq.insert(l, b);
                a.insert(a.begin() + l, b.begin(), b.end());
            } else if (type == 2) {
                seq.erase(l, r);
                a.erase(a.begin() + l, a.begin() + r);
            } else if (type == 3 && n) {
                seq.erase(k);
                a.erase(a.begin() + k);
            } else if (type == 4 && n) {
                seq.set(k, a[k] = letter());
            } else if (type == 5 && n) {
                CHECK(seq.get(k) == a[k]);
            } else if (type == 6) {
                int m = l + pick(r - l + 1);
                seq.rotate(l, m, r);
                std::rotate(a.begin() + l, a.begin() + m, a.begin() + r);
            } else if (type == 7 || type == 8) {
                seq.reverse(l, r);
                std::reverse(a.begin() + l, a.begin() + r);
            } else if (type >= 9 && type <= 11) {
                Affine f(pick(26), pick(26));
                seq.apply(l, r, f);
                for (int i = l; i < r; ++i) a[i] = transform(f, a[i]);
            } else if (type == 12) {
                auto x = letter();
                seq.push_front(x);
                a.insert(a.begin(), x);
            } else if (type == 13) {
                auto x = letter();
                seq.push_back(x);
                a.push_back(x);
            } else if (type == 14 && n) {
                seq.pop_front();
                a.erase(a.begin());
            } else if (type == 15 && n) {
                seq.pop_back();
                a.pop_back();
            } else {
                std::string p;
                for (int i = l; i < r; ++i) p += a[i];
                CHECK(seq.prod(l, r) == p);
                std::reverse(p.begin(), p.end());
                CHECK(seq.prod_reverse(l, r) == p);
            }
            CHECK(seq.size() == int(a.size()) && seq.empty() == a.empty());
            std::string p;
            for (const auto& x : a) p += x;
            CHECK(seq.all_prod() == p);
            if (pick(50) == 0) CHECK(seq.to_vector() == a);
            if (pick(300) == 0) {
                auto copy = seq;
                copy.clear();
                CHECK(copy.empty() && copy.all_prod().empty());
                copy.insert(0, a);
                CHECK(copy.to_vector() == a);
                CHECK(seq.to_vector() == a);
            }
        }
    }
    ImplicitTreap<std::string, concat, blank> plain;
    plain.push_back("ab");
    plain.push_back("cde");
    plain.push_back("fg");
    plain.reverse(0, 3);
    CHECK(plain.prod(0, 2) == "fgcde" && plain.prod_reverse(0, 3) == "abcdefg");
    plain.erase(0, 3);
    CHECK(plain.empty() && plain.prod(0, 0).empty());
}

long long sum(long long a, long long b) { return a + b; }
long long zero() { return 0; }
long long shift(long long f, long long x, int n) { return x + f * n; }

void test_large_treap() {
    const int n = 200000;
    std::vector<long long> a(n);
    std::iota(a.begin(), a.end(), 0LL);
    ImplicitTreap<long long, sum, zero, long long, shift, sum, zero, true> seq(a, 5);
    seq.reserve(n + 1);
    for (int i = 0; i < 500; ++i) {
        seq.apply(0, n, 1);
        seq.reverse(0, n);
    }
    seq.rotate(0, n / 2, n);
    seq.apply(0, n / 2, -5);
    CHECK(seq.prod_reverse(0, n / 2) == (3LL * n / 2 - 1) * (n / 2) / 2 + 495LL * (n / 2));
    for (int i = 0; i < n; i += 13)
        CHECK(seq.get(i) == (i + n / 2) % n + (i < n / 2 ? 495 : 500));
    seq.erase(1, n - 1);
    seq.pop_front();
    seq.pop_back();
    for (int i = 0; i < n; ++i) seq.push_front(i);
    seq.reverse(0, n);
    CHECK(seq.to_vector() == a);
    seq.clear();
    seq.insert(0, a);
    CHECK(seq.to_vector() == a);
}

template<class Q>
void check_ends(const Q& q, const std::deque<std::string>& a) {
    CHECK(q.size() == a.size() && q.empty() == a.empty());
    if (!a.empty()) CHECK(q.front() == a.front() && q.back() == a.back());
    std::string p;
    for (auto& x : a) p += x;
    CHECK(q.prod() == p && q.all_prod() == p);
}

void test_queues() {
    SWAG<std::string, concat, blank> q;
    DequeAggregation<std::string, concat, blank> d;
    q.reserve(7);
    d.reserve(7);
    std::deque<std::string> a, b;
    for (int i = 0; i < 80000; ++i) {
        if (pick(200) == 0) {
            q.clear(); d.clear();
            a.clear(); b.clear();
        } else {
            auto x = letter();
            if (a.empty() || pick(2)) {
                if (pick(2)) q.push(x);
                else q.push_back(x);
                a.push_back(x);
            } else {
                if (pick(2)) q.pop();
                else q.pop_front();
                a.pop_front();
            }
            if (b.empty() || pick(2)) {
                if (pick(2)) {
                    d.push_front(x);
                    b.push_front(x);
                } else {
                    d.push_back(x);
                    b.push_back(x);
                }
            } else if (pick(2)) {
                d.pop_back();
                b.pop_back();
            } else {
                d.pop_front();
                b.pop_front();
            }
        }
        check_ends(q, a);
        check_ends(d, b);
    }
}

int calls;
long long counted(long long x, long long y) { ++calls; return x + y; }

void test_rebalancing() {
    SWAG<long long, counted, zero> q;
    DequeAggregation<long long, counted, zero> d;
    constexpr int n = 200001;
    for (int i = 0; i < n; ++i) {
        q.push(i);
        d.push_back(i);
    }
    int l = 0, r = n;
    for (int i = 0; i < n; ++i) {
        CHECK(q.prod() == (n - i) * (n + i - 1LL) / 2);
        CHECK(d.prod() == (r - l) * (r + l - 1LL) / 2);
        q.pop();
        if (i % 2) {
            CHECK(d.back() == r - 1);
            d.pop_back();
            --r;
        } else {
            CHECK(d.front() == l);
            d.pop_front();
            ++l;
        }
    }
    CHECK(calls <= 10 * n);
    CHECK(q.empty() && d.empty() && q.prod() == 0 && d.prod() == 0);
}

int main() {
    test_treap();
    test_large_treap();
    test_queues();
    test_rebalancing();
}
