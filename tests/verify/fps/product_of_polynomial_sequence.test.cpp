// verification-helper: PROBLEM https://judge.yosupo.jp/problem/product_of_polynomial_sequence
#include "../../../Math/FormalPowerSeries.hpp"
#include "io.hpp"
#include <cstdlib>
#include <memory>

int main() {
    SeriesIO io;
    int n;
    if (!io.stream.read(n)) return 1;
    Poly::Product acc;
    // 各因子の次数と定数項に 2n 語、それ以外の係数は次数の総和（上限 500000）だけ必要。
    std::unique_ptr<std::uint32_t[]> raw(new std::uint32_t[2 * n + 500000]);
    int pos = 0, end = 0;
    // 未読の各多項式には次数と定数項が必ずあるので、その分まで一括で読む。
    auto ensure = [&](int count, int rest) {
        if (pos + count <= end) return;
        const int next = pos + count + 2 * rest;
        if (!io.stream.read_n(raw.get() + end, next - end)) std::abort();
        end = next;
    };
    for (int i = 0; i < n; ++i) {
        ensure(2, n - i - 1);
        int d = raw[pos++];
        ensure(d + 1, n - i - 1);
        acc.push_reduced(raw.get() + pos, d + 1);
        pos += d + 1;
    }
    io.write(acc.finish());
}
