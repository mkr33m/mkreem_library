#include "../Algorithm/next_combination.hpp"
#include "../Algorithm/next_pairing.hpp"
#include "../Algorithm/combinatorial_enumeration.hpp"

#include <climits>
#include <cstdlib>
#include <iostream>
#include <random>
#include <set>

#define CHECK(...) do { if (!(__VA_ARGS__)) { \
    std::cerr << "line " << __LINE__ << ": " << #__VA_ARGS__ << '\n'; \
    std::abort(); \
} } while (false)

bool check_enumeration_other_tu();

namespace {
using V = std::vector<int>;
using Rows = std::vector<V>;
using U64 = std::uint64_t;
using U128 = unsigned __int128;

template<class Exception, class F>
void throws(F f) {
    try {
        f();
    } catch (const Exception&) {
        return;
    }
    CHECK(false);
}

template<class Seq>
U64 mask_of(const Seq& a) {
    U64 mask = 0;
    for (int x : a) mask |= U64(1) << x;
    return mask;
}

template<int K>
void fixed(int n) {
    int count = 0;
    auto a = first_combination<K>(n);
    CHECK(for_each_combination<K>(n, [&](const auto& x) {
        CHECK(x == a && combination_rank(x, n) == count++);
        const auto old = a;
        CHECK(next_combination(a, n) == (old != last_combination<K>(n)));
    }));
    CHECK(count == count_combinations(n, K) && a == last_combination<K>(n));
    do {
        CHECK(combination_rank(a, n) == --count);
    } while (prev_combination(a, n));
    CHECK(!count && a == first_combination<K>(n));
}

void combinations() {
    for (int n = 0; n <= 12; ++n) for (int k = 0; k <= n; ++k) {
        Rows expected;
        std::vector<U64> masks;
        for (int m = 0; m < (1 << n); ++m) if (__builtin_popcount(m) == k) {
            V a;
            for (int i = 0; i < n; ++i) if (m >> i & 1) a.push_back(i);
            expected.push_back(a);
            masks.push_back(m);
        }
        std::sort(expected.begin(), expected.end());
        CHECK(int(expected.size()) == count_combinations(n, k));
        CHECK(first_combination(n, k) == expected.front());
        int pos = 0;
        CHECK(for_each_combination(n, k, [&](const V& a) {
            CHECK(a == expected[pos]);
            CHECK(combination_rank(a, n) == pos && combination_unrank(n, k, pos) == a);
            ++pos;
        }));
        V a = last_combination(n, k);
        CHECK(!next_combination(a, n));
        do {
            CHECK(a == expected.at(--pos));
        } while (prev_combination(a, n));
        CHECK(pos == 0 && a == expected.front());

        auto x = first_combination_mask(n, k);
        CHECK(for_each_combination_mask(n, k, [&](U64 y) {
            CHECK(x == masks[pos] && y == x);
            CHECK(next_combination_mask(x, n) == (++pos < int(masks.size())));
        }));
        CHECK(x == last_combination_mask(n, k));
        do {
            CHECK(x == masks.at(--pos));
        } while (prev_combination_mask(x, n));
        CHECK(!pos && x == masks.front());
        std::set<U64> seen;
        U64 prev = 0;
        CHECK(for_each_combination_gray(n, k, [&](const V& b, int out, int in) {
            CHECK(is_valid_combination(b, n) && int(b.size()) == k);
            const U64 cur = mask_of(b);
            if (seen.empty()) {
                CHECK(out == -1 && in == -1 && b == expected.front());
            } else {
                CHECK(0 <= in && in < n && 0 <= out && out < n);
                CHECK((prev & ~cur) == (U64(1) << out));
                CHECK((cur & ~prev) == (U64(1) << in));
            }
            CHECK(seen.insert(cur).second);
            prev = cur;
        }));
        CHECK(std::equal(seen.begin(), seen.end(), masks.begin(), masks.end()));
    }
    fixed<0>(0);
    fixed<1>(9);
    fixed<5>(11);
    fixed<8>(12);
    fixed<9>(12);
    for (int k : {0, 1, 2, 62, 63, 64}) {
        auto x = first_combination_mask(64, k);
        long long count = 1;
        while (next_combination_mask(x, 64)) ++count;
        CHECK(count == count_combinations(64, k) && x == last_combination_mask(64, k));
        while (prev_combination_mask(x, 64)) --count;
        CHECK(count == 1 && x == first_combination_mask(64, k));
    }
    unsigned long long x = 1ULL << 62;
    CHECK(next_combination_mask(x, 64) && x == (1ULL << 63));
    CHECK(!next_combination_mask(x, 64) && x == (1ULL << 63));
    CHECK(!is_valid_combination(V{-1}, 3) && !is_valid_combination(V{1, 1}, 3));
    CHECK(!is_valid_combination(V{2, 0}, 3) && !is_valid_combination(V{0, 3}, 3));
    CHECK(!is_valid_combination(std::vector<U64>{1ULL << 32}, 1));
}

// 変更前と同様、未使用集合を小さい方から走査する独立な実装。
bool reference_next(V& a) {
    int n = int(a.size());
    V used(n);
    for (int i = n - 1; i >= 0; --i) {
        used[a[i]] = 1;
        if (i % 2 == 0) continue;
        int y = a[i] + 1;
        while (y < n && !used[y]) ++y;
        if (y == n) continue;
        a[i] = y;
        used[y] = 0;
        for (int x = 0; x < n; ++x) if (used[x]) a[++i] = x;
        return true;
    }
    return false;
}

void pairings() {
    for (int n = 0; n <= 12; n += 2) {
        V a(n);
        std::iota(a.begin(), a.end(), 0);
        V b = first_pairing(n), stack;
        Rows expected;
        do {
            CHECK(a == b && is_valid_pairing(a));
            CHECK(pairing_rank(a) == int(expected.size()));
            CHECK(pairing_unrank(n, expected.size()) == a);
            expected.push_back(a);
            CHECK(reference_next(a) == next_pairing(b));
        } while (a != expected.back());
        CHECK(b == last_pairing(n) && a == b && int(expected.size()) == count_pairings(n));
        int pos = 0;
        CHECK(for_each_pairing(n,
            [&](int x, int y) { stack.push_back(x); stack.push_back(y); },
            [&](int x, int y) {
                CHECK(stack.back() == y);
                stack.pop_back();
                CHECK(stack.back() == x);
                stack.pop_back();
            },
            [&](const V& v) { CHECK(stack == v && v == expected.at(pos++)); }));
        CHECK(stack.empty() && pos == int(expected.size()));
        do {
            CHECK(b == expected.at(--pos));
        } while (prev_pairing(b));
        CHECK(!pos && b == first_pairing(n));
    }
    auto fixed = first_pairing<10>();
    int num = 0;
    do {
        CHECK(pairing_rank(fixed) == num++);
    } while (next_pairing(fixed));
    CHECK(fixed == last_pairing<10>() && num == 945);
    while (prev_pairing(fixed)) --num;
    CHECK(num == 1 && fixed == first_pairing<10>());
    std::vector<long long> wide{0, 1, 2, 3};
    CHECK(next_pairing<long long>(wide) && prev_pairing(wide));
    for (V invalid : {V{0}, V{0, 4, 1, 2}, V{-1, 0}, V{0, 1, 1, 3}, V{1, 0}, V{2, 3, 0, 1}})
        CHECK(!is_valid_pairing(invalid));
    std::mt19937 rng(315);
    for (int n : {4, 6, 24, 62, 64, 66, 70, 128, 200}) {
        auto last = last_pairing(n), first = first_pairing(n);
        CHECK(!next_pairing(last) && last == last_pairing(n));
        CHECK(!prev_pairing(first) && first == first_pairing(n));
        for (int t = 0; t < 300; ++t) {
            V pool = first, a;
            // ランダムな接頭辞の後ろに任意長の辞書順最大の接尾辞を置く。
            const int pivot = rng() % (n / 2);
            while (!pool.empty()) {
                a.push_back(pool.front());
                pool.erase(pool.begin());
                int j = int(a.size()) / 2 <= pivot ? rng() % pool.size() : pool.size() - 1;
                a.push_back(pool[j]);
                pool.erase(pool.begin() + j);
            }
            auto b = a, c = a;
            bool ok = reference_next(c);
            CHECK(next_pairing(b) == ok && b == c);
            if (ok) CHECK(prev_pairing(b) && b == a);
        }
    }
    for (int n : {12, 64, 66, 1000}) {
        int visits = 0, active = 0;
        V expected = first_pairing(n);
        CHECK(!for_each_pairing(n, [&](int, int) { ++active; }, [&](int, int) { --active; },
            [&](const V& a) {
                CHECK(a == expected && 2 * active == n);
                CHECK(reference_next(expected));
                return ++visits < 500;
            }));
        CHECK(active == 0 && visits == 500);
    }
}

void ranks() {
    CHECK(count_combinations(66, 33) == 7219428434016265740LL);
    CHECK(count_combinations<U64>(67, 33) == 14226520737620288370ULL);
    CHECK(count_pairings(34) == 6332659870762850625LL);
    CHECK(count_combinations(1, 2) == 0 && count_pairings(3) == 0);
    throws<std::overflow_error>([] { count_combinations(67, 33); });
    throws<std::overflow_error>([] { count_pairings(36); });
    throws<std::overflow_error>([] { count_combinations<U128>(132, 66); });
    throws<std::overflow_error>([] { count_pairings<U128>(58); });
    throws<std::overflow_error>([] { combination_rank(last_combination(67, 33), 67); });
    throws<std::overflow_error>([] { pairing_rank(last_pairing(36)); });
    throws<std::overflow_error>([] { combination_rank<U128>(last_combination(200, 90), 200); });
    throws<std::overflow_error>([] { pairing_rank<U128>(last_pairing(66)); });
    CHECK(combination_rank<U128>(last_combination(131, 65), 131) + 1 == count_combinations<U128>(131, 65));
    CHECK(pairing_rank<U128>(last_pairing(56)) + 1 == count_pairings<U128>(56));
    std::mt19937_64 rng(202612);
    for (int i = 0; i < 300; ++i) {
        U128 r = i == 0 ? ~U128(0) : (U128(rng()) << 64) | rng();
        for (auto [n, k] : {std::pair{132, 66}, {200, 70}, {INT_MAX, 6}, {100, 97}}) {
            auto pos = n == 100 ? r % count_combinations(n, k) : r;
            auto a = combination_unrank(n, k, pos);
            CHECK(combination_rank<U128>(a, n) == pos);
            if (pos) {
                CHECK(prev_combination(a, n));
                CHECK(combination_rank<U128>(a, n) == pos - 1);
            }
        }
        for (int n : {58, 64, 66, 200}) {
            V a = pairing_unrank(n, r);
            CHECK(pairing_rank<U128>(a) == r);
            if (r) {
                CHECK(prev_pairing(a));
                CHECK(pairing_rank<U128>(a) == r - 1);
            }
        }
    }
    CHECK(combination_unrank(INT_MAX, 1, INT_MAX - 1) == V{INT_MAX - 1});
    throws<std::out_of_range>([] { combination_unrank(5, 3, 10); });
    throws<std::out_of_range>([] { combination_unrank(3, 0, -1); });
    throws<std::out_of_range>([] { pairing_unrank(6, 15); });
    throws<std::out_of_range>([] { pairing_unrank(0, -1); });
    throws<std::invalid_argument>([] { combination_rank(V{2, 2}, 3); });
    throws<std::invalid_argument>([] { pairing_rank(V{1, 0}); });
    throws<std::invalid_argument>([] { first_combination(0, 1); });
    throws<std::invalid_argument>([] { last_pairing(3); });
    throws<std::invalid_argument>([] { first_combination_mask(65, 1); });
    throws<std::invalid_argument>([] { U64 x = 8; next_combination_mask(x, 3); });
}

void extras() {
    for (int n = 0; n <= 5; ++n) for (int k = 0; k <= 5; ++k) {
        Rows product, repeated, permutations, actual;
        int count = 1;
        for (int i = 0; i < k; ++i) count *= n;
        for (int t = 0; t < count; ++t) {
            V row(k);
            int q = t;
            for (int i = k - 1; i >= 0; --i, q /= n) row[i] = q % n;
            product.push_back(row);
            if (std::is_sorted(row.begin(), row.end())) repeated.push_back(row);
            if (int(std::set<int>(row.begin(), row.end()).size()) == k) permutations.push_back(row);
        }
        auto save = [&](const V& a) { actual.push_back(a); };
        CHECK(for_each_cartesian_product(V(k, n), save));
        CHECK(actual == product);
        actual.clear();
        CHECK(for_each_combination_with_repetition(n, k, save));
        CHECK(actual == repeated);
        actual.clear();
        CHECK(for_each_partial_permutation(n, k, save));
        CHECK(actual == permutations);
    }
    Rows actual;
    for_each_cartesian_product({2, 1, 3}, [&](auto& a) { actual.push_back(a); });
    CHECK(actual == Rows{{0,0,0}, {0,0,1}, {0,0,2}, {1,0,0}, {1,0,1}, {1,0,2}});
    for (int n = 0; n <= 10; ++n) {
        Rows compositions;
        for (int cuts = 0; cuts < (1 << std::max(0, n - 1)); ++cuts) {
            V a;
            int start = 0;
            for (int i = 1; i <= n; ++i) if (i == n || (cuts >> (i - 1) & 1)) {
                a.push_back(i - start);
                start = i;
            }
            compositions.push_back(a);
        }
        std::sort(compositions.begin(), compositions.end());
        actual.clear();
        auto save = [&](const V& a) { actual.push_back(a); };
        CHECK(for_each_composition(n, save));
        CHECK(actual == compositions);
        Rows partitions;
        for (auto& a : compositions)
            if (std::is_sorted(a.rbegin(), a.rend())) partitions.push_back(a);
        std::reverse(partitions.begin(), partitions.end());
        actual.clear();
        CHECK(for_each_integer_partition(n, save));
        CHECK(actual == partitions);
        for (int k = 0; k <= 7; ++k) {
            Rows expected;
            for (auto& a : compositions) if (int(a.size()) == k) expected.push_back(a);
            actual.clear();
            CHECK(for_each_composition(n, k, save));
            CHECK(actual == expected);
            actual.clear();
            CHECK(for_each_weak_composition(n, k, save));
            CHECK(int(actual.size()) == (k ? count_combinations(n + k - 1, k - 1) : n == 0));
            CHECK(std::is_sorted(actual.begin(), actual.end()));
            CHECK(std::adjacent_find(actual.begin(), actual.end()) == actual.end());
            for (auto& a : actual) {
                CHECK(int(a.size()) == k && std::accumulate(a.begin(), a.end(), 0) == n);
                for (int x : a) CHECK(x >= 0);
            }
        }
    }
    const int bell[] = {1, 1, 2, 5, 15, 52, 203, 877, 4140, 21147};
    for (int n = 0; n <= 9; ++n) {
        std::set<V> unique;
        CHECK(for_each_set_partition(n, [&](const V& a) {
            int bound = 0;
            for (int x : a) {
                CHECK(0 <= x && x <= bound);
                bound = std::max(bound, x + 1);
            }
            CHECK(int(a.size()) == n && unique.insert(a).second);
        }));
        CHECK(int(unique.size()) == bell[n]);
        unique.clear();
        for (int m = 0; m <= n / 2; ++m) {
            int count = 0;
            CHECK(for_each_partial_pairing(n, m, [&](const V& a) {
                CHECK(int(a.size()) == 2 * m);
                auto b = a;
                std::sort(b.begin(), b.end());
                CHECK(is_valid_combination(b, n));
                for (int i = 0; i < 2 * m; i += 2) {
                    CHECK(a[i] < a[i + 1] && (!i || a[i - 2] < a[i]));
                }
                CHECK(unique.insert(a).second);
                ++count;
            }));
            CHECK(count == count_combinations(n, 2 * m) * count_pairings(2 * m));
        }
        CHECK(for_each_partial_pairing(n, [&](const V& a) { CHECK(unique.erase(a) == 1); }));
        CHECK(unique.empty());
    }
}

void endpoints() {
    auto never = [](const auto&...) { CHECK(false); };
    CHECK(for_each_combination(2, 3, never));
    CHECK(for_each_combination_mask(2, 3, never));
    CHECK(for_each_combination_gray(2, 3, never));
    CHECK(for_each_pairing(3, never));
    CHECK(for_each_partial_pairing(5, 3, never));
    CHECK(for_each_cartesian_product({3, 0, 2}, never));
    throws<std::invalid_argument>([&] { for_each_cartesian_product({0, -1}, never); });
    int count = 0;
    auto stop = [&](const auto&...) { ++count; return false; };
    CHECK(!for_each_combination(1, 0, stop));
    CHECK(!for_each_combination<3>(7, stop));
    CHECK(!for_each_combination_mask(64, 32, stop));
    CHECK(!for_each_combination_gray(100, 50, stop));
    CHECK(!for_each_pairing(0, stop));
    CHECK(!for_each_combination_with_repetition(5, 6, stop));
    CHECK(!for_each_partial_permutation(8, 5, stop));
    CHECK(!for_each_cartesian_product({1, 3}, stop));
    CHECK(!for_each_integer_partition(7, stop));
    CHECK(!for_each_weak_composition(5, 4, stop));
    CHECK(!for_each_composition(7, 2, stop));
    CHECK(!for_each_composition(7, stop));
    CHECK(!for_each_set_partition(10, stop));
    CHECK(!for_each_partial_pairing(5, stop));
    CHECK(!for_each_partial_pairing(9, 3, stop));
    CHECK(count == 15);
}

} // namespace

int main() {
    CHECK(check_enumeration_other_tu());
    combinations();
    pairings();
    ranks();
    extras();
    endpoints();
    std::cout << "enumeration tests passed\n";
}
