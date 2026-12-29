// verification-helper: PROBLEM https://judge.yosupo.jp/problem/product_of_polynomial_sequence
#include "../../../Math/FormalPowerSeries.hpp"
#include "io.hpp"
#include <cstdlib>

int main() {
    SeriesIO io;
    int n;
    if (!io.stream.read(n)) return 1;
    Poly::Product acc;
    std::vector<std::uint32_t> raw;
    int pos = 0;
    // 未読の各多項式には次数と定数項が必ずあるので、その分まで一括で読む。
    auto ensure = [&](int count, int rest) {
        int old = int(raw.size());
        if (pos + count <= old) return;
        raw.resize(pos + count + 2 * rest);
        if (!io.stream.read_n(raw.data() + old, raw.size() - old)) std::abort();
    };
    for (int i = 0; i < n; ++i) {
        ensure(2, n - i - 1);
        int d = raw[pos++];
        ensure(d + 1, n - i - 1);
        acc.push_reduced(raw.data() + pos, d + 1);
        pos += d + 1;
    }
    io.write(acc.finish());
}
