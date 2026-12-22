#include <cstdlib>
#include <list>
#include <set>
#include <string>
#include <type_traits>
#include "../Others/ZobristHash.hpp"

namespace {
void check(bool ok) {
    if (!ok) std::abort();
}

template <class E, class F>
void throws(F f) {
    try {
        f();
    } catch (const E&) {
        return;
    }
    std::abort();
}

template <int Bits>
void test_prefixes() {
    using Context = ZobristContext<int, Bits>;
    using H = typename Context::hash_type;
    std::mt19937 rng(2468);
    for (int n = 0; n < 75; ++n) {
        std::vector<int> a(n), b;
        for (int& x : a) x = int(rng() % 19) - 9;
        b = a;
        std::shuffle(b.begin(), b.end(), rng);
        const auto ctx = Context::from_seed(42, a, b);
        const auto ids = ctx.encode(a);
        const auto sets = ctx.hash_pref_xor(a);
        const auto sums = ctx.hash_pref_sum(a);
        const auto parity = ctx.hash_pref_parity(a);
        check(sets == ctx.hash_pref_xor_ids(ids));
        check(sums == ctx.hash_pref_sum_ids(ids));
        check(parity == ctx.hash_pref_parity_ids(ids));
        check(sets.size() == a.size() + 1 && sums.size() == sets.size() && parity.size() == sets.size());
        H s{}, p{}, h{};
        std::set<int> seen;
        for (int i = 0; i <= n; ++i) {
            check(sets[i] == h && sums[i] == s && parity[i] == p);
            if (i == n) break;
            const auto x = ctx.val(a[i]);
            s += x;
            p ^= x;
            if (seen.insert(a[i]).second) h ^= x;
        }
        check(s == ctx.hash_multiset(a) && s == ctx.hash_multiset_ids(ids));
        check(h == ctx.hash_set(a) && h == ctx.hash_set_ids(ids));
        ZobristPrefix<int, Bits> pa(ctx, a), pb(ctx, b);
        auto pc = ZobristPrefix<int, Bits>::from_ids(ctx, ids);
        check(pa.size() == a.size() && pa.equal(0, n, pb, 0, n));
        for (int l = 0; l <= n; ++l) {
            H sum{};
            for (int r = l; r <= n; ++r) {
                check(pa.get(l, r) == sum && pa.equal(l, r, pc, l, r));
                check(pa.equal(l, r, l, l) == (l == r));
                if (r < n) sum += ctx.val(a[r]);
            }
        }
        throws<std::out_of_range>([&] { pa.get(0, n + 1); });
        throws<std::out_of_range>([&] { ctx.hash_pref_xor_ids({ctx.size()}); });
        throws<std::out_of_range>([&] { ctx.hash_pref_sum({100}); });
        throws<std::out_of_range>([&] { ctx.val_id(-1); });
        const auto other = Context::from_seed(ctx.seed(), a, b);
        check(other.hash_pref_sum(a) == sums);
        ZobristPrefix<int, Bits> pd(other, b);
        throws<std::invalid_argument>([&] { pa.equal(0, n, pd, 0, n); });
    }
}

void test_index() {
    std::vector<ll> dense{-3, -2, -1, 0, 1, 1};
    std::vector<ll> sparse{LLONG_MIN, LLONG_MAX, 1, 0};
    auto ctx = ZobristContext<ll>::from_seed(7, dense, sparse);
    auto copy = ctx;
    const auto ids = ctx.encode(dense);
    check(ctx.size() == 7 && ctx.shares_table(copy));
    for (int i = 1; i <= 20000; ++i) {
        const ll k = i * 1000000007LL;
        check(copy.register_value(k) == i + 6);
        check(copy.register_value(k) == ctx.id(k));
    }
    check(ctx.encode(dense) == ids);
    for (int i = 1; i <= 20000; ++i) check(ctx.id(i * 1000000007LL) == i + 6);
    check(ctx.find_id(2) == -1);
    check(ctx.id(LLONG_MIN) != ctx.id(LLONG_MAX));
    ZobristContext<ll> wide(sparse);
    check(wide.size() == 4);
    auto small = ZobristContext<unsigned char>::dense(256, 123);
    check(small.id(255) == 255 && small.seed() == 123);
    throws<std::length_error>([] { ZobristContext<unsigned char>::dense(257); });
    auto fixed = ZobristContext<int>::dense(3);
    throws<std::out_of_range>([&] { fixed.register_value(3); });
    throws<std::out_of_range>([&] { fixed.hash_pref_xor({-1}); });
    check(fixed.encode({0, 1, 2}) == std::vector<int>({0, 1, 2}));

    using Key = std::pair<int, std::string>;
    std::vector<Key> a{{5, "cat"}, {4, "dog"}, {5, "cat"}};
    ZobristContext<Key, 128> objects(a);
    check(objects.size() == 2 && objects.hash_set(a) == (objects.val(a[0]) ^ objects.val(a[1])));
    check(objects.register_value({0, "frog"}) == 2);
    check(objects.id({0, "frog"}) == 2 && objects.id(a[0]) == 1);
    std::list<int> keys{4, 6, 4};
    ZobristHash<int> legacy(keys);
    static_assert(std::is_same_v<decltype(legacy.val(4)), int>);
    static_assert(std::is_same_v<decltype(legacy.hash_pref_xor({})), std::vector<ll>>);
    static_assert(std::is_same_v<decltype(legacy.hash_pref_sum({})), std::vector<ll>>);
    check(legacy.hash_pref_sum({4, 6, 4}).back() == 2LL * legacy.val(4) + legacy.val(6));
    throws<std::out_of_range>([&] { legacy.val(8); });
    check(legacy.size() == 2);
    ZobristContext<int> empty;
    check(empty.hash_pref_sum({}) == std::vector<std::uint64_t>{0});
    check(empty.register_value(-1) == 0);
    check(empty.hash_pref_xor({-1, -1})[2] == empty.val(-1));
}
} // namespace

int main() {
    test_index();
    test_prefixes<31>();
    test_prefixes<64>();
    test_prefixes<128>();
}
