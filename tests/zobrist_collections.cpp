#include "../Others/ZobristHash.hpp"

#include <cstdint>
#include <limits>
#include <random>
#include <set>
#include <stdexcept>
#include <type_traits>
#include <vector>

namespace {
void check(bool ok) {
    if (!ok) throw std::runtime_error("Zobrist collection mismatch");
}

template <class Error, class F>
void expect_error(F f) {
    try {
        f();
    } catch (const Error&) {
        return;
    }
    throw std::runtime_error("expected exception");
}

template <int Bits, bool Multi>
void test_collection() {
    using Context = ZobristContext<int, Bits>;
    using Collection = std::conditional_t<Multi, ZobristMultiSet<int, Bits>, ZobristSet<int, Bits>>;
    using Reference = std::conditional_t<Multi, std::multiset<int>, std::set<int>>;
    using Hash = typename Context::hash_type;
    const std::vector<int> init{-7, 9, -7};
    auto ctx = Context::from_seed(8011, init);
    Collection c(ctx, init);
    check(c.count(-7) == (Multi ? 2u : 1u) && c.distinct_size() == 2);
    check(!c.contains(42) && !c.erase(42));
    expect_error<std::out_of_range>([&] { c.insert(42); });
    expect_error<std::out_of_range>([&] { c.replace(9, 42); });
    expect_error<std::out_of_range>([&] { c.count_id(-1); });
    expect_error<std::out_of_range>([&] { c.erase_id(ctx.size()); });
    check(c.count(9) == 1);

    const std::vector<int> keys{-7, 9, 0, 17, -1000000000, 1000000000, 42};
    for (int x : keys) ctx.register_value(x);
    check(!c.contains_id(ctx.id(42)) && c.replace(9, 42));
    check(c.replace(42, -7) && c.distinct_size() == 1);
    check(c.count(-7) == (Multi ? 3u : 1u));
    c.clear();
    check(c.empty() && c.hash() == Hash{});

    std::mt19937 rng(12431);
    Reference ref;
    for (int step = 0; step < 4000; ++step) {
        const int a = keys[rng() % keys.size()], b = keys[rng() % keys.size()];
        const int n = rng() % 6, k = Multi ? n : int(n > 0);
        const bool ids = rng() & 1;
        const int x = ctx.id(a), y = ctx.id(b);
        const auto before = ref;
        const int op = rng() % 3;
        bool changed;
        if (op == 0) {
            changed = ids ? c.insert_id(x, n) : c.insert(a, n);
            for (int i = 0; i < k; ++i) ref.insert(a);
        } else {
            if (op == 1) changed = ids ? c.erase_id(x, n) : c.erase(a, n);
            else changed = ids ? c.replace_id(x, y, n) : c.replace(a, b, n);
            if (int(ref.count(a)) >= k) {
                for (int i = 0; i < k; ++i) ref.erase(ref.find(a));
                if (op == 2) for (int i = 0; i < k; ++i) ref.insert(b);
            }
        }
        check(changed == (ref != before));
        check(c.size() == ref.size() && c.empty() == ref.empty());
        Hash hash{};
        std::vector<std::uint64_t> freq(ctx.size());
        for (int value : ref) {
            ++freq[ctx.id(value)];
            if constexpr (Multi) hash += ctx.val(value);
            else hash ^= ctx.val(value);
        }
        int distinct = 0;
        for (int value : keys) {
            const int id = ctx.id(value);
            distinct += freq[id] > 0;
            check(c.count(value) == freq[id] && c.count_id(id) == freq[id]);
            check(c.contains(value) == (freq[id] > 0) && c.contains_id(id) == (freq[id] > 0));
        }
        check(c.hash() == hash && c.distinct_size() == distinct);
    }

    c.clear();
    constexpr auto limit = std::numeric_limits<std::uint64_t>::max();
    check(c.insert(9, limit));
    if constexpr (Multi) {
        expect_error<std::overflow_error>([&] { c.insert(-7); });
        expect_error<std::overflow_error>([&] { c.insert(9); });
        check(c.hash() == Hash{} - ctx.val(9) && c.size() == limit && c.count(-7) == 0);
    } else {
        check(c.size() == 1 && !c.insert(9, limit));
    }
    check(c.replace(9, -7, limit) && c.erase(-7, limit));
    check(c.empty() && c.distinct_size() == 0 && c.hash() == Hash{});
}
} // namespace

int main() {
    test_collection<64, false>();
    test_collection<64, true>();
    test_collection<128, false>();
    test_collection<128, true>();
}
