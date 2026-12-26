#include "../Algorithm/LargestSquare.hpp"

#include <algorithm>
#include <chrono>
#include <climits>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
void check(bool ok) {
    if (!ok) throw std::runtime_error("largest_square mismatch");
}

void check_rect(GridRect actual, GridRect expected) {
    check(actual.top == expected.top && actual.bottom == expected.bottom &&
          actual.left == expected.left && actual.right == expected.right);
}

using Board = std::vector<std::string>;

GridRect brute(const Board& rows, int h, int w) {
    // 同じ辺長なら左上の行、列の順に最初の正方形を選ぶ。
    for (int side = std::min(h, w); side > 0; --side) {
        for (int i = 0; i + side <= h; ++i) {
            for (int j = 0; j + side <= w; ++j) {
                bool ok = true;
                for (int y = i; y < i + side && ok; ++y) {
                    for (int x = j; x < j + side; ++x) {
                        if (!rows[y][x]) {
                            ok = false;
                            break;
                        }
                    }
                }
                if (ok) return {i, i + side, j, j + side};
            }
        }
    }
    return {};
}

struct Flag {
    bool value;
    explicit operator bool() const { return value; }
};

void compare(const Board& rows, int h, int w) {
    const GridRect expected = brute(rows, h, w);
    int calls = 0;
    check_rect(largest_square(h, w, [&](int i, int j) {
        check(calls < h * w && i == calls / w && j == calls % w);
        ++calls;
        return Flag{rows[i][j] != 0};
    }), expected);
    check(calls == h * w);
    calls = 0;
    check_rect(largest_square(rows, [&](const char& cell) {
        check(calls < h * w && &cell == &rows[calls / w][calls % w]);
        ++calls;
        return cell ? -3 : 0;
    }), expected);
    check(calls == h * w);
    check_rect(largest_square(rows), expected);
}

void regression() {
    const auto unused = [](int, int) { check(false); return true; };
    check_rect(largest_square(0, INT_MAX, unused), {});
    check_rect(largest_square(INT_MAX, 0, unused), {});
    for (int h = 0; h <= 4; ++h) {
        for (int w = 0; w <= 4; ++w) {
            Board rows(h, std::string(w, 0));
            for (int mask = 0; mask < (1 << (h * w)); ++mask) {
                for (int i = 0; i < h; ++i) {
                    for (int j = 0; j < w; ++j) rows[i][j] = (mask >> (i * w + j)) & 1;
                }
                compare(rows, h, w);
            }
        }
    }
    std::mt19937 rng(12345);
    for (int t = 0; t < 2000; ++t) {
        const int h = 1 + rng() % 12, w = 1 + rng() % 16;
        const unsigned percent = rng() % 101;
        Board rows(h, std::string(w, 0));
        for (auto& row : rows) {
            for (char& cell : row) cell = rng() % 100 < percent;
        }
        compare(rows, h, w);
    }
    compare(Board(3, std::string(4097, 1)), 3, 4097);
}

void benchmark(int h, int w, int percent) {
    std::mt19937 rng(12345);
    std::vector<std::vector<int>> tiles(h, std::vector<int>(w, 1));
    for (auto& row : tiles) {
        std::fill_n(row.begin(), w * percent / 100, 0);
        if (percent == 50) std::shuffle(row.begin(), row.end(), rng);
    }
    using Clock = std::chrono::steady_clock;
    long long checksum = 0;
    const auto start = Clock::now();
    for (int k = 0; k < 4; ++k) {
        const auto r = largest_square(tiles, [](int cell) { return cell == 0; });
        checksum += r.area() + 31LL * r.top + r.left;
    }
    const auto elapsed = std::chrono::duration<double, std::milli>(Clock::now() - start);
    std::cout << h << 'x' << w << " allowed=" << percent << "% ms=" << elapsed.count()
              << " checksum=" << checksum << '\n';
}
} // namespace

int main(int argc, char** argv) {
    if (argc == 1) {
        regression();
    } else if (argc == 2 && std::string(argv[1]) == "--bench") {
        for (int percent : {0, 50, 100}) {
            benchmark(2048, 2048, percent);
            benchmark(64, 65536, percent);
        }
    } else {
        return 1;
    }
}
