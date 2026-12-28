// verification-helper: PROBLEM https://judge.yosupo.jp/problem/multiplication_of_big_integers
#include "../../../Math/convolution.hpp"
#include "../../../Others/FastIO.hpp"
#include <algorithm>
#include <string>
#include <string_view>
#include <vector>

std::vector<long long> digits(const std::string& s) {
    const int first = s[0] == '-';
    std::vector<long long> a;
    a.reserve((s.size() - first + 5) / 6);
    for (int end = int(s.size()); end > first; end -= 6) {
        int x = 0;
        for (int i = std::max(first, end - 6); i < end; ++i)
            x = 10 * x + (s[i] - '0');
        a.push_back(first ? -x : x);
    }
    return a;
}

int main() {
    FastIO io;
    int t;
    if (!io.read(t)) return 1;
    std::string a, b, out;
    while (t--) {
        if (!io.read(a, b)) return 1;
        // 333334 × 999999² < 469762049 × 754974721。各列の符号が一定なので 2 素数で足りる。
        auto c = ::convolution_ll(digits(a), digits(b));
        const bool negative = c.back() < 0;
        if (negative) io.put('-');
        out.resize(6 * c.size());
        auto pos = out.size();
        long long carry = 0;
        for (long long v : c) {
            long long x = (negative ? -v : v) + carry;
            carry = x / 1000000;
            unsigned d = unsigned(x % 1000000);
            for (int j = 0; j < 6; ++j) {
                out[--pos] = char('0' + d % 10);
                d /= 10;
            }
        }
        if (carry) out.insert(0, std::to_string(carry));
        else while (pos + 1 < out.size() && out[pos] == '0') ++pos;
        io.write(std::string_view(out).substr(pos));
    }
}
