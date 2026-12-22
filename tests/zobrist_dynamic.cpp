#include "../Others/DynamicZobristHash.hpp"

#include <algorithm>
#include <cstddef>
#include <random>
#include <stdexcept>
#include <vector>

namespace {

void check(bool ok) {
    if (!ok) throw std::runtime_error("dynamic Zobrist hash mismatch");
}

template <typename Error, typename F>
void expect_error(F f) {
    try {
        f();
    } catch (const Error&) {
        return;
    }
    throw std::runtime_error("expected exception");
}

template <int Bits>
void test_dynamic() {
    using Context = ZobristContext<int, Bits>;
    using Dynamic = DynamicZobristHash<int, Bits>;
    using Board = ZobristBoard<int, Bits>;
    using Hash = typename Context::hash_type;
    using RangeError = std::out_of_range;

    const std::vector<int> alphabet{-1000000000, -7, 0, 3, 99, 1000000000};
    const auto ctx = Context::from_seed(12345, alphabet);
    const auto other = Context::from_seed(54321, alphabet);
    Dynamic empty(ctx, {});
    Board vacant(ctx, {});
    check(empty.size() == 0 && vacant.size() == 0);
    check(empty.get(0, 0) == Hash{} && empty.parity(0, 0) == Hash{});
    check(empty.equal(0, 0, 0, 0) && vacant.hash() == Hash{});
    expect_error<RangeError>([&] { empty.set(0, 0); });
    expect_error<RangeError>([&] { vacant.swap_positions(0, 0); });
    expect_error<RangeError>([&] { Dynamic::from_ids(ctx, {-1}); });
    expect_error<RangeError>([&] { Board::from_ids(ctx, {int(ctx.size())}); });
    expect_error<std::invalid_argument>([&] { empty.equal(0, 0, Dynamic(other, {}), 0, 0); });

    const std::vector<int> sample{3, 0, 0, 3};
    auto initial = Dynamic::from_ids(ctx, ctx.encode(sample));
    auto board = Board::from_ids(ctx, ctx.encode(sample));
    check(initial.equal(0, 2, 2, 4));
    check(initial.parity(0, 4) == Hash{} && initial.parity(1, 3) == Hash{});
    check(!initial.equal(0, 0, 1, 3));
    check(board.preview_swap(0, 1) != board.hash());
    check(board.preview_swap(0, 3) == board.hash());
    expect_error<RangeError>([&] { initial.get(3, 2); });
    expect_error<RangeError>([&] { initial.parity(0, 5); });
    expect_error<RangeError>([&] { initial.equal(0, 0, 0, 5); });
    expect_error<RangeError>([&] { initial.set_id(0, -1); });
    expect_error<RangeError>([&] { initial.swap_positions(4, 1); });
    expect_error<RangeError>([&] { board.preview_set_id(0, -1); });
    expect_error<RangeError>([&] { board.set_id(1, int(ctx.size())); });
    expect_error<RangeError>([&] { board.preview_swap(1, 4); });
    check(initial.equal(0, 4, Dynamic(ctx, sample), 0, 4));
    check(board.hash() == Board(ctx, sample).hash());

    // 共通祖先の添字 7 が配列外にある場合、右の更新は添字 4 で止まる。
    Dynamic tail(ctx, {0, 0, 0, 0, 3});
    tail.swap_positions(0, 4);
    check(tail.get(0, 1) == ctx.val(3) && tail.get(4, 5) == ctx.val(0));

    // 値と ID の取り違え、同値への更新、二冪前後の長さも検査する。
    std::mt19937 rng(1234567);
    auto random_value = [&] { return alphabet[rng() % alphabet.size()]; };
    for (std::size_t n = 1; n <= 65; ++n) {
        std::vector<int> a(n);
        std::generate(a.begin(), a.end(), random_value);
        const std::vector<int> b(a.rbegin(), a.rend());
        Dynamic d(ctx, a);
        Board state(ctx, a);
        const auto ref = Dynamic::from_ids(ctx, ctx.encode(b));
        check(d.size() == n && state.size() == n && d.equal(0, n, ref, 0, n));

        auto verify_range = [&](std::size_t l, std::size_t r) {
            Hash sum{}, parity{};
            for (std::size_t i = l; i < r; ++i) {
                const auto key = ctx.val_id(ctx.id(a[i]));
                sum += key;
                parity ^= key;
            }
            check(d.get(l, r) == sum && d.parity(l, r) == parity);
        };
        for (std::size_t l = 0; l <= n; ++l) {
            for (std::size_t r = l; r <= n; ++r) verify_range(l, r);
        }
        for (int step = 0; step < 150; ++step) {
            const std::size_t i = rng() % n, j = rng() % n;
            const auto before = state.hash();
            Hash preview{};
            if (step % 3 == 0) {
                preview = state.preview_swap(i, j);
                check(state.hash() == before && state.id_at(i) == ctx.id(a[i]));
                state.swap_positions(i, j);
                d.swap_positions(i, j);
                std::swap(a[i], a[j]);
            } else {
                const int x = random_value();
                const int id = ctx.id(x);
                preview = state.preview_set(i, x);
                check(preview == state.preview_set_id(i, id));
                check(state.hash() == before && state.id_at(i) == ctx.id(a[i]));
                if (step % 3 == 1) {
                    state.set(i, x);
                    d.set(i, x);
                } else {
                    state.set_id(i, id);
                    d.set_id(i, id);
                }
                a[i] = x;
            }

            Hash expected{};
            for (std::size_t k = 0; k < n; ++k) {
                const int id = ctx.id(a[k]);
                check(d.id_at(k) == id && state.id_at(k) == id);
                expected ^= ctx.position_key(k, id);
            }
            check(state.hash() == expected && preview == expected);
            verify_range(0, n);
            verify_range(i, i + 1);
            const std::size_t len = rng() % (n + 1);
            const std::size_t l = rng() % (n + 1 - len), L = rng() % (n + 1 - len);
            verify_range(l, l + len);
            auto same_multiset = [&](const std::vector<int>& values) {
                return std::is_permutation(a.begin() + l, a.begin() + (l + len), values.begin() + L);
            };
            check(d.equal(l, l + len, L, L + len) == same_multiset(a));
            check(d.equal(l, l + len, ref, L, L + len) == same_multiset(b));
        }
    }
}

} // namespace

int main() {
    test_dynamic<64>();
    test_dynamic<128>();
}
