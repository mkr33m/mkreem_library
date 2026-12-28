// verification-helper: PROBLEM https://judge.yosupo.jp/problem/sum_of_floor_of_linear
#include "../../../Math/floor_sum.hpp"
#include "../../../Others/FastIO.hpp"

#include <algorithm>
#include <vector>

int main() {
    FastIO io;
    int t;
    if (!io.read(t)) return 1;
    std::vector<unsigned> input;
    while (t > 0) {
        const int count = std::min(t, 1024);
        input.resize(4 * count);
        if (!io.read(input)) return 1;
        for (int i = 0; i < 4 * count; i += 4) {
            io.write(math::floor_sum(input[i], input[i + 1], input[i + 2], input[i + 3]));
        }
        t -= count;
    }
}
