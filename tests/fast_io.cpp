#include <algorithm>
#include "../Others/FastIO.hpp"
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <random>
#include <string>
#include <type_traits>
#include <vector>

template<class F>
void check_stream(const std::string& input, const std::string& expected, F run) {
    auto* in = std::tmpfile();
    auto* out = std::tmpfile();
    assert(in && out);
    assert(std::fwrite(input.data(), 1, input.size(), in) == input.size());
    std::rewind(in);
    {
        FastIO io(in, out);
        run(io);
        int x = 42;
        assert(!io.read(x) && !io.read(x) && x == 42);
    } // デストラクタで最後の出力も書き出す。
    std::rewind(out);
    std::string actual(expected.size() + 1, '\0');
    actual.resize(std::fread(actual.data(), 1, actual.size(), out));
    assert(actual == expected && !std::ferror(out));
    std::fclose(in);
    std::fclose(out);
}

template<class T>
void check_numbers(std::mt19937_64& gen) {
    using Wide = std::conditional_t<std::is_signed_v<T>, std::int64_t, std::uint64_t>;
    constexpr auto lo = std::numeric_limits<T>::min(), hi = std::numeric_limits<T>::max();
    std::uniform_int_distribution<Wide> dist(lo, hi);
    std::vector<T> values{lo, hi, 0, 1, 9, 10, 99, 100};
    if constexpr (sizeof(T) >= 4) {
        // 4 桁ごとの境目を含め、十進の桁数が変わる前後を調べる。
        for (Wide p = 1000;; p *= 10) {
            for (Wide x : {p - 1, p, p + 1}) {
                values.push_back(T(x));
                if constexpr (std::is_signed_v<T>) values.push_back(T(-x));
            }
            if (p > hi / 10) break;
        }
    }
    for (int i = 0; i < 12000; ++i) values.push_back(T(dist(gen)));
    std::string input, expected;
    for (T x : values) {
        if (!input.empty()) input += " \t\r\n\v\f"[gen() % 6];
        auto digits = std::to_string(Wide(x));
        expected += digits + '|';
        if (digits.front() == '-') input += '-';
        else if (gen() % 2) input += '+';
        input.append(gen() % 12, '0');
        input += digits.substr(digits.front() == '-');
    }
    check_stream(input, expected, [&](FastIO& io) {
        for (T x : values) {
            T y{};
            assert(io.read(y) && y == x);
            io.write(y, '|');
        }
    });
    if constexpr (sizeof(T) == 8) {
        check_stream(input, "", [&](FastIO& io) {
            std::vector<T> actual(values.size() + 2, 42);
            assert(!io.read(actual) && actual.back() == 42 && actual[values.size()] == 42);
            actual.resize(values.size());
            assert(actual == values);
        });
    }
    expected.back() = '!';
    check_stream("", expected, [&](FastIO& io) { io.write_range(values, '|', '!'); });
}

void check_unsigned_batch(std::mt19937_64& gen) {
    std::vector<unsigned> a{0, std::numeric_limits<unsigned>::max()};
    for (std::uint64_t p = 1; p <= 1000000000; p *= 10)
        a.insert(a.end(), {unsigned(p) - 1, unsigned(p), unsigned(p) + 1});
    for (int i = 0; i < 30001; ++i) a.push_back(unsigned(gen()));
    std::string input, expected;
    for (std::size_t i = 0; i < a.size(); ++i) {
        auto digits = std::to_string(a[i]);
        if (i) input += (i % 37 ? " " : "\t\r\n ");
        if (i % 41 == 0) input += '+';
        if (i % 113 == 0) input.append(12, '0');
        input += digits;
        expected += digits + '|';
    }
    expected.back() = '\n';
    check_stream(input, expected, [&](FastIO& io) {
        std::vector<unsigned> b(a.size());
        assert(io.read(b) && b == a);
        io.write_range(b, '|');
    });
    check_stream(input, "", [&](FastIO& io) {
        std::vector<unsigned> b(a.size() + 2, 42);
        assert(!io.read(b) && b.back() == 42 && b[a.size()] == 42);
        b.resize(a.size());
        assert(b == a);
    });
}

void check_signed_batch(std::mt19937_64& gen) {
    std::vector<int> values;
    std::string input;
    for (int i = 0; i < 40003; ++i) {
        int x = std::uniform_int_distribution<int>(INT32_MIN, INT32_MAX)(gen);
        if (i % 13 < 4) x = (i & 1) ? INT32_MIN : INT32_MAX;
        if (i % 5 == 4) x %= 10;
        if (i) input += i % 101 ? " " : "\t\r\n ";
        if (x < 0) input += '-';
        else if (i % 7 == 0) input += '+';
        if (i % 317 == 0) input.append(25, '0');
        input += std::to_string(x < 0 ? -std::int64_t(x) : x);
        values.push_back(x);
    }
    check_stream(input, "", [&](FastIO& io) {
        std::vector<int> part(500);
        for (int i = 0; i < 40000; i += 500) {
            assert(io.read(part));
            assert(std::equal(part.begin(), part.end(), values.begin() + i));
        }
        part.assign(32, 42);
        assert(!io.read(part));
        assert(std::equal(part.begin(), part.begin() + 3, values.end() - 3) && part[3] == 42);
    });
}

void check_signed_pairs() {
    // 1〜10 桁と符号の組を、2 個ずつ読む場合とまとめて読む場合で比較する。
    std::string input;
    std::vector<int> values;
    auto add = [&](int k) {
        std::string s("1234567890", k % 10 + 1);
        if (k >= 10) s.insert(s.begin(), k < 20 ? '-' : '+');
        input += s;
        values.push_back(std::stoi(s));
    };
    for (int i = 0; i < 30; ++i) {
        for (int j = 0; j < 30; ++j) {
            add(i);
            input += ' ';
            add(j);
            input += j == 29 ? "\r\n\t " : "\n";
        }
    }
    input += "-0000000000000000000000000000017";
    check_stream(input, "", [&](FastIO& io) {
        int a = 0, b = 0;
        for (std::size_t i = 0; i < values.size(); i += 2) {
            assert(io.read(a, b) && a == values[i] && b == values[i + 1]);
        }
        b = 42;
        assert(!io.read(a, b) && a == -17 && b == 42);
    });
    check_stream(input, "", [&](FastIO& io) {
        std::vector<int> a(values.size());
        int last = 0;
        assert(io.read(a, last) && a == values && last == -17);
    });
}

template<class T>
void check_wide_pairs() {
    constexpr T hi = std::numeric_limits<T>::max(), p = 1000000000000000000LL;
    std::vector<T> values{hi, std::numeric_limits<T>::min(), 0, p - 1, p, p + 1};
    for (T x = hi / 10; x; x /= 10) {
        values.push_back(x);
        if constexpr (std::is_signed_v<T>) values.push_back(-x);
    }
    // 最初の最大値同士の組は 64 KiB 境界をまたぎ、その後は全桁数を組み合わせる。
    std::string input = std::string((1 << 16) - 34, ' ') + "0 ";
    for (T x : values) for (T y : values)
        input += std::to_string(x) + ' ' + std::to_string(y) + '\n';
    input += "+" + std::string(80, '0') + "17\t\r\n +0003 1 2 " + std::to_string(hi);
    check_stream(input, "", [&](FastIO& io) {
        T a = 0, b = 0;
        assert(io.read(a) && a == 0);
        for (T x : values) for (T y : values)
            assert(io.read(a, b) && a == x && b == y);
        assert(io.read(a, b) && a == 17 && b == 3);
        assert(io.read(a, a) && a == 2);
        assert(!io.read(a, b) && a == hi && b == 3);
    });
}

void check_dense_unsigned(std::mt19937_64& gen) {
    // 8 個を 1 組とし、7・8・9 桁の並び 3^8 通りを連結して読む。
    std::string input;
    std::vector<unsigned> a;
    for (int pattern = 0; pattern < 6561; ++pattern) {
        for (int i = 0, x = pattern; i < 8; ++i, x /= 3) {
            constexpr unsigned power[] = {1000000, 10000000, 100000000};
            const auto lo = power[x % 3];
            a.push_back(lo + unsigned(gen() % (9 * lo)));
            input += std::to_string(a.back()) + ' ';
        }
    }
    // 4 個・8 個の区切りと一致しない位置で次の読み出しに移る。
    input += "4294967295";
    check_stream(input, "", [&](FastIO& io) {
        std::vector<unsigned> b(10003), c(a.size() - b.size());
        unsigned last = 0;
        assert(io.read(b, c, last) && last == 4294967295u);
        b.insert(b.end(), c.begin(), c.end());
        assert(b == a);
    });
}

void check_mapped_input() {
    std::string digits;
    for (int i = 0; i < 96; ++i) digits += std::to_string(i % 10) + ' ';
    check_stream(digits, "", [](FastIO& io) {
        unsigned a[96];
        assert(io.read_n(a, 96));
        for (unsigned i = 0; i < 96; ++i) assert(a[i] == i % 10);
    });
    check_stream("", "", [](FastIO& io) {
        assert(!io.try_map_input() && io.read_n<int>(nullptr, 0));
    });
    check_stream("x7 8", "", [](FastIO& io) {
        char c;
        int x;
        assert(io.read_bytes(&c, 1) == 1 && c == 'x' && !io.try_map_input());
        assert(io.read(x) && x == 7 && !io.try_map_input());
        assert(io.read(x) && x == 8);
    });
    // 長い文字列、NUL を含む生データ、改行なしでページ境界に終わる整数列。
    const std::string token((1 << 16) + 7, 'x'), raw(" \0!\n", 4);
    check_stream(token, "", [&](FastIO& io) {
        io.try_map_input();
        std::string s;
        assert(io.read(s) && s == token);
    });
    check_stream("+" + std::string(4075, '0') + "18446744073709551615", "", [](FastIO& io) {
        io.try_map_input();
        std::uint64_t x;
        assert(io.read(x) && x == UINT64_MAX);
    });
    std::string input = "start " + token + " " + raw + " -17 +0 ";
    const std::string tail = "18446744073709551615 4294967295";
    input.resize((1 << 17) - tail.size(), ' ');
    input += tail;
    for (bool map : {false, true}) check_stream(input, "", [&](FastIO& io) {
        if (map) {
#if defined(__linux__)
            assert(io.try_map_input());
#else
            assert(!io.try_map_input());
#endif
        }
        std::string words[2], bytes(4, '?');
        int v[2];
        std::uint64_t last[] = {0, 0, 42};
        assert(io.read_n(words, 2) && words[0] == "start" && words[1] == token);
        assert(io.read_bytes(bytes.data(), 4) == 4 && bytes == raw);
        assert(io.read_n(v, 2) && v[0] == -17 && v[1] == 0);
        assert(!io.read_n(last, 3) && last[0] == UINT64_MAX && last[1] == UINT32_MAX && last[2] == 42);
        assert(!io.read_bytes(bytes.data(), 1));
    });
}

void check_padded(std::mt19937_64& gen) {
    std::vector<std::uint32_t> a{0, 1, 9, 10, 99, 100, 9999, 10000, 99999999, 100000000, 999999999};
    // 9 桁が続く区間の途中から桁数が変わっても、未処理の整数を飛ばさない。
    a.insert(a.begin(), 83, 0);
    for (unsigned i = 0; i < 83; ++i) a[i] = 100000000 + i * 10345678;
    for (int i = 0; i < 16000; ++i) a.push_back(gen() % 1000000000);
    auto check = [&](unsigned width) {
        std::string input, expected = "\n:";
        for (auto x : a) {
            const auto digits = std::to_string(x);
            input += digits + ' ';
            if (digits.size() < width) expected.append(width - digits.size(), ' ');
            expected += digits + ' ';
        }
        input.pop_back();
        expected.back() = '\n';
        check_stream(input, expected, [&](FastIO& io) {
            io.try_map_input();
            std::vector<std::uint32_t> b(a.size());
            assert(io.read_n(b.data(), b.size()) && b == a);
            io.write_padded(nullptr, 0, width);
            io.put(':');
            io.write_padded(b.data(), b.size(), width);
        });
    };
    check(9);
    a.resize(16016);
    check(9);
    a.resize(16008);
    check(9);
    a[28] = a[6553] = 1000000000;
    a[42] = a.back() = UINT32_MAX;
    for (unsigned width : {0u, 4u, 9u, 12u}) check(width);
}

int main() {
    std::mt19937_64 gen(20261226);
    check_numbers<std::int8_t>(gen);
    check_numbers<std::uint8_t>(gen);
    check_numbers<std::int16_t>(gen);
    check_numbers<std::uint16_t>(gen);
    check_numbers<std::int32_t>(gen);
    check_numbers<std::uint32_t>(gen);
    check_numbers<std::int64_t>(gen);
    check_numbers<std::uint64_t>(gen);
    check_unsigned_batch(gen);
    check_signed_batch(gen);
    check_signed_pairs();
    check_wide_pairs<std::int64_t>();
    check_wide_pairs<std::uint64_t>();
    check_dense_unsigned(gen);
    check_mapped_input();
    check_padded(gen);

    // 先頭に 32 バイト以上消費し、符号の異なる組と同じ変数への読み込みを試す。
    check_stream(std::string(32, ' ') + "0 18446744073709551615 -9223372036854775808 1 2 "
                 + std::string(48, ' '), "", [](FastIO& io) {
        int dummy;
        unsigned long long a;
        long long b;
        assert(io.read(dummy) && io.read(a, b));
        assert(a == std::numeric_limits<unsigned long long>::max());
        assert(b == std::numeric_limits<long long>::min());
        assert(io.read(b, b) && b == 2);
    });

    // 実際の高速経路を通るように先に 1 個読み、末尾にも 32 バイト以上残す。
    check_stream("0 3 7 +4294967295 0 -2147483648 +2147483647 1 2 " + std::string(32, ' '),
                 "", [](FastIO& io) {
        unsigned u = 0, v = 0;
        int a = 0, b = 0;
        assert(io.read(u) && u == 0);
        assert(io.read(u, v) && u == 3 && v == 7);
        assert(io.read(u, v) && u == UINT32_MAX && v == 0);
        assert(io.read(a, b) && a == INT32_MIN && b == INT32_MAX);
        assert(io.read(a, a) && a == 2);
    });

    constexpr int cap = 1 << 16;
    // 整数の直後に NUL を含むバイト列を置き、先読み済みの部分と 64 KiB 境界をまたぐ。
    {
        std::string block(2 * cap + 37, '\0');
        for (std::size_t i = 0; i < block.size(); ++i) block[i] = char(i % 251);
        const std::string tail(" \0!", 3);
        check_stream("17 " + block + "-29 " + tail, "17:" + block + "|-29;" + tail, [&](FastIO& io) {
            int x;
            assert(io.read(x) && x == 17);
            io.write(x, ':');
            std::string copy(block.size(), '?');
            assert(io.read_bytes(copy.data(), 0) == 0 && copy.front() == '?');
            assert(io.read_bytes(copy.data(), copy.size()) == copy.size() && copy == block);
            io.write_bytes({});
            io.write_bytes(copy);
            io.put('|');
            assert(io.read(x) && x == -29);
            io.write(x, ';');
            char buf[4] = {'?', '?', '?', '?'};
            assert(io.read_bytes(buf, sizeof(buf)) == 3 && buf[3] == '?');
            io.write_bytes(std::string_view(buf, 3));
            assert(io.read_bytes(buf, 1) == 0);
        });
    }

    check_stream("", "", [](FastIO&) {});
    check_stream(std::string(cap + 1, '\t'), "", [](FastIO&) {});
    check_stream("-0 +0007 \r\n", "0 7\n", [](FastIO& io) {
        int a = 8, b = 9, c = 10;
        assert(!io.read(a, b, c) && a == 0 && b == 7 && c == 10);
        io.write(a, ' ');
        io.flush();
        io.flush();
        io.write(b);
    });

    // 符号、8 桁一括読み、64 bit 端点がバッファの境界に重なる場合。
    for (int i = -25; i <= 1; ++i) {
        auto input = std::string(cap + i, ' ') + "-9223372036854775808 +18446744073709551615 12345678";
        check_stream(input, "-9223372036854775808 18446744073709551615\n", [](FastIO& io) {
            std::int64_t a;
            std::uint64_t b;
            int c;
            assert(io.read(a, b, c) && a == INT64_MIN && b == UINT64_MAX && c == 12345678);
            io.write(a, ' ');
            io.write(b);
        });
    }
    const auto zeros = std::string(2 * cap + 11, '0');
    check_stream("-" + zeros + "18 +" + zeros + "3 " + zeros, std::string(cap + 1, 'a') + "-18\n",
                 [](FastIO& io) {
        int a, b, c;
        assert(io.read(a, b, c) && a == -18 && b == 3 && c == 0);
        for (int i = 0; i <= cap; ++i) io.put('a');
        io.write(a);
    });
}
