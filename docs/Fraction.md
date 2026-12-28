---
title: Fraction
documentation_of: //Math/Fraction.hpp
---

## 概要とほかのページとの使い分け

`Fraction<T>` は、分子・分母が符号付き 32 / 64 bit 整数の**既約分数**です。分母は常に正で、例外は無限大 $\pm 1/0$ だけです。四則演算、比較、床・天井、入出力、連分数、分母に上限を付けた最近似をまとめて扱います。

| やりたいこと | 使うもの |
| --- | --- |
| 分数の四則演算・比較・丸め、`cin` / `cout`、有限小数の読み取り、連分数、分母の上限つきで最も近い分数 | `Fraction`（このページ） |
| `vector<Fraction<>>` の並べ替え・添字ソート（変換不要）。`(分子, 分母)` の組を、約分も `Fraction` への変換もせずに比べる・並べる。負の分母、最小値、分母 $0$ の組も扱える | [FractionCompare](https://mkr33m.github.io/mkreem_library/Math/FractionCompare.hpp.html)（`FractionLess`、`compare_fraction`、`fraction_argsort`、`sort_fractions`） |
| 分子・分母の両方に上限を付けた探索、単調な条件の境界探索、Stern–Brocot 木の経路・深さ・LCA | [SternBrocot](https://mkr33m.github.io/mkreem_library/Math/SternBrocot.hpp.html) |

- 分母だけに上限があり、最も近い分数が 1 つ欲しいなら `limit_denominator` です。分子にも上限がある場合や、目標を両側から挟む区間が欲しい場合は、SternBrocot の `approximate` を使います（正の分数が対象です）。
- `Math/Fraction.hpp` を include すると、FractionCompare の関数も使えます。`std::vector<Fraction<T>>` はそのまま `sort_fractions` と `fraction_argsort` に渡せます。pair 配列への変換や再約分は要りません。
- `Fraction` 同士の比較なら、普通の `std::sort` も使えます。同値の元の順序を保つ並べ替えや、元の配列を変えない添字ソートが欲しいときは FractionCompare を使います。SternBrocot は `Fraction.hpp` を include し、結果を `Fraction<T>` で返します。
- C++17 以降、GCC / Clang が必要です（`__int128` と `__builtin_ctzll` を使います）。

## 使用例

四則演算、負数の丸め、無限大です。

```cpp
#include <cassert>
#include "Math/Fraction.hpp"

int main() {
    using F = Fraction<>;  // Fraction<long long>

    F x(1, 3), y(-1, 6);
    assert(x + y == F(1, 6) && x - y == F(1, 2));
    assert(x * y == F(-1, 18) && x / y == -2);
    assert(F(6, -8) == F(-3, 4));       // 約分し、符号は分子に付ける
    assert(1 + x == F(4, 3) && x < 1);  // 整数と混ぜられる

    // 負数の丸め: -7/3 = -2.33...
    F z(-7, 3);
    assert(z.floor() == -3 && z.ceil() == -2 && z.trunc() == -2 && z.round() == -2);

    // 分母 0 は無限大。0/0 などの不定形は std::domain_error
    assert(F(1) / F(0) == F::inf() && F::inf() > F(1000000000));
}
```

入力から分数を読み、分母 $n$ 以下で最も近い分数を出力します。`x` は整数、`a/b`、有限小数のどれでも読めます。

```cpp
#include <iostream>
#include "Math/Fraction.hpp"

int main() {
    Fraction<> x;
    long long n;
    std::cin >> x >> n;
    auto lower = x.limit_denominator(n, true);  // 同距離なら値が小さい方
    auto small = x.limit_denominator(n);        // 同距離なら分母が小さい方
    std::cout << lower << ' ' << small << '\n';
}
```

入力 `0.45 5` に対する出力は `2/5 1/2` です。$0.45=9/20$ から $2/5$ と $1/2$ までの距離はどちらも $1/20$ です。

`vector<Fraction<>>` の添字ソートと並べ替えです。詳細は [FractionCompare](https://mkr33m.github.io/mkreem_library/Math/FractionCompare.hpp.html) を見てください。

```cpp
#include <cassert>
#include <vector>
#include "Math/Fraction.hpp"

int main() {
    std::vector<Fraction<>> v{ {2, 3}, {1, 2}, {2, 4} };  // 2/3, 1/2, 1/2

    auto p = fraction_argsort(v);  // 昇順。元の v は変わらない
    assert((p == std::vector<int>{ 1, 2, 0 }));  // 同値は入力順、添字は 0 始まり

    sort_fractions(v, true);  // 降順。同値は入力順
    assert(v[0] == Fraction<>(2, 3) && v[1] == v[2]);
}
```

連分数と、modint への変換です。このライブラリの `Math/ModInt.hpp` を使います。

```cpp
#include <cassert>
#include <vector>
#include "Math/Fraction.hpp"
#include "Math/ModInt.hpp"

int main() {
    using F = Fraction<>;
    using mint = ModInt998244353;

    // 415/93 = [4; 2, 6, 7]
    auto cf = F(415, 93).continued_fraction();
    assert(cf == std::vector<long long>({ 4, 2, 6, 7 }));
    assert(F::from_continued_fraction(cf) == F(415, 93));

    // 分母 3 は法と互いに素。1/2 mod 998244353 = 499122177
    assert(F(-2, 3).to_mod<mint>() * 3 == mint(-2));
    assert(F(1, 2).to_mod<mint>().val() == 499122177);
}
```

## API 早見表

`F` は `Fraction<T>`、`T` は分子・分母の型です。

### 構築と参照

| 式 | 内容 |
| --- | --- |
| `F()` | $0$ |
| `F(a)` | 整数 `a`（64 bit 以下の整数型）。`T` に収まらなければ `overflow_error`。暗黙変換できる |
| `F(a, b)` | $a/b$ を約分し、符号を分子に移す。`b = 0` かつ `a ≠ 0` は $\pm\infty$（符号は `a`）、$0/0$ は `domain_error`。`a`、`b` は別々の整数型でもよい |
| `F::raw(n, d)` | 既約性の検査も約分もせずに作る。既約は呼び出し側が保証する。分母の符号と無限大の形（$d>0$、または $\pm 1/0$）だけは `assert` で確認する |
| `F::inf()` | $+\infty$。$-\infty$ は `-F::inf()` |
| `F::parse(s)` | 文字列（`std::string_view`）から読む。書式は後述 |
| `num()`、`den()` | 分子、分母（`T`）。$\pm\infty$ は $\pm 1$ と $0$ |
| `sign()` | $-1, 0, 1$（`int`）。$\pm\infty$ は $\pm 1$ |
| `is_finite()`、`is_inf()`、`is_integer()` | 有限か、無限大か、分母が $1$ か |

### 演算と比較

| 式 | 内容 |
| --- | --- |
| `+ - * /`、`+= -= *= /=` | 厳密な結果を既約で返す。約分後が `T` に収まらなければ `overflow_error` |
| `-x`、`+x`、`abs()` | 符号反転、絶対値。最小値は反転できず `overflow_error` |
| `inv()` | 逆数。$1/0=+\infty$、$1/\pm\infty=0$ |
| `pow(e)` | $x^e$（`long long e`。負も可）。$e=0$ は $1$、$0$ の負のべきは $+\infty$ |
| `== != < > <= >=` | $-\infty<$ 有限の値 $<+\infty$ の全順序。例外を投げない |

### 丸めと変換

| 式 | 内容 |
| --- | --- |
| `trunc()`、`floor()`、`ceil()`、`round()` | `T` を返す。有限のときだけ（$\pm\infty$ は `domain_error`） |
| `to_mod<Mint>()` | `Mint(num()) / Mint(den())`。有限のときだけ |
| `static_cast<double>(x)`、`static_cast<long double>(x)` | 浮動小数点へ。`explicit`。丸め誤差を含み、$\pm\infty$ は $\pm\infty$ になる |

### 連分数・近似・入出力

| 式 | 内容 |
| --- | --- |
| `continued_fraction()` | $[a_0; a_1, \dots, a_k]$ を `std::vector<T>` で返す |
| `F::from_continued_fraction(terms)` | 連分数から分数を作る |
| `limit_denominator(max_den, tie_lower = false)` | 分母が `max_den` 以下で最も近い分数 |
| `os << x` | `n` または `n/d`。$\pm\infty$ は `1/0`、`-1/0` |
| `is >> x` | 空白区切りの 1 トークンを `parse` で読む。失敗は `failbit` |

## 仕様

### 表現と例外

- `T` は符号付き 32 / 64 bit の整数型（`int`、`long long` など。既定は `long long`）です。8 / 16 bit、符号なし、128 bit の型は `static_assert` で弾かれます。
- 分子 $n$、分母 $d$ は、$d>0$ かつ $\gcd(\lvert n\rvert, d)=1$ です。零は $0/1$ です。無限大だけが $\pm 1/0$ です。
- 構築、演算、比較、丸め、`pow`、`limit_denominator` は `constexpr` で、`static_assert` にも使えます。`parse`、連分数の 2 関数、入出力は `constexpr` ではありません。

| 例外 | 条件 |
| --- | --- |
| `std::domain_error` | 不定形（下記）。$\pm\infty$ に対して丸め、`to_mod`、`continued_fraction`、`limit_denominator` を呼んだ。`parse` で `0/0` を読んだ |
| `std::overflow_error` | 約分後の分子か分母が `T` に収まらない。`F(a)`、`F(a, b)` の引数が `T` の範囲外。`parse`、`from_continued_fraction` の結果が範囲外 |
| `std::invalid_argument` | `limit_denominator` の `max_den < 1`。`from_continued_fraction` の空列と第 2 項以降の非正の項。`parse` の書式不正 |

`parse` や `from_continued_fraction` に書式不正と範囲外が混在するときは、先に検出した方の例外になります。たとえば整数部分が範囲外なら、後ろの書式検査より先に `overflow_error` です。

不定形は次の 4 種類で、すべて `domain_error` です。

- $0/0$: `F(0, 0)`、`F() / F()`
- 打ち消し合う無限大の和差: `inf - inf`、`inf + (-inf)`
- $\infty\times 0$: `inf * 0`、`0 * inf`
- $\infty/\infty$: `inf / inf`

それ以外の無限大は次のとおりです。$x$ は有限の値です。

- $x\pm\infty=\pm\infty$（右辺の無限大の符号に従う。$x-\infty=-\infty$）。
- 無限大どうしの和は、同符号のときだけ左辺と同じ無限大です（`inf + inf == inf`）。差は、異符号のときだけ左辺と同じ無限大です（`-inf - inf == -inf`）。同符号の差と異符号の和は不定形で `domain_error` です。
- $\infty\times x$ と $\infty/x$ は、$x$ の符号に従って $\pm\infty$ です（$x\ne0$）。
- $x/0=\pm\infty$（$x\ne0$。符号は $x$ のもの）、$x/\infty=0$。$\pm\infty/0$ は左辺と同じ無限大です。

範囲外の代表例は、最小値の符号反転（`-F(LLONG_MIN)`、`abs()`、`inv()`、`/ -1`）、`F(1, LLONG_MIN)`、`F(LLONG_MIN, -1)`、`F(LLONG_MAX) + 1` です。`F(LLONG_MIN, LLONG_MIN)` は $1$ になるので範囲内です。

### 計算方法

内部は倍幅の整数（`int` なら 64 bit、`long long` なら 128 bit）で計算します。乗除は交差する分子と相手の分母を先に約分し、加減は分母の最大公約数を使って通分します。このため、**約分後の結果が `T` に収まる限り、途中で溢れず厳密な値**を返します。結果が収まらないときだけ `overflow_error` です。

### 整数との混在

- 64 bit 以下の整数型から暗黙に変換されるので、`1 + x`、`x < 2`、`x += 1`、`F(3) == 3` のように書けます。
- 変換先の `T` に収まらない値は `overflow_error` です。たとえば `Fraction<int>` に大きな `long long` を渡したときや、`F(ULLONG_MAX)` です。
- 浮動小数点と 128 bit 整数は渡せません（コンパイルエラー）。小数は `parse` か `>>` で読みます。
- `T` が異なる `Fraction` 同士は演算できません。

### 負数の丸め

`floor` は $-\infty$ 方向、`ceil` は $+\infty$ 方向、`trunc` は $0$ 方向、`round` は半分を $0$ から遠い方へ丸めます。

| 値 | `trunc` | `floor` | `ceil` | `round` |
| --- | --- | --- | --- | --- |
| $7/3$ | $2$ | $2$ | $3$ | $2$ |
| $-7/3$ | $-2$ | $-3$ | $-2$ | $-2$ |
| $5/2$ | $2$ | $2$ | $3$ | $3$ |
| $-5/2$ | $-2$ | $-3$ | $-2$ | $-3$ |

### to_mod

`Mint(num()) / Mint(den())` を返します。`Mint` には、`Mint(T)` で構築でき、`/` が使える modint を渡します（`ModInt998244353`、`ModInt`、`StaticModInt<M>`、`DynamicModInt<Id>` など）。

- **分母が法と互いに素**であることが条件です。法が素数なら `den() % p != 0` です。`Fraction` 側では検査しません。満たさないときの挙動は `Mint` の `inv()` に従います。このライブラリの modint では逆元の計算が失敗し、`NDEBUG` では結果が不定です。
- 判定に使うのは**約分後**の分母です。分子・分母に法の倍数があっても、約分で消えれば計算できます。
- $\pm\infty$ は `domain_error` です。

### 連分数

`continued_fraction()` は、床関数を使った標準形 $x=a_0+\cfrac{1}{a_1+\cfrac{1}{\ddots+\cfrac{1}{a_k}}}$ の係数 $[a_0; a_1, \dots, a_k]$ を返します。

- $a_0=\lfloor x\rfloor$ で負でもかまいません。$a_1,\dots,a_k$ は正です。$k\ge1$ のとき $a_k\ge2$ です。整数は 1 項です。例: $415/93=[4;2,6,7]$、$-7/3=[-3;1,2]$。
- $\pm\infty$ は `domain_error` です。

`from_continued_fraction(terms)` は逆変換で、結果は既約です。`terms[0]` は任意の整数、`terms[1]` 以降は正でなければなりません。空列と第 2 項以降の非正の項は `invalid_argument` です。途中の値が `T` に収まらないと `overflow_error` です。項を先頭から順に調べるので、両方ある場合は先に検出した方になります。末尾が $1$ でもかまいません（$[0;1]=1$）。

### limit_denominator

`limit_denominator(max_den, tie_lower = false)` は、分母が `max_den` 以下の分数 $p/q$ のうち、$\lvert x-p/q\rvert$ が最小のものを返します。

- `den() <= max_den` なら自分自身を返します。`max_den < 1` は `invalid_argument` です。負の値にも使えます。
- 同距離の候補が 2 つあるときの規則は次のとおりです。
  - 既定（`tie_lower = false`）: 分母が小さい方。分母も同じなら値が小さい方です。
  - `tie_lower = true`: 分母に関係なく、常に値が小さい方です。
- 例: $0.45$ は $2/5$ と $1/2$ から等距離です。`limit_denominator(5)` は $1/2$、`limit_denominator(5, true)` は $2/5$ です。$-0.45$ なら `tie_lower = true` で $-1/2$ になります。$1/2$ に `max_den = 1` なら既定でも $0$、$-1/2$ なら $-1$ です（同じ分母なので値が小さい方）。
- 連分数の収束分数を使い、最後の収束分数と、分母が上限に収まる最大の準収束分数を 2 つの候補にします。距離は交差積で比べるので、浮動小数点は使いません。

### parse と入出力

`parse(s)` は浮動小数点を介さず、次の書式を厳密に読みます。空白は許されません。

| 書式 | 例と結果 |
| --- | --- |
| 整数（符号 `+` `-` は省略可、先頭の `0` は可） | `17`、`+17` は $17$。`-001` は $-1$ |
| `a/b`（`a`、`b` は符号付き整数のみ） | `6/-8` は $-3/4$。`5/0` は $+\infty$。`0/0` は `domain_error` |
| 有限小数 | `-001.2500` は $-5/4$、`+.5` は $1/2$、`1.` は $1$ |

- 有限小数の小数部は、**末尾の `0` を取り除いた後で 18 桁まで**です。`0.000000000000000001000` は $10^{-18}$ ですが、`0.0000000000000000001`（19 桁）は `overflow_error` です。整数部と小数部のどちらかに数字が必要で、`.`、`-.` は不可です。
- 分母（約分後）が `T` に収まらなければ `overflow_error` です。`Fraction<int>` では $10^{-10}$ のような小数が該当します。
- 範囲外の整数（`9223372036854775808` など）は `overflow_error`、`-9223372036854775808/-1` も同様です。
- 書式不正は `invalid_argument` です。`""`、`+`、`1.2.3`、`2/3/4`、`1e2`、`1.5/2` が該当します。
- 書式不正と範囲外が混在するときは、先に検出した方の例外です。`a/b` は `a`、`b` の順、小数は整数部分、小数部の順に調べます。たとえば整数部分が範囲外の小数は、小数部が不正でも `overflow_error` です。

`is >> x` は空白区切りの 1 トークンを `parse` に渡します。書式不正・範囲外・`0/0` は例外にせず `failbit` を立て、`x` は変わりません。失敗したトークンは読み捨てられます。

`os << x` は、分母が $1$ なら `n`、それ以外は `n/d` です。$\pm\infty$ は `1/0`、`-1/0` で、`>>` で同じ値に読み戻せます。

### raw の前提

`raw(n, d)` は既約性を検査せず、約分もしません。呼び出し側が次を保証します。

- $d>0$ かつ $\gcd(\lvert n\rvert, d)=1$。または $n=\pm1$、$d=0$。
- 零は `raw(0, 1)`。`raw(0, 5)` のような零の別表現は作らない。

`assert` で確認するのは分母の符号と無限大の形（$d>0$、または $n=\pm1$ かつ $d=0$）だけで、既約性と零の表現は確認しません。`NDEBUG` ではこの確認も消えます。既約でない値を作ると、`==` が `raw(2, 4) != raw(1, 2)` のように値で一致せず、演算結果も壊れます。

## 計算量

$V$ を `T` が表せる絶対値の上限（$2^{31}$ または $2^{63}$）、$d$ を分母、$\lvert s\rvert$ を文字列の長さとします。

| 操作 | 時間 |
| --- | --- |
| `F(a, b)`、`+ - * /` | $O(\log V)$（最大公約数を数回） |
| 比較、`sign`、`-x`、`abs`、`inv`、`trunc` / `floor` / `ceil` / `round` | $O(1)$ |
| `pow(e)` | $O(\log\lvert e\rvert)$ 回の乗算（既約分数の累乗なので約分は不要） |
| `continued_fraction()`、`limit_denominator` | $O(\log d)$ |
| `from_continued_fraction` | $O(k)$（$k$ は項数） |
| `parse`、`>>`、`<<` | $O(\lvert s\rvert+\log V)$ |
| `to_mod` | modint の逆元の計算量 |

## 注意点

- 比較・ソートだけなら、`Fraction` に変換せず [FractionCompare](https://mkr33m.github.io/mkreem_library/Math/FractionCompare.hpp.html) を使えます。`(LLONG_MIN, -1)` のように `Fraction` では表せない組も、そのまま比べられます。`FractionLess{}` は pair 同士、`Fraction` 同士、両者の混在（`T` の幅が違ってもよい）を比べられます。
- `sort_fractions` は `vector` の中身を入れ替えるので、要素への参照・ポインタ・イテレータは無効になります。元の配列を残したいときは `fraction_argsort` で添字だけ求めます。
- 浮動小数点への変換は `explicit` で、丸め誤差があります。大小や一致の判定は `Fraction` 同士で行います。`x == 0.5` はコンパイルエラーです。
- `limit_denominator` が制限するのは分母だけです。分子にも上限を付けたいときは [SternBrocot](https://mkr33m.github.io/mkreem_library/Math/SternBrocot.hpp.html) の `approximate` を使います。
- `parse` は例外を投げ、`>>` は例外を投げずに `failbit` を立てます。入力の形が保証されないときは、`>>` の後で `fail()` を確認します。

## Verify

- [`tests/verify/fraction/abc333_g.test.cpp`](https://mkr33m.github.io/mkreem_library/tests/verify/fraction/abc333_g.test.cpp.html): [AtCoder ABC333 G](https://atcoder.jp/contests/abc333/tasks/abc333_g)。`>>` で分数を読み、`limit_denominator(n, true)` の分子と分母を出力します。

- [`tests/verify/fraction/sort_points_by_argument.test.cpp`](https://mkr33m.github.io/mkreem_library/tests/verify/fraction/sort_points_by_argument.test.cpp.html): [Library Checker Sort Points by Argument](https://judge.yosupo.jp/problem/sort_points_by_argument)。各半平面の点から `Fraction<int>` のキーを作り、`fraction_argsort` の添字で偏角順に出力します。

回帰テスト `tests/fraction.cpp` は、次を確かめます。

- `int` と `long long` で、最小値・最大値の境界例と、乱択した最大 10000 組（零除算などは除く）について、四則演算を 128 bit の整数で求めた値と照合します。範囲外のとき、かつそのときだけ `overflow_error` になることも確かめます。比較、`sign`、丸め、連分数の往復も同じ入力で調べます。
- `limit_denominator` を、$-45\le n\le45$、$1\le d\le35$、分母の上限 $1$ 〜 $35$ の全組合せで、候補の全列挙（同距離は分母が小さい方、同じ分母なら値が小さい方）と照合します。`tie_lower` と極値も固定の例で調べます。
- `parse`、`>>`、`<<` の書式、不正な入力、範囲外、`failbit` を固定の例で調べます。無限大と不定形の例外も同様です。
- FractionCompare の比較とソートも、同じファイルで検査します。

CI の回帰テストは、`tests/fraction.cpp` を GCC の C++17（ASan・UBSan 付き）と clang++ の C++20 でビルドする設定です。
