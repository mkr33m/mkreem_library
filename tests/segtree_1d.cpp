#include "../DataStructure/CompressedSegtree.hpp"
#include "../DataStructure/DualSegtree.hpp"
#include "../DataStructure/Segtree.hpp"
#include <algorithm>
#include <climits>
#include <cstdlib>
#include <iostream>
#include <numeric>
#include <optional>
#include <random>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#define CHECK(cond) do { if (!(cond)) { std::cerr << __LINE__ << ": " #cond "\n"; std::abort(); } } while (false)
using I = long long;
using U = unsigned long long;
std::mt19937_64 rng(710353);
int pick(int n) { return int(rng() % n); }
constexpr int sizes[] = {0, 1, 2, 3, 5, 7, 8, 9, 15, 16, 17, 31, 63, 64, 65, 137, 257};
I add(I a, I b) { return a + b; }
I zero() { return 0; }
int smaller(int a, int b) { return std::min(a, b); }
int infinity() { return INT_MAX; }
std::string concat(const std::string& a, const std::string& b) { return a + b; }
std::string blank() { return {}; }

bool at_most_five(I s) { return s <= 5; }

void compressed() {
    using Tree = CompressedSegtree<I, add, zero>;
    const Tree empty;
    CHECK(empty.empty() && empty.all_prod() == 0 && empty.id(0) == -1);
    Tree dense(std::vector<std::pair<I, I>>{{-1, 2}, {0, 3}, {1, 4}, {1, 5}});
    CHECK(dense.prod(-1, 1) == 5 && dense.get(1) == 9);
    CHECK(dense.lower_bound(0) == 1 && dense.upper_bound(1) == 3 && dense.id(2) == -1);
    CHECK(dense.max_right<at_most_five>(-1) == 1 && dense.min_left<at_most_five>(2) == 1);
    CHECK(dense.max_right_by_id<at_most_five>(0) == 2 && dense.min_left_by_id<at_most_five>(3) == 3);
    CompressedSegtree<I, add, zero, U> wide(std::vector<U>{ULLONG_MAX, 0, ULLONG_MAX - 1, 1});
    wide.add(ULLONG_MAX, 1);
    CHECK(wide.max_right(2, [](I s) { return s == 0; }) == ULLONG_MAX);
    CHECK(wide.lower_bound(1ULL << 63) == 2 && wide.upper_bound(ULLONG_MAX) == 4);
    for (int n : sizes) {
        std::vector<I> x(n), a(n);
        for (int i = 0; i < n; ++i) x[i] = (i - n / 2) * 100000000003LL;
        if (n) x[0] = LLONG_MIN;
        if (n >= 2) x[n - 1] = LLONG_MAX;
        auto input = x;
        input.insert(input.end(), x.begin(), x.end());
        std::shuffle(input.begin(), input.end(), rng);
        Tree seg(input);
        const Tree& view = seg;
        CHECK(view.size() == n && view.empty() == !n);
        auto key = [&] { return n && pick(2) ? x[pick(n)] : I(pick(4001) - 2000) * 10000000000LL; };
        for (int step = 0; step < 1800; ++step) {
            if (step % 401 == 0) {
                seg.clear();
                std::fill(a.begin(), a.end(), 0);
            }
            if (n) {
                int i = pick(n), v = pick(17);
                CHECK(view.point(i) == x[i] && view.id(x[i]) == i);
                switch (pick(4)) {
                    case 0: seg.set(x[i], v); a[i] = v; break;
                    case 1: seg.add(x[i], v); a[i] += v; break;
                    case 2: seg.set_by_id(i, v); a[i] = v; break;
                    default: seg.add_by_id(i, v); a[i] += v;
                }
                CHECK(view.get_by_id(i) == a[i] && view.get(x[i]) == a[i]);
            }
            I l = key(), r = key();
            if (l > r) std::swap(l, r);
            int p = int(std::lower_bound(x.begin(), x.end(), l) - x.begin());
            int q = int(std::lower_bound(x.begin(), x.end(), r) - x.begin());
            bool found = p < n && x[p] == l;
            CHECK(view.lower_bound(l) == p && view.upper_bound(l) == p + found);
            CHECK(view.contains(l) == found && view.id(l) == (found ? p : -1));
            CHECK(view.get(l) == (found ? a[p] : 0));
            I sum = std::accumulate(a.begin() + p, a.begin() + q, I(0));
            CHECK(view.prod(l, r) == sum && view.prod_by_id(p, q) == sum);
            CHECK(view.all_prod() == std::accumulate(a.begin(), a.end(), I(0)));
            auto ok = [limit = pick(150)](I s) { return s <= limit; };
            int right = p, left = q;
            I s = 0, t = 0;
            while (right < n && ok(s + a[right])) s += a[right++];
            while (left && ok(t + a[left - 1])) t += a[--left];
            CHECK(view.max_right_by_id(p, ok) == right && view.min_left_by_id(q, ok) == left);
            CHECK(view.max_right(l, ok) == (right == n ? std::nullopt : std::optional<I>(x[right])));
            CHECK(view.min_left(r, ok) == (left == 0 ? std::nullopt : std::optional<I>(x[left - 1])));
        }
    }
}

void check_index(const std::vector<I>& x) {
    std::vector<std::pair<I, I>> input;
    for (I v : x) input.emplace_back(v, 1);
    CompressedSegtree<I, add, zero> seg(input);
    CHECK(seg.size() == int(x.size()));
    auto probe = [&](I v) {
        int l = int(std::lower_bound(x.begin(), x.end(), v) - x.begin());
        int r = int(std::upper_bound(x.begin(), x.end(), v) - x.begin());
        CHECK(seg.lower_bound(v) == l && seg.upper_bound(v) == r);
        CHECK(seg.id(v) == (l == r ? -1 : l) && seg.get(v) == r - l);
        CHECK(seg.prod(LLONG_MIN, v) == l);
    };
    for (I v : {LLONG_MIN, -1LL, 0LL, 1LL, LLONG_MAX}) probe(v);
    for (I v : x) {
        if (v != LLONG_MIN) probe(v - 1);
        probe(v);
        if (v != LLONG_MAX) probe(v + 1);
    }
    for (int i = 0; i < seg.size(); ++i) {
        seg.set(x[i], i + 2);
        seg.add(x[i], 1);
        CHECK(seg.get_by_id(i) == i + 3);
    }
}

void integer_index() {
    check_index({});
    // 最後の区画に 1～5 点。末尾の短い区画で範囲外を読まないことも確認する。
    for (int k = 1; k <= 5; ++k) {
        std::vector<I> x;
        for (int i = 0; i < 128 - k; ++i) x.push_back(15 * i);
        for (int i = 0; i < k; ++i) x.push_back(2016 + 3 * i);
        check_index(x);
    }
    // 同じ上位ビットを持つ 63/64/65 点と、離れた複数の密集区間・両端の外れ値。
    for (int k : {63, 64, 65, 513, 4096}) {
        std::vector<I> x;
        for (I base : {LLONG_MIN, -(1LL << 50), 0LL, LLONG_MAX - 1000000})
            for (int i = 0; i < k; ++i) x.push_back(base + (base == 0 ? i : 17 * i));
        x.push_back(LLONG_MAX);
        check_index(x);
        x = {LLONG_MIN};
        for (int i = 0; i < k; ++i) x.push_back(i - k / 2);
        x.push_back(LLONG_MAX);
        check_index(x);
    }
}

void reset_trees() {
    for (int n : sizes) {
        std::vector<I> coords(n);
        for (int i = 0; i < n; ++i) coords[i] = 13LL * i;
        Segtree<int, smaller, infinity> plain(std::vector<int>(n, -1));
        CompressedSegtree<int, smaller, infinity> sparse(coords);
        for (int rep = 0; rep < 3; ++rep) {
            plain.clear();
            sparse.clear();
            CHECK(plain.size() == n && sparse.size() == n);
            CHECK(plain.all_prod() == INT_MAX && sparse.all_prod() == INT_MAX);
            for (int i = 0; i < n; ++i) {
                CHECK(plain.get(i) == INT_MAX && sparse.get_by_id(i) == INT_MAX);
                CHECK(sparse.id(coords[i]) == i && sparse.point(i) == coords[i]);
                plain.add(i, i + rep);
                sparse.add(coords[i], i + rep);
            }
            CHECK(plain.prod(0, n) == (n ? rep : INT_MAX));
            CHECK(sparse.prod(0, 13LL * n) == plain.all_prod());
        }
    }
}

struct Key {
    int x;
    bool operator<(Key other) const { return x < other.x; }
};

void ordered_keys() {
    // 等値比較のない座標、同じ座標の入力順、左右の積の順序。
    using Tree = CompressedSegtree<std::string, concat, blank, Key>;
    Tree seg(std::vector<std::pair<Key, std::string>>{
        {{4}, "B"}, {{8}, "D"}, {{-2}, "A"}, {{4}, "C"}});
    seg.add({8}, "E");
    CHECK(seg.prod({-3}, {9}) == "ABCDE" && seg.get({4}) == "BC" && seg.get({5}).empty());
    auto ok = [](const std::string& s) { return s.find("CD") == std::string::npos; };
    CHECK(seg.max_right({-2}, ok).value().x == 8);
    CHECK(seg.min_left({9}, ok).value().x == 4);
    Tree sorted(std::vector<std::pair<Key, std::string>>{
        {{-2}, "A"}, {{-2}, "B"}, {{4}, "C"}, {{9}, "D"}, {{9}, "E"}});
    CHECK(sorted.size() == 3 && sorted.all_prod() == "ABCDE");
    CHECK(sorted.get({-2}) == "AB" && sorted.prod({4}, {10}) == "CDE");
    sorted.clear();
    CHECK(sorted.id({9}) == 2 && sorted.get({-2}).empty() && sorted.all_prod().empty());

    std::vector<std::pair<int, std::string>> v;
    std::vector<std::string> expected(67);
    for (int j = 0; j < 4096; ++j) {
        int i = pick(67);
        std::string c(1, char('a' + pick(26)));
        v.emplace_back(1000003 * i, c);
        expected[i] += c;
    }
    CompressedSegtree<std::string, concat, blank, int> many(std::move(v));
    for (int i = 0; i < 67; ++i) CHECK(many.get(i * 1000003) == expected[i]);
}

void ordered_tags() {
    using Tree = DualSegtree<std::string, concat, blank>;
    Tree empty;
    empty.apply_all("x");
    CHECK(empty.empty() && empty.materialize().empty());
    for (int n = 1; n <= 12; ++n) {
        Tree seg(n, "a");
        std::vector<std::string> a(n, "a");
        const Tree& view = seg;
        for (int l = 0; l <= n; ++l) for (int r = l; r <= n; ++r) {
            seg.apply_all("b");
            seg.apply(l, r, "c");
            int i = pick(n), j = pick(n);
            seg.set(i, "d");
            seg.apply(j, "e");
            for (int k = 0; k < n; ++k) a[k] += l <= k && k < r ? "bc" : "b";
            a[i] = 'd';
            a[j] += "e";
            CHECK(view.materialize() == a);
            for (int k = 0; k < n; ++k) CHECK(view[k] == a[k] && view.get(k) == a[k]);
        }
        seg.clear();
        CHECK(view.materialize() == std::vector<std::string>(n));
    }
}

// 符号なし整数の自然な剰余で、乗数 0 の代入も含めて合成順を検査する。
struct Affine { U a, b; };
U mapping(Affine f, U x) { return f.a * x + f.b; }
Affine composition(Affine f, Affine g) { return {f.a * g.a, f.a * g.b + f.b}; }
Affine id() { return {1, 0}; }

void dual() {
    using Action = DualSegtreeAction<U, Affine, mapping, composition, id>;
    using Sum = DualSegtree<I, add, zero, true>;
    CHECK(Action().empty() && Sum(3).materialize() == std::vector<I>(3));
    CHECK(Action(9, 4).materialize() == std::vector<U>(9, 4));
    try {
        Sum bad(-1);
        CHECK(false);
    } catch (const std::length_error&) {}
    Action init(3);
    init.apply_all({0, 17});
    CHECK(init(2) == 17);
    init.clear();
    CHECK(init.get(2) == 0);
    try {
        Action invalid(-1);
        CHECK(false);
    } catch (const std::length_error&) {}
    for (int n : sizes) {
        std::vector<U> a(n);
        std::vector<I> b(n);
        for (int i = 0; i < n; ++i) { a[i] = rng(); b[i] = pick(100); }
        Action aff(a);
        Sum sum(b);
        CHECK(aff.size() == n && sum.size() == n && aff.empty() == !n && sum.empty() == !n);
        for (int it = 0; it < 4000; ++it) {
            int l = pick(n + 1), r = pick(n + 1);
            if (l > r) std::swap(l, r);
            Affine f = pick(8) ? Affine{pick(4) ? rng() : 0, rng()} : id();
            I d = pick(21) - 10;
            if (it % 509 == 508) {
                aff.clear(f.b); sum.clear(d);
                std::fill(a.begin(), a.end(), f.b);
                std::fill(b.begin(), b.end(), d);
            } else if (n && !pick(8)) {
                int i = pick(n);
                aff.set(i, f.b); sum.set(i, d);
                a[i] = f.b; b[i] = d;
            } else {
                if (!pick(8)) {
                    l = 0; r = n;
                    aff.apply_all(f); sum.apply_all(d);
                } else if (n && !pick(8)) {
                    l = pick(n); r = l + 1;
                    aff.apply(l, f); sum.apply(l, d);
                } else {
                    aff.apply(l, r, f); sum.apply(l, r, d);
                }
                for (int i = l; i < r; ++i) { a[i] = f.a * a[i] + f.b; b[i] += d; }
            }
            if (n) {
                int i = pick(n);
                CHECK(std::as_const(aff)[i] == a[i] && std::as_const(sum).get(i) == b[i]);
            }
            if (it % 53 == 0) CHECK(std::as_const(aff).materialize() == a && std::as_const(sum).materialize() == b);
        }
        CHECK(aff.materialize() == a && sum.materialize() == b);
    }
}

bool bit_flip(bool a, bool b) { return a != b; }
bool off() { return false; }
struct Delta { int value; };
I translate(Delta f, I x) { return x + f.value; }
Delta combine(Delta f, Delta g) { return {f.value + g.value}; }
Delta no_change() { return {0}; }

void commutative() {
    DualSegtreeAction<int, int, smaller, smaller, infinity, true> init(5);
    CHECK(init.materialize() == std::vector<int>(5, 0));
    init.apply_all(-7);
    init.clear();
    CHECK(init.materialize() == std::vector<int>(5, 0));
    for (int n : sizes) {
        DualSegtree<int, smaller, infinity, true> mn(n);
        std::vector<int> a(n, INT_MAX);
        std::vector<bool> b(n, true);
        DualSegtree<bool, bit_flip, off, true> bits(b);
        std::vector<I> c(n, -3);
        DualSegtreeAction<I, Delta, translate, combine, no_change, true> acc(c);
        auto check = [&] {
            CHECK(std::as_const(mn).materialize() == a);
            CHECK(std::as_const(bits).materialize() == b);
            CHECK(std::as_const(acc).materialize() == c);
        };
        check();
        for (int it = 0; it < 120; ++it) {
            int l = pick(n + 1), r = pick(n + 1);
            if (l > r) std::swap(l, r);
            if (it % 3 == 0) { l = 0; r = n; }
            int d = pick(51) - 25;
            mn.apply(l, r, d);
            bits.apply(l, r, true);
            acc.apply(l, r, {d});
            for (int i = l; i < r; ++i) {
                a[i] = std::min(a[i], d);
                b[i] = !b[i];
                c[i] += d;
            }
            check();
            if (n) {
                // 奇数長では上書きする葉の兄弟が内部節点のこともある。
                int i = it % 4 == 0 ? 0 : it % 4 == 1 ? n - 1 : pick(n);
                CHECK(mn(i) == a[i] && bits[i] == b[i] && acc.get(i) == c[i]);
                mn.set(i, 100); a[i] = 100;
                bits.set(i, true); b[i] = true;
                acc.set(i, -1); c[i] = -1;
                check();
            }
        }
        mn.apply_all(-99);
        mn.clear();
        CHECK(mn.materialize() == std::vector<int>(n, INT_MAX));
        bits.clear();
        CHECK(bits.materialize() == std::vector<bool>(n, false));
        acc.clear();
        CHECK(acc.materialize() == std::vector<I>(n, 0));
    }
}

void mixed_depths() {
    // [n, 2n) の途中で葉の深さが変わる境界に、整列した区間と端数を重ねる。
    for (int n : {100003, 131071, 131073}) {
        int cut = (n < 131072 ? 131072 : 262144) - n;
        DualSegtreeAction<U, Affine, mapping, composition, id> seg(n, 7);
        std::vector<U> a(n, 7);
        for (int l : {0, cut - 1, cut, cut + 1}) for (int r : {cut, cut + 1, n - 1, n}) {
            if (l > r) continue;
            seg.apply_all({2, 3});
            seg.apply(l, r, {5, 1});
            seg.set(cut, 11);
            for (int i = 0; i < n; ++i) {
                a[i] = 2 * a[i] + 3;
                if (l <= i && i < r) a[i] = 5 * a[i] + 1;
            }
            a[cut] = 11;
        }
        CHECK(seg.materialize() == a);
        for (int i = 0; i < n; i += 97) CHECK(seg.get(i) == a[i]);
    }
}

int main() {
    compressed();
    integer_index();
    reset_trees();
    ordered_keys();
    ordered_tags();
    dual();
    commutative();
    mixed_depths();
    std::cout << "compressed and dual segtrees ok\n";
}
