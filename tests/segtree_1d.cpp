#include "../DataStructure/CompressedSegtree.hpp"
#include "../DataStructure/DualSegtree.hpp"
#include <algorithm>
#include <climits>
#include <cstdlib>
#include <iostream>
#include <numeric>
#include <optional>
#include <random>
#include <stdexcept>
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
        Sum invalid(-1);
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
    ordered_keys();
    ordered_tags();
    dual();
    mixed_depths();
    std::cout << "compressed and dual segtrees ok\n";
}
