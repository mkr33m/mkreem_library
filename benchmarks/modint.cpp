// g++ -std=c++17 -I"$ACL_INCLUDE_DIR" -O3 -DNDEBUG benchmarks/modint.cpp -o bench && ./bench
#include "../Math/ModInt.hpp"
#include <atcoder/modint>
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <random>
#include <vector>

namespace {

constexpr int mod = 998244353;
constexpr int trials = 7;
struct Input { int a, b; };
enum Operation { convert, convert64, add_sub, dot, product, power, inverse, batch, table };

// 変換以外では正規化済みの値を raw で読み、演算部分を比較する。
template <class Mint, bool use_batch>
unsigned run(Operation op, const std::vector<Input>& data, int repeat) {
    Mint x = 1;
    while (repeat--) {
        switch (op) {
        case convert:
            for (auto [a, b] : data) x += Mint(a - b);
            break;
        case convert64:
            for (auto [a, b] : data) x += Mint(1LL * (a - b) * b);
            break;
        case add_sub:
            for (auto [a, b] : data) {
                x += Mint::raw(a);
                x -= Mint::raw(b);
            }
            break;
        case dot:
            for (auto [a, b] : data) x += Mint::raw(a) * Mint::raw(b);
            break;
        case product:
            for (auto v : data) x *= Mint::raw(v.a);
            break;
        case power:
            for (auto [a, b] : data) x += Mint::raw(a).pow(b);
            break;
        case inverse:
            for (auto v : data) x += Mint::raw(v.a).inv();
            break;
        case table: {
            const int n = int(data.size());
            std::vector<Mint> b;
            if constexpr (use_batch) {
                b = inverse_table<Mint>(n);
            } else {
                // ACL 側は階乗を求め、1 回の逆元計算から逆順に戻す。
                b.resize(n + 1);
                b[0] = 1;
                for (int i = 1; i <= n; ++i) b[i] = b[i - 1] * Mint::raw(i);
                auto inv = b[n].inv();
                for (int i = n; i >= 1; --i) {
                    b[i] = inv * b[i - 1];
                    inv *= Mint::raw(i);
                }
                b[0] = 0;
            }
            for (auto v : b) x += v;
            break;
        }
        case batch: {
            // 両方とも入出力配列の確保、変換、結果の総和を含める。
            std::vector<Mint> a(data.size()), b;
            for (std::size_t i = 0; i < a.size(); ++i) a[i] = Mint::raw(data[i].a);
            if constexpr (use_batch) {
                b = batch_inv(a);
            } else {
                b.resize(a.size());
                for (std::size_t i = 0; i < a.size(); ++i) b[i] = a[i].inv();
            }
            for (auto v : b) x += v;
            break;
        }
        }
    }
    return x.val();
}

template <class ACL, class Mint>
void compare(const char* mode, const std::vector<Input>& data) {
    using Clock = std::chrono::steady_clock;
    const char* names[] = {"convert+sum", "convert64+sum", "add/sub", "dot", "product", "pow+sum", "inv+sum", "inv:each/batch", "inv:1..n"};
    const std::array kernels{&run<ACL, false>, &run<Mint, true>};
    for (auto op : {convert, convert64, add_sub, dot, product, power, inverse, batch, table}) {
        const int repeat = (op == power || op == inverse || op == batch || op == table) ? 1 : 64;
        std::array<double, trials> time[2];
        unsigned result[2];
        // 初回はウォームアップ。以降は順番を交互に入れ替え、中央値を採用する。
        for (int i = 0; i <= trials; ++i) {
            for (int j = 0; j < 2; ++j) {
                int k = (i + j) % 2;
                auto start = Clock::now();
                result[k] = kernels[k](op, data, repeat);
                auto elapsed = Clock::now() - start;
                if (i) time[k][i - 1] = std::chrono::duration<double, std::nano>(elapsed).count()
                                        / (data.size() * repeat);
            }
            if (result[0] != result[1]) {
                std::cerr << mode << ' ' << names[op] << ": checksum mismatch\n";
                std::exit(1);
            }
        }
        for (auto& t : time) std::sort(t.begin(), t.end());
        double base = time[0][trials / 2], current = time[1][trials / 2];
        std::cout << mode << ' ' << names[op] << ' ' << base << ' ' << current
                  << ' ' << base / current << ' ' << result[0] << '\n';
    }
}

} // namespace

int main() {
    std::mt19937 rng(1234567);
    auto sample = [&] { return 1 + int(rng() % (mod - 1)); };
    std::vector<Input> data(1 << 15);
    for (auto& x : data) x = {sample(), sample()};
    std::cout << std::fixed << std::setprecision(3)
              << "mode operation ACL(ns/item) ModInt(ns/item) speedup checksum\n";
    compare<atcoder::static_modint<mod>, StaticModInt<mod>>("static", data);
    volatile int runtime_mod = mod;
    atcoder::modint::set_mod(runtime_mod);
    DynamicModInt<>::set_mod(runtime_mod);
    compare<atcoder::modint, DynamicModInt<>>("dynamic", data);
}
