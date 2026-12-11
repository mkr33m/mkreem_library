#include "../Algorithm/LargestRectangle.hpp"
#include "../Algorithm/LargestSquare.hpp"
#include "../DataStructure/Imos2D.hpp"
#include "../DataStructure/PrefixSum2D.hpp"
#include "../String/LazyGrid.hpp"
#include "../String/RollingHash2D.hpp"

#include <cassert>
#include <climits>
#include <random>
#include <set>
#include <sstream>

namespace {
using Coord = Grid<int>::Coord;

struct CopyOnly {
    int value = 0;
    CopyOnly() = default;
    CopyOnly(const CopyOnly&) = default;
    CopyOnly& operator=(const CopyOnly&) = default;
    CopyOnly(CopyOnly&&) = delete;
    CopyOnly& operator=(CopyOnly&&) = delete;
};

void check_copy_only_cells() {
    Grid<CopyOnly> g(2, 3);
    g(0, 0).value = 9;
    g.rotate_cw();
    assert(g(0, 1).value == 9);
    g.parallel_shift(1, 1);
    assert(g(1, 0).value == 9);
    g.rotate180();
    assert(g(1, 1).value == 9);

    Grid<CopyOnly> square(2, 2);
    square(0, 1).value = 9;
    square.transpose();
    assert(square(1, 0).value == 9);
}

void check_basics() {
    Grid<char> g({"abc", "d"}, '.');
    assert(g.to_strings() == (std::vector<std::string>{"abc", "d.."}));
    assert(Grid<char>({"xx", "y"}).get(1, 1) == ' ');
    Grid<int> legacy(std::vector<std::string>{"a"});
    assert(legacy.get(0, 0) == 'a');
    const auto& cg = g;
    assert(cg.size() == 6 && cg.height() == 2 && cg.width() == 3);
    assert(!g.in_bounds(-1, 0) && !g.in_bounds(0, 3) && g.in_bounds(1, 2));
    assert(g.position(g.id(1, 2)) == Coord(1, 2));
    assert(g.row(0) == (std::vector<char>{'a', 'b', 'c'}));
    assert(g.column(2) == (std::vector<char>{'c', '.'}));
    assert(g.find('.') == Coord(1, 1) && !g.find('#'));
    assert(g.find_all('.') == (std::vector<Coord>{{1, 1}, {1, 2}}));
    assert(g.count('.') == 2);
    g.replace(g(1, 1), g(0, 0));
    assert(g.to_strings() == (std::vector<std::string>{"abc", "daa"}));

    Grid<char> clean({"abc", "def"});
    assert(clean.rotated().to_strings() == (std::vector<std::string>{"cf", "be", "ad"}));
    assert(clean.rotated(-1).to_strings() == (std::vector<std::string>{"da", "eb", "fc"}));
    assert(clean.transposed().to_strings() == (std::vector<std::string>{"ad", "be", "cf"}));
    assert(clean.flipped_horizontal().to_strings() == (std::vector<std::string>{"cba", "fed"}));
    assert(clean.flipped_vertical().to_strings() == (std::vector<std::string>{"def", "abc"}));
    assert(clean.shifted(-1, 1).to_strings() == (std::vector<std::string>{"fde", "cab"}));

    std::ostringstream out;
    clean.write(out, true);
    assert(out.str() == "a b c\nd e f\n");
    std::istringstream input("x y\nz");
    Grid<char> partial(2, 2, '?');
    assert(!partial.read(input));
    assert(partial.to_strings() == (std::vector<std::string>{"xy", "z?"}));

    Grid<bool> bits(2, 2);
    std::istringstream binary("0 1 0 0");
    assert(bits.read(binary));
    bits.transpose();
    assert(bits(1, 0) && !bits(0, 1));
    bits.shift(1, 1);
    assert(bits.get(0, 1));
    LazyGrid<bool> lazy(bits);
    lazy.rotate_cw();
    lazy(0, 0) = true;
    const auto& read_only = lazy;
    assert(read_only(0, 0) && lazy.materialize()(0, 0));
    bits.fill(true);
    bits.replace(true, false);
    assert(bits.count(true) == 0);
}

void check_geometry() {
    Grid<int> g(3, 3);
    const auto near4 = g.neighbors4(0, 0);
    assert((std::vector<Coord>(near4.begin(), near4.end()) == std::vector<Coord>{{1, 0}, {0, 1}}));
    const auto near8 = g.neighbors8(1, 1);
    assert(near8.size() == 8 && near8[4] == Coord(0, 0));
    assert(g.neighbors(1, 1, {{0, 0}, {INT_MAX, 0}, {0, -1}, {0, -1}})
           == (std::vector<Coord>{{1, 1}, {1, 0}, {1, 0}}));
    const std::array<Coord, 0> none{};
    assert(g.neighbors(0, 0, none).empty());
    assert(Grid<int>::move(1, 0, {INT_MAX, 0}).first == 1LL + INT_MAX);
    assert(g.wrap(-1, 4) == Coord(2, 1));
    assert(Grid<int>(0, 2).wrap(42, -1) == Coord(0, 1));
    assert(Grid<int>::manhattan_distance({INT_MIN, 0}, {INT_MAX, 7}) == 1LL * INT_MAX - INT_MIN + 7);
    assert(Grid<int>::chebyshev_distance({INT_MIN, 0}, {INT_MAX, 7}) == 1LL * INT_MAX - INT_MIN);

    Grid<char> shape({"......", "..###.", "...#..", "....#."});
    const GridRect box = *shape.bounding_box('#');
    assert(box.top == 1 && box.bottom == 4 && box.left == 2 && box.right == 5);
    auto trimmed = shape.trimmed('.');
    assert(trimmed == shape.subgrid(box));
    assert(trimmed.pad(1, 0, 2, 1, '.') == shape);
    assert(shape.subgrid(1, 1, 0, 5) == Grid<char>(0, 5));
    assert(shape.subgrid(0, 3, 3, 3) == Grid<char>(3, 0));
    assert(!shape.bounding_box('x'));
    assert(Grid<char>(2, 3, '.').trimmed('.') == Grid<char>());
    assert(trimmed.unique_symmetries().size() == 8);
    assert(Grid<char>(2, 3, '.').unique_symmetries().size() == 2);
    const auto canonical = trimmed.canonical();
    std::set<Grid<char>> canonical_forms;
    for (const auto& other : trimmed.symmetries()) {
        canonical_forms.insert(other.canonical());
        assert(trimmed.is_symmetry_equal(other) && other.canonical() == canonical);
        assert(!(other < canonical));
    }
    assert(canonical_forms.size() == 1);
    assert(trimmed.is_rotation_equal(trimmed.rotated(2)));
    assert(!trimmed.is_rotation_equal(trimmed.flipped_horizontal()));
    assert(!trimmed.is_symmetry_equal(Grid<char>(3, 3, '#')));
    assert(trimmed.rotations()[3] == trimmed.rotated(-1));
    assert(trimmed.rotated(4) == trimmed && trimmed.transposed().transposed() == trimmed);
    assert(trimmed.flipped_vertical().flipped_vertical() == trimmed);
    assert(trimmed.flipped_horizontal().flipped_horizontal() == trimmed);

    auto shifted = shape.shifted(1, 2);
    auto cropped = shifted.subgrid(0, 2, 0, 3);
    assert(cropped.original_to_current(0, 0) == Coord(0, 0) && cropped.offset_j() == 0);
    auto padded = shifted.pad(1, 1, 1, 1, '.');
    assert(padded.current_to_original(2, 3) == Coord(2, 3) && padded.offset_i() == 0);
    shifted.trim('.');
    assert(shifted.original_to_current(0, 0) == Coord(0, 0) && shifted.offset_j() == 0);

    LazyGrid<char> lazy(shape.shifted(1, 2));
    assert(lazy.current_to_original(1, 2) == Coord(1, 2));
    assert(lazy.materialize() == shape.shifted(1, 2));
}

int wrap(long long x, int n) {
    if (n == 0) return 0;
    return static_cast<int>((x % n + n) % n);
}

void check_transforms(std::mt19937& rng) {
    for (int original_h = 0; original_h <= 6; ++original_h) {
        for (int original_w = 0; original_w <= 6; ++original_w) {
            int h = original_h, w = original_w;
            Grid<int> g(h, w);
            for (int i = 0; i < h; ++i) {
                for (int j = 0; j < w; ++j) g.set(i, j, i * original_w + j);
            }
            LazyGrid<int> lazy(g);
            auto naive = g.get_data();
            Coord offset{};
            for (int step = 0; step < 120; ++step) {
                const auto op = rng() % 8;
                const long long shifts[] = {0, -1, 4, LLONG_MIN, LLONG_MAX, static_cast<long long>(rng())};
                const auto di = shifts[rng() % 6], dj = shifts[rng() % 6];
                const bool swaps_axes = op == 0 || op == 2 || op == 3;
                const int nh = swaps_axes ? w : h, nw = swaps_axes ? h : w;
                auto move = [&](int i, int j) -> Coord {
                    switch (op) {
                        case 0: return {w - 1 - j, i};
                        case 1: return {h - 1 - i, w - 1 - j};
                        case 2: return {j, h - 1 - i};
                        case 3: return {j, i};
                        case 4: return {i, w - 1 - j};
                        case 5: return {h - 1 - i, j};
                        case 6: return {wrap(i + di % h, h), wrap(j + dj % w, w)};
                        default: return {i, j};
                    }
                };
                auto apply = [&](auto& grid) {
                    switch (op) {
                        case 0: grid.rotate90(); break;
                        case 1: grid.rotate180(); break;
                        case 2: grid.rotate270(); break;
                        case 3: grid.transpose(); break;
                        case 4: grid.left_right_flip(); break;
                        case 5: grid.upside_down(); break;
                        case 6: grid.shift(di, dj); break;
                        default: grid.parallel_shift(0, 0);
                    }
                };
                // Track the old offset independently as the displacement between two points.
                if (op < 6) {
                    const auto [oi, oj] = move(0, 0);
                    const auto [ni, nj] = move(offset.first, offset.second);
                    offset = {wrap(ni - oi, nh), wrap(nj - oj, nw)};
                } else if (op == 6 && h && w) {
                    offset = move(offset.first, offset.second);
                }
                std::vector<std::vector<int>> expected(nh, std::vector<int>(nw));
                for (int i = 0; i < h; ++i) {
                    for (int j = 0; j < w; ++j) {
                        const auto [ni, nj] = move(i, j);
                        expected[ni][nj] = naive[i][j];
                    }
                }
                naive = std::move(expected);
                h = nh;
                w = nw;
                apply(g);
                apply(lazy);
                const auto materialized = lazy.materialize();
                assert(g.height() == h && g.width() == w && g.get_data() == naive);
                assert(g == materialized);
                assert(Coord(g.offset_i(), g.offset_j()) == offset);
                assert(Coord(materialized.offset_i(), materialized.offset_j()) == offset);
                for (int i = 0; i < h; ++i) {
                    for (int j = 0; j < w; ++j) {
                        const Coord original{naive[i][j] / original_w, naive[i][j] % original_w};
                        assert(g.current_to_original(i, j) == original);
                        assert(materialized.current_to_original(i, j) == original);
                        assert(g.original_to_current(original.first, original.second) == Coord(i, j));
                        assert(lazy.original_to_current(original.first, original.second) == Coord(i, j));
                    }
                }
                if (h && w && step % 11 == 0) {
                    const int i = rng() % h, j = rng() % w;
                    lazy(i, j) = -1;
                    assert(lazy.get(i, j) == -1);
                    lazy.set(i, j, g.get(i, j));
                }
            }
        }
    }
}

void check_algorithms(std::mt19937& rng) {
    for (int trial = 0; trial < 250; ++trial) {
        const int h = rng() % 7, w = rng() % 7;
        const auto take = [&](int n) { return static_cast<int>(rng() % (n + 1)); };
        const auto random_box = [&] {
            int i = take(h), ni = take(h), j = take(w), nj = take(w);
            return GridRect{std::min(i, ni), std::max(i, ni), std::min(j, nj), std::max(j, nj)};
        };
        Imos2D<long long> imos(h, w);
        std::vector<std::vector<long long>> values(h, std::vector<long long>(w));
        for (int update = 0; update < 20; ++update) {
            const auto rect = random_box();
            const long long x = (take(10) - 5) * 1'000'000'000LL;
            imos.add(rect, x);
            for (int i = rect.top; i < rect.bottom; ++i) {
                for (int j = rect.left; j < rect.right; ++j) values[i][j] += x;
            }
            if (update % 4 == 0) assert(imos.build() == values);
        }
        assert(imos.build() == values && imos.build() == values);
        PrefixSum2D<long long> prefix(h, w, [&](int i, int j) { return values[i][j]; });

        std::vector<std::string> image(h, std::string(w, '\0'));
        for (auto& row : image) {
            for (char& cell : row) cell = static_cast<char>(take(2) * 127);
        }
        const auto byte = [&](int i, int j) { return image[i][j]; };
        RollingHash2D hash(h, w, byte);

        long long max_rectangle = 0, max_square = 0;
        auto allowed = [&](int i, int j) { return image[i][j] != '\0'; };
        const auto verify_shape = [&](GridRect rect) {
            assert(rect.in_bounds(h, w));
            for (int i = rect.top; i < rect.bottom; ++i) {
                for (int j = rect.left; j < rect.right; ++j) assert(allowed(i, j));
            }
        };
        for (int top = 0; top <= h; ++top) {
            for (int bottom = top; bottom <= h; ++bottom) {
                for (int left = 0; left <= w; ++left) {
                    for (int right = left; right <= w; ++right) {
                        long long sum = 0;
                        bool all_allowed = true;
                        for (int i = top; i < bottom; ++i) {
                            for (int j = left; j < right; ++j) {
                                sum += values[i][j];
                                all_allowed = all_allowed && allowed(i, j);
                            }
                        }
                        const GridRect rect{top, bottom, left, right};
                        assert(prefix.sum(rect) == sum);
                        if (all_allowed) {
                            max_rectangle = std::max(max_rectangle, rect.area());
                            if (rect.height() == rect.width()) max_square = std::max(max_square, rect.area());
                        }
                        RollingHash2D small(rect.height(), rect.width(),
                            [&](int i, int j) { return image[top + i][left + j]; });
                        assert(hash.get(rect) == small.get(0, rect.height(), 0, rect.width()));
                    }
                }
            }
        }
        const auto rectangle = largest_rectangle(h, w, allowed);
        const auto square = largest_square(h, w, allowed);
        verify_shape(rectangle);
        verify_shape(square);
        assert(rectangle.area() == max_rectangle);
        assert(square.area() == max_square && square.height() == square.width());

        const auto pattern_box = random_box();
        const int ph = pattern_box.height(), pw = pattern_box.width();
        RollingHash2D pattern(ph, pw, [&](int i, int j) {
            return image[pattern_box.top + i][pattern_box.left + j];
        });
        std::vector<Coord> expected;
        for (int i = 0; i + ph <= h; ++i) {
            for (int j = 0; j + pw <= w; ++j) {
                bool equal = true;
                for (int r = 0; r < ph; ++r) {
                    for (int c = 0; c < pw; ++c) {
                        equal = equal && image[i + r][j + c] == image[pattern_box.top + r][pattern_box.left + c];
                    }
                }
                if (equal) expected.emplace_back(i, j);
            }
        }
        assert(hash.find_all(pattern) == expected);
    }

    const std::vector<std::vector<bool>> bits{{true, true}, {true, false}};
    assert(largest_rectangle(bits).area() == 2);
    assert(largest_square(bits).area() == 1);
    const std::vector<std::vector<int>> data{{1, 2}, {3, 4}};
    assert(PrefixSum2D<long long>(data).sum(0, 2, 0, 2) == 10);
    assert(PrefixSum2D(data).sum(1, 2, 0, 2) == 7);
    assert(RollingHash2D({"a"}).find_all(RollingHash2D({"ab"})).empty());
}
} // namespace

int main() {
    std::mt19937 rng(0xDECAFBAD);
    check_copy_only_cells();
    check_basics();
    check_geometry();
    check_transforms(rng);
    check_algorithms(rng);
}
