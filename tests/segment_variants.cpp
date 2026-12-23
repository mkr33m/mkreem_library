#include "../DataStructure/DynamicSegtree.hpp"
#include "../DataStructure/LazySegtree.hpp"
#include "../DataStructure/PersistentSegtree.hpp"
#include "../DataStructure/SegmentTreeBeats.hpp"
#include <atcoder/modint>
#include <algorithm>
#include <climits>
#include <cstdlib>
#include <iostream>
#include <map>
#include <numeric>
#include <random>
#include <string>
#include <utility>
#include <vector>

#define CHECK(cond) do { if (!(cond)) { std::cerr << __LINE__ << ": " #cond "\n"; std::abort(); } } while (false)
using I = long long;
using Mint = atcoder::modint998244353;
std::mt19937_64 rng(85330217);
int pick(int n) { return int(rng() % n); }
std::pair<int, int> range(int n) {
    if (!pick(12)) return {0, n};
    int a = pick(n + 1), b = pick(n + 1);
    return {std::min(a, b), std::max(a, b)};
}

I sum_of(I a, I b) { return a + b; }
I zero() { return 0; }
std::string concat(const std::string& a, const std::string& b) { return a + b; }
std::string blank() { return {}; }
bool below10(I x) { return x < 10; }

void persistent() {
    for (int n : {0, 1, 2, 3, 5, 8, 9, 23, 64, 159}) {
        std::vector<I> a(n);
        for (auto& x : a) x = pick(17);
        PersistentSegtree<I, sum_of, zero> seg(a);
        std::vector<std::vector<I>> history{a};
        CHECK(seg.empty() == !n && seg.size() == n && seg.version() == 0);
        for (int step = 1; step <= 3500; ++step) {
            const int base = pick(step), src = pick(step);
            auto v = history[base];
            const auto [l, r] = range(n);
            const auto used = seg.node_count();
            int t;
            if (int k = pick(5); k < 2 && n) {
                const int i = pick(n), x = pick(20);
                if (k == 0) { v[i] = x; t = seg.set(i, x, base); }
                else { v[i] += x; t = seg.add(i, x, base); }
            } else if (k == 2) {
                t = seg.fork(base);
                CHECK(used == seg.node_count());
            } else {
                t = seg.copy_range(l, r, src, base);
                std::copy(history[src].begin() + l, history[src].begin() + r, v.begin() + l);
                if (l == r || (!l && r == n)) CHECK(used == seg.node_count());
            }
            history.push_back(v);
            CHECK(t == step && t == seg.version() && t + 1 == seg.version_count());
            CHECK(seg.all_prod() == std::accumulate(v.begin(), v.end(), I(0)));
            const int u = pick(step + 1);
            const auto& w = history[u];
            const int limit = pick(125);
            auto ok = [limit](I x) { return x <= limit; };
            int left = r, right = l;
            I x = 0, y = 0;
            while (left && ok(x + w[left - 1])) x += w[--left];
            while (right < n && ok(y + w[right])) y += w[right++];
            CHECK(seg.max_right(l, ok, u) == right && seg.min_left(r, ok, u) == left);
            CHECK(seg.prod(l, r, u) == std::accumulate(w.begin() + l, w.begin() + r, I(0)));
            if (n) CHECK(seg.get(l % n, u) == w[l % n]);
        }
    }
    PersistentSegtree<I, sum_of, zero, I> sparse(LLONG_MAX);
    CHECK(sparse.node_count() == 0);
    sparse.set(LLONG_MAX - 1, 15);
    sparse.add(LLONG_MAX - 1, 3);
    CHECK(sparse.max_right<below10>(0, 1) == LLONG_MAX - 1);
    CHECK(sparse.min_left<below10>(LLONG_MAX) == LLONG_MAX);
    sparse.copy_range(0, LLONG_MAX, 0);
    CHECK(sparse.all_prod() == 0 && sparse.get(LLONG_MAX - 1, 2) == 18);
    PersistentSegtree<I, sum_of, zero> freq(87);
    std::vector<int> seq(4000);
    for (int& i : seq) { i = pick(87); freq.add(i, 1); }
    for (int it = 0; it < 500; ++it) {
        auto [l, r] = range(int(seq.size()));
        if (l == r) continue;
        auto part = std::vector<int>(seq.begin() + l, seq.begin() + r);
        int k = pick(r - l);
        std::nth_element(part.begin(), part.begin() + k, part.end());
        CHECK(freq.kth(l, r, k) == part[k]);
    }
    PersistentSegtree<std::string, concat, blank> s(std::vector<std::string>{"B","C","E"});
    s.set(0, "A");
    s.add(1, "D");
    s.copy_range(0, 1, 0);
    CHECK(s.prod(0, 3) == "BCDE" && s.prod(1, 3, 0) == "CE");
    const auto accept = [](const std::string& x) { return std::string("ACDE").find(x) != std::string::npos; };
    CHECK(s.min_left(3, accept) == 1 && s.max_right(0, accept, 2) == 3);
}

void dynamic() {
    DynamicSegtree<std::string, concat, blank> seg(LLONG_MIN, LLONG_MAX);
    std::map<I, std::string> a;
    std::vector<I> point{LLONG_MIN, LLONG_MIN + 1, LLONG_MAX - 2, LLONG_MAX - 1, -1, 0, 1};
    for (int b = 1; b <= 62; ++b) {
        point.push_back(1LL << b);
        point.push_back(-(1LL << b));
    }
    for (int i = 0; i < 200; ++i) point.push_back(I(rng()));
    const auto key = [&] { return point[pick(int(point.size()))]; };
    for (int it = 0; it < 8000; ++it) {
        I p = key();
        std::string val(1, char('a' + pick(26)));
        switch (pick(4)) {
            case 0: CHECK(seg.erase(p) == bool(a.erase(p))); break;
            case 1: seg.add(p, val); a[p] += val; break;
            default: seg.set(p, val); a[p] = val; break;
        }
        CHECK(seg.get(p) == (a.count(p) ? a[p] : ""));
        CHECK(seg.size() == a.size());
        I l = key(), r = key();
        if (l > r) std::swap(l,r);
        if (!pick(5)) r = LLONG_MAX;
        if (!pick(5)) l = LLONG_MIN;
        std::string full, range_expected;
        for (const auto& [x, v] : a) {
            full += v;
            if (l <= x && x < r) range_expected += v;
        }
        CHECK(seg.prod(l, r) == range_expected && seg.all_prod() == full);
        const auto ok = [](const std::string& x) {
            return x.size() <= 27 && x.find("bc") == std::string::npos;
        };
        I left = LLONG_MIN, right = LLONG_MAX;
        std::string prefix, suffix;
        for (auto i = a.lower_bound(l); i != a.end(); ++i) {
            prefix += i->second;
            if (!ok(prefix)) { right = i->first; break; }
        }
        for (auto i = a.lower_bound(r); i != a.begin();) {
            --i;
            suffix = i->second + suffix;
            if (!ok(suffix)) { left = i->first + 1; break; }
        }
        CHECK(seg.max_right(l, ok) == right && seg.min_left(r, ok) == left);
    }
    for (const auto& entry : a) CHECK(seg.erase(entry.first));
    CHECK(seg.empty() && seg.all_prod().empty());
    seg.clear();
    DynamicSegtree<I, sum_of, zero, unsigned long long> u(ULLONG_MAX);
    u.reserve(4);
    u.set(0, 2); u.set(ULLONG_MAX - 1, 8); u.add(0, 4);
    CHECK(u.prod(0, ULLONG_MAX) == 14 && u.max_right<below10>(0) == ULLONG_MAX - 1);
    CHECK(u.min_left<below10>(ULLONG_MAX) == 1);
    u.clear();
    CHECK(u.all_prod() == 0 && u.empty());
    DynamicSegtree<I, sum_of, zero, int> e(-3, -3);
    CHECK(e.prod(-3, -3) == 0 && e.max_right<below10>(-3) == -3);
}

template <class Tree>
void compare_values(Tree& seg, const std::vector<I>& v, int l, int r) {
    const auto a = seg.prod(l, r);
    CHECK(a.len == r - l);
    CHECK(a.sum == std::accumulate(v.begin() + l, v.begin() + r, I(0)));
    I mn = LLONG_MAX, mx = LLONG_MIN;
    for (int i = l; i < r; ++i) { mn = std::min(mn, v[i]); mx = std::max(mx, v[i]); }
    CHECK(a.min == mn && a.max == mx);
    CHECK(seg.sum(l, r) == a.sum && seg.min(l, r) == mn && seg.max(l, r) == mx);
    CHECK(seg.all_prod().sum == std::accumulate(v.begin(), v.end(), I(0)));
    if (l < r) CHECK(seg.get(l) == v[l]);
}

void numbers() {
    for (int n : {0, 1, 2, 3, 4, 7, 8, 13, 32, 63, 64, 65, 211, 512}) {
        std::vector<I> a(n);
        for (auto& x : a) x = pick(17) - 8;
        auto b = a;
        RangeAddSetSum<I> lazy(a);
        SegmentTreeBeats<I> beats(b);
        CHECK(lazy.size() == n && beats.size() == n);
        CHECK(lazy.empty() == !n && beats.empty() == !n);
        for (int step = 0; step < 9000; ++step) {
            auto [l, r] = range(n);
            const I v = pick(101) - 50;
            switch (pick(10)) {
                case 0: case 1: case 2:
                    beats.chmin(l, r, v);
                    for (int i = l; i < r; ++i) b[i] = std::min(v, b[i]);
                    break;
                case 3: case 4: case 5:
                    beats.chmax(l, r, v);
                    for (int i = l; i < r; ++i) b[i] = std::max(v, b[i]);
                    break;
                case 6:
                    beats.assign(l, r, v); lazy.assign(l, r, v);
                    for (int i = l; i < r; ++i) a[i] = b[i] = v;
                    break;
                case 7:
                    if (l < r) { beats.set(l, v); lazy.set(l, v); a[l] = b[l] = v; }
                    break;
                default:
                    beats.add(l, r, v); lazy.add(l, r, v);
                    for (int i = l; i < r; ++i) { a[i] += v; b[i] += v; }
            }
            if (step % 4 != 0) continue;
            auto [x, y] = range(n);
            compare_values(beats, b, x, y);
            compare_values(lazy, a, x, y);
            const auto ok = [v](const auto& node) { return node.max <= v; };
            int p = x, q = y;
            while (p < n && a[p] <= v) ++p;
            while (q && a[q-1] <= v) --q;
            CHECK(lazy.max_right(x, ok) == p && lazy.min_left(y, ok) == q);
        }
        for (int i = 0; i < n; ++i) CHECK(beats.get(i) == b[i] && lazy.get(i) == a[i]);
    }

    // 加算を先に伝播すると、chmin / chmax の前の値だけが T の外に出る。
    std::vector<I> extremes{LLONG_MIN, 0, -7, LLONG_MAX, 3, 56};
    SegmentTreeBeats<I, __int128> s(extremes);
    s.chmin(0, 6, 99); s.add(0, 6, 4);
    CHECK(s.get(3) == 103 && s.get(4) == 7);
    s.chmax(0, 6, -50); s.add(0, 6, -12);
    CHECK(s.get(0) == -62 && s.get(1) == -8);
    s.assign(0, 6, LLONG_MIN);
    s.add(0, 6, LLONG_MAX); s.add(0, 6, LLONG_MAX);
    CHECK(s.get(5) == LLONG_MAX - 1);
    CHECK(s.sum(1, 6) == __int128(LLONG_MAX - 1) * 5);
    RangeAddSetSum<I, __int128> z(10, LLONG_MIN);
    z.add(0, 10, LLONG_MAX); z.add(0, 10, LLONG_MAX);
    CHECK(z.get(2) == LLONG_MAX - 1 && z.sum(4, 7) == __int128(LLONG_MAX - 1) * 3);
    SegmentTreeBeats<int> q(15, INT_MAX);
    q.chmin(5, 15, INT_MIN);
    q.chmax(0, 6, INT_MAX);
    CHECK(q.sum(0, 15) == 6LL * INT_MAX + 9LL * INT_MIN);
    RangeAddSetSum<int> p(3, INT_MAX);
    CHECK(p.all_prod().sum == 3LL * INT_MAX);
}

void other_lazy() {
    for (int n : {0, 1, 2, 5, 7, 8, 19, 40, 85, 128, 253}) {
        std::vector<Mint> a(n);
        std::string b(n, '0');
        for (int i = 0; i < n; ++i) { a[i] = rng(); b[i] += pick(2); }
        RangeAffineSum<Mint> aff(a);
        RangeFlip bits(b);
        for (int it = 0; it < 3500; ++it) {
            auto [l, r] = range(n);
            Mint x = rng(), y = rng();
            switch (pick(6)) {
                case 0: aff.add(l, r, y); x = 1; break;
                case 1: aff.assign(l, r, y); x = 0; break;
                case 2: aff.multiply(l, r, x); y = 0; break;
                default: aff.apply(l, r, x, y);
            }
            for (int i = l; i < r; ++i) a[i] = a[i] * x + y;
            if (pick(4)) {
                bits.flip(l, r);
                for (int i = l; i < r; ++i) b[i] ^= 1;
            } else {
                int k = pick(2);
                bits.assign(l, r, k);
                std::fill(b.begin() + l, b.begin() + r, char('0' + k));
            }
            if (n && it % 8 == 0) {
                int i = pick(n);
                aff.set(i, x); a[i] = x;
                bits.set(i, 0); b[i] = '0';
            }
            auto [u, v] = range(n);
            CHECK(aff.sum(u, v) == std::accumulate(a.begin() + u, a.begin() + v, Mint(0)));
            if (u < v) CHECK(aff.get(u) == a[u] && bits.get(u) == b[u] - '0');
            int ones = 0, run[2]{}, best[2]{};
            I inv = 0;
            for (int i = u; i < v; ++i) {
                const int k = b[i] - '0';
                if (k) ++ones;
                else inv += ones;
                run[!k] = 0;
                best[k] = std::max(best[k], ++run[k]);
            }
            CHECK(bits.ones(u, v) == ones && bits.inversions(u, v) == inv);
            CHECK(bits.longest(u, v) == best[1] && bits.longest(u, v, 0) == best[0]);
            const auto ok = [inv](const auto& x) { return x.inversions <= inv; };
            int j = v, k = u, cnt = ones, z = (v - u) - ones;
            while (j < n) {
                if (b[j] == '0' && cnt) break;
                cnt += b[j++] == '1';
            }
            while (k > 0) {
                if (b[k-1] == '1' && z) break;
                z += b[--k] == '0';
            }
            CHECK(bits.max_right(u, ok) == j && bits.min_left(v, ok) == k);
        }
    }
    RangeFlip t(std::vector<bool>{true, false, true});
    CHECK(t.inversions(0, 3) == 1);
    RangeFlip wide(200000);
    wide.flip(0, 100000);
    CHECK(wide.all_prod().inversions == 10000000000LL);
    RangeAffineSum<I> x(5, 1);
    x.apply(0, 5, -2, 7);
    CHECK(x.sum(1, 4) == 15);
    RangeAffineSum<unsigned long long> u(2, 0);
    u.multiply(0, 2, ULLONG_MAX);
    u.multiply(0, 2, ULLONG_MAX);
    CHECK(u.sum(0, 1) == 0 && u.sum(0, 2) == 0);
    RangeAffineSum<short> small(3, 2);
    small.apply(0, 3, -3, 1);
    CHECK(small.sum(1, 3) == -10);
    RangeAddSetSum<short, short> add(3, 2);
    SegmentTreeBeats<short, short> beats(3, 2);
    add.add(1, 3, 4);
    beats.add(1, 3, 4);
    CHECK(add.sum(0, 2) == 8 && beats.sum(0, 2) == 8);
}

int main() {
    persistent();
    dynamic();
    numbers();
    other_lazy();
    std::cout << "segment variants ok\n";
}
