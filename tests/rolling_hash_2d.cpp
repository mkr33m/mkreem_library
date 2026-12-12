#include "../String/DynamicRollingHash2D.hpp"

#include <climits>
#include <set>

namespace {
using Matrix = std::vector<std::string>;

Matrix transform(Matrix a, int k) {
    if (k == 4 || k == 7) for (auto& row : a) std::reverse(row.begin(), row.end());
    if (k == 5 || k == 7) std::reverse(a.begin(), a.end());
    if (k >= 6) {
        Matrix b(a[0].size(), std::string(a.size(), 0));
        for (std::size_t i = 0; i < a.size(); ++i)
            for (std::size_t j = 0; j < a[i].size(); ++j) b[j][i] = a[i][j];
        return b;
    }
    if (k < 4) {
        while (k--) {
            Matrix b(a[0].size(), std::string(a.size(), 0));
            for (std::size_t i = 0; i < a.size(); ++i)
                for (std::size_t j = 0; j < a[i].size(); ++j) b[a[i].size() - 1 - j][i] = a[i][j];
            a.swap(b);
        }
    }
    return a;
}

template<int K>
void verify_grid() {
    using Static = BasicRollingHash2D<char, K>;
    using Dynamic = BasicDynamicRollingHash2D<char, K>;
    std::mt19937 gen(64566);
    const auto ctx = RollingHash2DContext<K>::from_seed(93);
    auto rnd = [&](int n) { return static_cast<int>(gen() % n); };
    for (int h = 0; h <= 8; ++h) {
        for (int w = 0; w <= 9; ++w) {
            Matrix rows(h, std::string(w, 0));
            for (auto& row : rows) for (char& c : row) c = static_cast<char>(rnd(3) * 127);
            int calls = 0;
            auto cell = [&](int i, int j) { ++calls; return rows[i][j]; };
            Static s(h, w, cell, ctx);
            s.prepare_all();
            assert(calls == h * w);
            Dynamic d(h, w, cell, ctx);
            assert(s.value() == d.value());
            auto box = [&] {
                int a = rnd(h + 1), b = rnd(h + 1), c = rnd(w + 1), e = rnd(w + 1);
                return GridRect{std::min(a, b), std::max(a, b), std::min(c, e), std::max(c, e)};
            };
            for (int it = 0; it < 100; ++it) {
                const auto r = box();
                const int a = rnd(h + 1), b = rnd(w + 1);
                assert(s.concat_horizontal(s.value({0, h, 0, b}), s.value({0, h, b, w})) == s.value());
                assert(s.concat_vertical(s.value({0, a, 0, w}), s.value({a, h, 0, w})) == s.value());
                assert(d.equal(s, r, r));
                assert(d.get(r) == d.get(r.top, r.bottom, r.left, r.right));
                Matrix part;
                for (int i = r.top; i < r.bottom; ++i) part.push_back(rows[i].substr(r.left, r.width()));
                for (int k = 0; k < 8; ++k) {
                    const auto v = s.value(r, static_cast<HashTransform>(k));
                    const bool swap = k == 1 || k == 3 || k >= 6;
                    assert(v.height == (swap ? r.width() : r.height()));
                    assert(v.width == (swap ? r.height() : r.width()));
                    if (!r.area()) {
                        assert(v.hash == typename Static::hash_type{});
                        continue;
                    }
                    const auto expected = Static(transform(part, k), ctx).value();
                    assert(v == expected);
                    if (k < 4) assert(s.get_rotated(r, k - 4) == expected.hash);
                    if (k == 4) assert(s.get_flipped_horizontal(r) == expected.hash);
                    if (k == 5) assert(s.get_flipped_vertical(r) == expected.hash);
                }
                if (r.area() && it < 16) {
                    const Static pattern(part, ctx);
                    std::set<std::pair<int, int>> matches;
                    for (int k = 0; k < 8; ++k) {
                        const auto needle = transform(part, k);
                        const int ph = static_cast<int>(needle.size()), pw = static_cast<int>(needle[0].size());
                        for (int i = 0; i + ph <= h; ++i) {
                            for (int j = 0; j + pw <= w; ++j) {
                                bool ok = true;
                                for (int x = 0; x < ph; ++x)
                                    if (rows[i + x].compare(j, pw, needle[x]) != 0) ok = false;
                                if (ok) matches.emplace(i, j);
                            }
                        }
                        if (k == 3 || k == 7) {
                            const auto found = s.find_all_transformed(pattern, k == 7);
                            assert(found == decltype(found)(matches.begin(), matches.end()));
                        }
                    }
                }
            }
            for (int it = 0; it < 300 && h && w; ++it) {
                const int i = rnd(h), j = rnd(w);
                rows[i][j] = static_cast<char>(gen());
                d.set(i, j, rows[i][j]);
                const Static actual(rows, ctx);
                assert(d.value() == actual.value());
                const auto r = box();
                assert(d.value(r) == actual.value(r));
                const auto t = box();
                assert(d.equal(r, t) == actual.equal(r, t));
            }
        }
    }
}
} // namespace

void test_rolling_hash_2d() {
    verify_grid<1>();
    verify_grid<2>();
    verify_grid<3>();
    static_assert(std::is_same_v<decltype(&RollingHash2D::height), int (RollingHash2D::*)() const>);
    const RollingHash2D a({"abcdef", "ghijkl"});
    assert(a.get({0, 2, 0, 6}, HashTransform::Identity) == a.get(0, 2, 0, 6));
    assert(a.find_all_transformed(RollingHash2D(std::vector<std::string>{})).size() == 21);
    const RollingHash2D b(1, 1, [](int, int) { return 257; });
    assert(b.all_hash() == 2);
    struct Byte { explicit operator unsigned char() const { return 255; } };
    assert(RollingHash2D(1, 1, [](int, int) { return Byte{}; }).all_hash() == 256);
    bool too_large = false;
    try {
        RollingHash2D impossible(INT_MAX, INT_MAX, [](int, int) { return 0; });
    } catch (const std::length_error&) { too_large = true; }
    assert(too_large);
    std::vector<std::vector<long long>> g{{LLONG_MIN, -1}, {0, LLONG_MAX}};
    BasicDynamicRollingHash2D<long long, 2> d(g);
    g[0][1] = (1LL << 61) - 1;
    d.set(0, 1, g[0][1]);
    using IntGrid = SequenceRollingHash2D<long long, 2>;
    assert(d.value() == IntGrid(g).value());
    assert(!d.equal({0, 1, 1, 2}, {1, 2, 0, 1}));
    bool rejected = false;
    try {
        RollingHash2DContext<> bad(RollingHashContext<>(999), RollingHashContext<>(999));
    } catch (const std::invalid_argument&) { rejected = true; }
    assert(rejected);
}
