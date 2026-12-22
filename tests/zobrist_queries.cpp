#include <algorithm>
#include <cstdint>
#include <limits>
#include <random>
#include <set>
#include <stdexcept>
#include <utility>
#include <vector>

#include "../Others/ZobristHash.hpp"

namespace {
void check(bool ok) {
    if (!ok) throw std::runtime_error("Zobrist query mismatch");
}

template <class Exception = std::out_of_range, class F>
void check_throws(F f) {
    try {
        f();
    } catch (const Exception&) {
        return;
    }
    throw std::runtime_error("Zobrist query did not reject invalid input");
}

template <typename T, int Bits>
void check_distinct(const ZobristContext<T, Bits>& ctx, const std::vector<T>& a,
                    std::mt19937& rng) {
    using H = typename ZobristContext<T, Bits>::hash_type;
    const auto ids = ctx.encode(a);
    const ZobristDistinct<T, Bits> online(ctx, a);
    const auto indexed = ZobristDistinct<T, Bits>::from_ids(ctx, ids);
    check(online.size() == a.size() && indexed.size() == a.size());

    std::vector<std::pair<int, int>> ranges;
    const int n = int(a.size());
    std::vector<std::vector<H>> expected(n + 1, std::vector<H>(n + 1));
    for (int l = 0; l <= n; ++l) {
        std::set<T> seen;
        H h{};
        for (int r = l; r <= n; ++r) {
            if (r != l && seen.insert(a[r - 1]).second) h ^= ctx.val(a[r - 1]);
            expected[l][r] = h;
            check(online.get(l, r) == h);
            check(indexed.get(l, r) == h);
            ranges.emplace_back(l, r);
        }
    }
    ranges.emplace_back(0, n);
    std::shuffle(ranges.begin(), ranges.end(), rng);
    const auto offline = zobrist_distinct_queries(ctx, a, ranges);
    const auto by_id = zobrist_distinct_queries_from_ids(ctx, ids, ranges);
    check(offline.size() == ranges.size() && offline == by_id);
    for (std::size_t i = 0; i < ranges.size(); ++i) {
        const auto [l, r] = ranges[i];
        check(offline[i] == expected[l][r]);
    }
    check(zobrist_distinct_queries(ctx, a, {}).empty());
}

template <typename T>
void check_prefixes(const std::vector<T>& a, const std::vector<T>& b) {
    const PrefixSetEquality<T> exact(a, b);
    const auto ctx = ZobristContext<T>::from_seed(17, a, b);
    const auto indexed = PrefixSetEquality<T>::from_ids(ctx.encode(a), ctx.encode(b), ctx.size());
    std::set<T> left;
    for (std::size_t i = 0; i <= a.size(); ++i) {
        if (i) left.insert(a[i - 1]);
        std::set<T> right;
        for (std::size_t j = 0; j <= b.size(); ++j) {
            if (j) right.insert(b[j - 1]);
            const bool same = left.size() == right.size() &&
                std::includes(left.begin(), left.end(), right.begin(), right.end());
            check(exact.equal(i, j) == same);
            check(indexed.equal(i, j) == same);
        }
    }
}

struct Ordered {
    int x;
    bool operator<(Ordered other) const { return x < other.x; }
};

void check_invalid() {
    const auto ctx = ZobristContext<int>::dense(3, 7);
    const ZobristDistinct<int> online(ctx, {0, 1, 1});
    check_throws([&] { online.get(2, 1); });
    check_throws([&] { online.get(0, 4); });
    check_throws([&] { ZobristDistinct<int>(ctx, {3}); });
    check_throws([&] { ZobristDistinct<int>::from_ids(ctx, {-1}); });
    check_throws([&] { zobrist_distinct_queries(ctx, {1}, {{1, 0}}); });
    check_throws([&] { zobrist_distinct_queries(ctx, {1}, {{0, 2}}); });
    check_throws([&] { zobrist_distinct_queries(ctx, {1}, {{-1, 1}}); });
    check_throws([&] { zobrist_distinct_queries_from_ids(ctx, {3}, {}); });
    using Exact = PrefixSetEquality<int>;
    const Exact eq({1}, {});
    check_throws([&] { eq.equal(0, 1); });
    check_throws([&] { eq.equal(2, 0); });
    check_throws([] { Exact::from_ids({-1}, {}, 1); });
    check_throws([] { Exact::from_ids({0}, {1, 2}, 2); });
    check_throws<std::invalid_argument>([] { Exact::from_ids({}, {}, -1); });
}
} // namespace

int main() {
    std::mt19937 rng(887131);
    check_invalid();
    check_prefixes<int>({}, {});
    check_prefixes<int>({}, {4});
    check_prefixes<int>({1, 1, 2, 3}, {3, 1, 1, 2, 4});
    const std::vector<Ordered> a{{7}, {-1}, {7}, {7}, {5}}, b{{5}, {7}, {-1}, {6}};
    check_distinct(ZobristContext<Ordered, 128>::from_seed(11, a), a, rng);
    check_prefixes(a, b);
    const auto sparse = ZobristContext<int>::dense(10000, 31);
    check_distinct(sparse, {9999, 32, 32, 1, 9999, 32}, rng);
    check_distinct(sparse, {1, 1}, rng);

    // 64 個ごとの順位ブロック境界、2 の冪長、重複なしと全要素同一。
    for (int n : {0, 1, 2, 63, 64, 65, 66, 127, 128, 129, 130, 255, 256, 257}) {
        std::vector<int> v(n, 0);
        const auto ctx = ZobristContext<int, 128>::dense(n, 19);
        check_distinct(ctx, v, rng);
        for (int i = 0; i < n; ++i) v[i] = i;
        check_distinct(ctx, v, rng);
        for (int& x : v) x = int(rng() % 10) % n;
        check_distinct(ctx, v, rng);
    }

    for (int t = 0; t < 300; ++t) {
        std::vector<int> x(rng() % 34), y(rng() % 34);
        const int width = 1 + int(rng() % 18);
        for (int& v : x) v = int(rng() % width) - 8;
        for (int& v : y) v = int(rng() % (width + 1)) - 8;
        if (!x.empty() && t % 5 == 0) x.front() = std::numeric_limits<int>::min();
        if (!y.empty() && t % 5 == 0) y.front() = std::numeric_limits<int>::max();
        check_distinct(ZobristContext<int>::from_seed(rng(), x, y), x, rng);
        check_distinct(ZobristContext<int, 128>::from_seed(rng(), x, y), y, rng);
        check_prefixes(x, y);
    }
}
