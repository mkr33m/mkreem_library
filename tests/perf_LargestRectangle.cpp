#include "../Algorithm/LargestRectangle.hpp"

#include <chrono>
#include <climits>
#include <cstdint>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
using Board = std::vector<std::string>;

GridRect brute_force(const Board& board, int h, int w) {
    GridRect best;
    // The first maximum wins. At a fixed bottom and right the tallest bar closes first.
    for (int bottom = 1; bottom <= h; ++bottom) {
        for (int right = 1; right <= w; ++right) {
            for (int top = 0; top < bottom; ++top) {
                for (int left = 0; left < right; ++left) {
                    const GridRect rect{top, bottom, left, right};
                    bool valid = true;
                    for (int i = top; i < bottom; ++i) {
                        for (int j = left; j < right; ++j) {
                            if (!board[i][j]) valid = false;
                        }
                    }
                    if (valid && rect.area() > best.area()) best = rect;
                }
            }
        }
    }
    return best;
}

void check(const Board& board, int h, int w) {
    const GridRect expected = brute_force(board, h, w);
    auto verify = [&](GridRect rect) {
        if (rect.area() != expected.area() || rect.top != expected.top ||
            rect.bottom != expected.bottom || rect.left != expected.left ||
            rect.right != expected.right)
            throw std::runtime_error("wrong maximum rectangle");
    };
    int calls = 0;
    verify(largest_rectangle(h, w, [&](int i, int j) {
        if (i < 0 || i >= h || j < 0 || j >= w || i * w + j != calls)
            throw std::runtime_error("wrong predicate order");
        ++calls;
        return board[i][j];
    }));
    if (calls != h * w) throw std::runtime_error("wrong predicate count");
    verify(largest_rectangle(board));
    verify(largest_rectangle(board, [](char cell) { return cell == 1; }));
}

void test_boards() {
    auto never = [](int, int) -> bool { throw std::runtime_error("unexpected call"); };
    for (auto rect : {largest_rectangle(0, INT_MAX, never), largest_rectangle(INT_MAX, 0, never)}) {
        if (rect.top || rect.bottom || rect.left || rect.right)
            throw std::runtime_error("nonempty result for zero dimension");
    }

    struct Stop {};
    int calls = 0;
    try {
        largest_rectangle(3, 4, [&](int i, int j) {
            ++calls;
            if (i == 1 && j == 2) throw Stop{};
            return j != 1;
        });
        throw std::runtime_error("missing predicate exception");
    } catch (const Stop&) {
        if (calls != 7) throw std::runtime_error("wrong exception position");
    }

    // The last row pushes heights 1 through 256. The sentinel closes the
    // 129-by-128 maximum before the equally large 128-by-129 rectangle.
    const auto stairs = largest_rectangle(256, 256, [](int i, int j) { return i + j >= 255; });
    if (stairs.top != 127 || stairs.bottom != 256 || stairs.left != 128 || stairs.right != 256)
        throw std::runtime_error("wrong staircase rectangle");

    for (int h = 0; h <= 4; ++h) {
        for (int w = 0; w <= 4; ++w) {
            Board board(h, std::string(w, 0));
            for (unsigned mask = 0; mask < (1u << (h * w)); ++mask) {
                for (int i = 0; i < h; ++i) {
                    for (int j = 0; j < w; ++j) board[i][j] = (mask >> (i * w + j)) & 1;
                }
                check(board, h, w);
            }
        }
    }
    std::mt19937 rng(73129);
    for (int trial = 0; trial < 1000; ++trial) {
        const int h = 1 + rng() % 10, w = 1 + rng() % 10;
        const unsigned density = rng() % 101;
        Board board(h, std::string(w, 0));
        for (auto& row : board) {
            for (auto& cell : row) cell = rng() % 100 < density;
        }
        check(board, h, w);
    }
}

// Build against each header with -std=c++17 -O2. Only --bench runs the timings.
template<typename Row = std::string, typename Cell>
void benchmark(const char* name, int h, int w, Cell cell) {
    using Grid = std::vector<Row>;
    std::vector<Grid> boards(4, Grid(h, Row(w, 0)));
    for (auto& board : boards) {
        for (int i = 0; i < h; ++i) {
            for (int j = 0; j < w; ++j) board[i][j] = cell(i, j);
        }
    }
    std::uint64_t checksum = 0;
    const auto start = std::chrono::steady_clock::now();
    for (const auto& board : boards) {
        const auto rect = largest_rectangle(board);
        for (int x : {rect.top, rect.bottom, rect.left, rect.right}) checksum = checksum * 1000003 + x;
    }
    const auto elapsed = std::chrono::steady_clock::now() - start;
    std::cout << name << ' ' << std::chrono::duration<double, std::milli>(elapsed).count()
              << " ms " << checksum << '\n';
}
} // namespace

int main(int argc, char** argv) {
    if (argc == 2 && std::string(argv[1]) == "--bench") {
        std::mt19937 rng(73129);
        auto random_cell = [&](int, int) { return rng() & 1; };
        benchmark("full", 1024, 1024, [](int, int) { return true; });
        benchmark("checkerboard", 1024, 1024, [](int i, int j) { return (i + j) % 2; });
        benchmark("random", 1024, 1024, random_cell);
        benchmark("wide-random", 16, 65536, random_cell);
        benchmark("sparse", 1024, 1024, [&](int, int) { return rng() % 10 == 0; });
        benchmark("dense", 1024, 1024, [&](int, int) { return rng() % 10 != 0; });
        benchmark<std::vector<int>>("random-int", 1024, 1024, random_cell);
    } else {
        test_boards();
    }
}
