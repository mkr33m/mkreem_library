---
title: crt
documentation_of: //Math/crt.hpp
---

## 概要

中国剰余定理で連立合同式 $x\equiv r_i\pmod{m_i}$ を解く `math::crt` と、一次合同式 $ax\equiv b\pmod m$ を解く `math::linear_congruence` です。法どうしが互いに素でなくてもかまいません。どちらも解を `std::pair<long long, long long>` の `{x, period}` で返します。

- `x` は最小の非負解です。解は $x+k\cdot\mathrm{period}$（$k$ は整数）の形ですべて表せます。
- 解がないときは `{0, 0}` です。`x` が 0 の解と区別するため、解の有無は必ず `period != 0` で判定します。
- 条件がなく、どんな整数でも解になるときは `{0, 1}` です。

使い分けは次のとおりです。

| 求めたいもの | 使う API |
| --- | --- |
| 2 つの合同式 $x\equiv r_0\pmod{m_0}$、$x\equiv r_1\pmod{m_1}$ の解 | `math::crt(r0, m0, r1, m1)` |
| 3 つ以上の合同式の解 | `math::crt(r, m)`（`std::vector<long long>` を 2 つ渡す） |
| $ax\equiv b\pmod m$ の解（$a$ が $m$ と互いに素でなくてもよい） | `math::linear_congruence(a, b, m)` |
| 逆元だけが欲しい（$ax\equiv1$） | [math](https://mkr33m.github.io/mkreem_library/Math/math.hpp.html) の `inv_mod`、`try_inv_mod` |

`Math/crt.hpp` だけを include すれば使えます。内部で使う `Math/detail/inv_gcd.hpp` は自動で読み込まれ、直接 include する必要はありません。

## 使用例

```cpp
#include <cassert>
#include <cstdio>
#include <utility>
#include <vector>
#include "Math/crt.hpp"

using Solution = std::pair<long long, long long>;

int main() {
    // x ≡ 2 (mod 3), x ≡ 3 (mod 5) → x ≡ 8 (mod 15)
    assert(math::crt(2, 3, 3, 5) == Solution(8, 15));

    // 法が互いに素でない: x ≡ 2 (mod 6), x ≡ 5 (mod 9) → x ≡ 14 (mod 18)
    assert(math::crt(2, 6, 5, 9) == Solution(14, 18));

    // 余りが負でもよい: -1 ≡ 3 (mod 4)
    assert(math::crt(-1, 4, 3, 6) == Solution(3, 12));

    // 解なし: x は奇数かつ偶数にはならない
    assert(math::crt(1, 4, 2, 6) == Solution(0, 0));

    // 法 1 は条件にならない
    assert(math::crt(5, 1, 7, 3) == Solution(1, 3));

    // 3 つ以上は vector で渡す
    const std::vector<long long> r = {2, 3, 2};
    const std::vector<long long> m = {3, 5, 7};
    assert(math::crt(r, m) == Solution(23, 105));
    assert(math::crt(std::vector<long long>{}, std::vector<long long>{}) == Solution(0, 1));  // 空
    assert(math::crt(std::vector<long long>{1, 2}, std::vector<long long>{4, 6}) == Solution(0, 0));

    // 最小公倍数が 64 bit に収まれば大きくてもよい
    const auto [x, period] = math::crt(1, 1000000000, 2, 999999999);
    std::printf("%lld %lld\n", x, period);

    // 一次合同式 ax ≡ b (mod m)
    assert(math::linear_congruence(3, 1, 7) == Solution(5, 7));    // 3 * 5 = 15 ≡ 1
    assert(math::linear_congruence(3, -1, 7) == Solution(2, 7));   // b が負: 3 * 2 = 6 ≡ -1
    assert(math::linear_congruence(-3, 4, 7) == Solution(1, 7));   // a が負: -3 ≡ 4
    assert(math::linear_congruence(4, 6, 10) == Solution(4, 5));   // gcd(4, 10) = 2。周期は 10 / 2 = 5
    assert(math::linear_congruence(4, 5, 10) == Solution(0, 0));   // 2 が 5 を割り切らないので解なし
    assert(math::linear_congruence(0, 0, 6) == Solution(0, 1));    // 0 * x ≡ 0 はどの x でも成り立つ
    assert(math::linear_congruence(5, 3, 1) == Solution(0, 1));    // 法 1 ならどの x でも成り立つ

    // ABC186 E: s から k ずつ進んで n で割った余りが 0 になる最小の回数 t
    // k * t ≡ -s (mod n)。n = 5, s = 3, k = 2 なら t = 1
    const auto [t, cycle] = math::linear_congruence(2, -3, 5);
    std::printf("%lld %lld\n", t, cycle);
}
```

出力は次のとおりです。

```
1000000001 999999999000000000
1 5
```

## 操作早見表

| 呼び出し | 結果 | 時間 |
| --- | --- | --- |
| `crt(r0, m0, r1, m1)` | $x\equiv r_0\pmod{m_0}$ かつ $x\equiv r_1\pmod{m_1}$ の解 `{x, period}`。`period` は $\mathrm{lcm}(m_0,m_1)$ | $O(1+\log\min(m_0,m_1))$ |
| `crt(r, m)` | $x\equiv r_i\pmod{m_i}$ をすべて満たす解 `{x, period}`。`period` は $\mathrm{lcm}(m_i)$ | $n\ge1$ で $O(n(1+\log M))$、空は $O(1)$ |
| `linear_congruence(a, b, m)` | $ax\equiv b\pmod m$ の解 `{x, period}`。`period` は $m/\gcd(a,m)$ | $O(1+\log m)$ |

$n$ は `r` の要素数、$M$ は法の最大値です。法が 1 の要素があっても 1 要素あたり $O(1)$ かかるため、$\log M$ だけでなく定数の 1 を含めています。追加空間はどれも $O(1)$ です。

## 仕様

```cpp
constexpr std::pair<long long, long long> crt(long long r0, long long m0, long long r1, long long m1);
std::pair<long long, long long> crt(const std::vector<long long>& r, const std::vector<long long>& m);
constexpr std::pair<long long, long long> linear_congruence(long long a, long long b, long long m);
```

- 戻り値は `{x, period}` です。解があるとき $0\le x<\mathrm{period}$ で、解全体は $x+k\cdot\mathrm{period}$ です。解がなければ `{0, 0}`、解が条件なしのときは `{0, 1}` です。
- 法 $m_0,m_1,m_i,m$ は $1$ 以上 `LLONG_MAX` 以下の整数です。満たさないと `assert` に失敗します。
- 余り $r_0,r_1,r_i$ と、一次合同式の $a,b$ は `long long` の全域を使えます。負でも、法以上でもかまいません。
- `crt` は、解の有無によらず、渡した全ての法の最小公倍数が `LLONG_MAX` 以下である必要があります。最終的に解がなくても、それ以前に併合した法の最小公倍数があふれることがあるため、前提は解の有無で緩みません。
- 上の前提を破ったときに `assert` が検査するのは、2 つの条件の併合で解があり、かつ一方の法が他方を割り切らない（法が 1 でもない）場合の、併合後の最小公倍数だけです。解なしと判定された併合や、法が他方を割り切る併合では検査されず、その途中の結果であふれが見逃されることもあります。`NDEBUG` を定義すると検査されず、結果は保証されません。法どうしが大きいときは、最小公倍数が収まるかを先に確かめてください。
- `crt(r, m)` は `r` と `m` の要素数が等しい必要があります。空なら `{0, 1}` です。先頭から順に併合し、解なしになった時点で残りを見ずに `{0, 0}` を返します。途中の最小公倍数は全体の最小公倍数以下なので、全体が収まれば途中もあふれません。
- `linear_congruence` は最小公倍数の制約がなく、$m$ が `LLONG_MAX` でも使えます。$g=\gcd(a,m)$ について、$g\nmid b$ なら解なしです。$g\mid b$ なら周期は $m/g$ です。$a\equiv0\pmod m$ では $g=m$ なので、$b\equiv0$ なら `{0, 1}`、そうでなければ `{0, 0}` です。
- 引数を入れ替えても結果は同じです（`crt(r0, m0, r1, m1)` と `crt(r1, m1, r0, m0)`）。
- 4 引数版 `crt`（合同式 2 つ）と `linear_congruence` は `constexpr` で、`static_assert` の中でも使えます。`std::vector` を受け取る `crt` は `constexpr` ではありません。
- 解全体 $x+k\cdot\mathrm{period}$ のうち `long long` に収まるのは一部だけの場合があります。$k$ を掛けるときは、あふれないか自分で確かめてください。

## 解法

2 つの条件は、$x=r_0+tm_0$ とおいて $t$ を求めます。$x\equiv r_1\pmod{m_1}$ に代入すると、次の一次合同式になります。

$$m_0t\equiv r_1-r_0\pmod{m_1}$$

$g=\gcd(m_0,m_1)$ とすると、解があるのは $g\mid r_1-r_0$ のときだけです。このとき全体を $g$ で割ると、$m_0/g$ は $m_1/g$ と互いに素になり、拡張ユークリッドの互除法で求めた逆元で $t$ が $m_1/g$ を法として決まります。$x=r_0+tm_0$ は $m_0\cdot m_1/g=\mathrm{lcm}(m_0,m_1)$ を周期とする解ですが、そのままでは負になることがあります。最小の非負解にするには、$\mathrm{lcm}(m_0,m_1)$ を法として $0\le x<\mathrm{lcm}(m_0,m_1)$ に正規化します（負なら周期を足します）。

`linear_congruence` も同じ考え方です。$g=\gcd(a,m)$ が $b$ を割り切るときだけ解があり、$a/g$、$b/g$、$m/g$ にして逆元を掛けると $x$ が決まります。

3 つ以上の `crt(r, m)` は、先頭から現在の解 `{x, period}` と次の条件 $x\equiv r_i\pmod{m_i}$ を 2 つ版で併合していきます。最初は条件がない `{0, 1}` から始めます。

## 使うときの注意

- 解の有無を `x` の値で判定しないでください。`{0, period}`（$period\ge1$）は $x=0$ が解という意味です。解なしは `period == 0` です。
- 余りが法の範囲にそろっている必要はありません。負の余りも内部で非負に直します。
- 全ての法の最小公倍数が `long long` に収まらない連立には、解がない場合も含めて使えません。呼ぶ前に、制約から最小公倍数が収まることを確かめてください。
- ABC193 E のように、法 $2(X+Y)$ と $P+Q$ の 2 条件を多数の候補について調べる問題では、2 つ版 `crt(a, 2 * (x + y), b, p + q)` を候補ごとに呼び、`period != 0` のものから最小の `x` を選びます。
- 逆元が欲しいだけなら `inv_mod`、`try_inv_mod` のほうが簡潔です。
