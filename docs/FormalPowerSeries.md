---
title: FormalPowerSeries
documentation_of: //Math/FormalPowerSeries.hpp
---

形式的冪級数（FPS）$f=\sum_{i\ge0}f_ix^i$ の先頭 $n$ 項に対する逆数・商・$\log$・$\exp$・冪・平方根と、多項式の積・商・余り・平行移動を、素数の法 $M$ のもとで求めます。`FormalPowerSeries<Mint>` は `std::vector<Mint>` を継承した型で、`f[i]` が $x^i$ の係数です（添字は次数）。別名 `FPS<Mint>` もあります。どちらも `Mint` の既定は `ModInt998244353` なので、`FPS<>` は法 $998244353$ の型です。

`#include "Math/FormalPowerSeries.hpp"` だけで使えます（C++17 以上。ACL は不要）。係数には [ModInt](https://mkr33m.github.io/mkreem_library/Math/ModInt.hpp.html) の型を使います。法が定数なら `ModInt998244353`、`ModInt1000000007`、`StaticModInt<M>`、実行時に決めるなら `ModInt`（`DynamicModInt<>`）や `DynamicModInt<Id>` です。`Math/ModInt.hpp`、[convolution](https://mkr33m.github.io/mkreem_library/Math/convolution.hpp.html)、[SparseFPSExp](https://mkr33m.github.io/mkreem_library/Math/SparseFPSExp.hpp.html) も読み込まれ、`all_includes.hpp` にも含まれます。

## 目的別の使い分け

| やりたいこと | 使うもの |
| --- | --- |
| 多項式の積（厳密） | `f * g`（長さ `f.size() + g.size() - 1`）。多数の多項式の積は `FPS<>::product`（`std::vector` で渡す）。因子を 1 つずつ渡すなら `FPS<>::Product` の `push`、`push_reduced` と `finish` |
| 積の先頭 $n$ 項だけ | `f.mul_trunc(g, n)` |
| $1/f$、$g/f$ を $\bmod x^n$ で | `f.inv(n)`、`g.div(f, n)` |
| $\log f$、$\exp f$、$f^k$、$\sqrt f$ を $\bmod x^n$ で | `f.log(n)`、`f.exp(n)`、`f.pow(k, n)`、`f.sqrt(n)` |
| 多項式の商と余り（Euclid の除法） | `f / g`、`f % g`。両方なら `f.divmod(g)` |
| $f(x+c)$ の係数 | `f.taylor_shift(c)` |
| $f(c)$ の値 | `f.eval(c)` |
| 微分・積分 | `f.diff()`、`f.integral()` |

- **`div` と `/` は別物です。** `a.div(b, n)` は級数として $a/b\bmod x^n$ を求めます。`a / b`、`a % b`、`a.divmod(b)` は多項式の商と余りです。
- 精度 `n` を省いた `inv()`、`div(g)`、`log()`、`exp()`、`pow(k)`、`sqrt()` は、`size()` 項を求めます（`div(g)` は被除数の `size()`）。`F{0, 1}.exp()` は 2 項しか返しません。
- 非零項が少ない級数は、内部で自動的に速い経路を選びます。呼び出し側で切り替える必要はありません。結果は経路によらず同じです。
- `F f(n)` は長さ $n$ の零列、`F f{n}` は定数 $n$ だけの列です（波括弧は係数の列と読まれます）。

## 使用例

級数の先頭 $n$ 項です。入力はありません。

```cpp
#include <iostream>
#include "Math/FormalPowerSeries.hpp"

using F = FPS<>;

void print(const F& a) {
    for (int i = 0; i < int(a.size()); ++i)
        std::cout << a[i] << (i + 1 < int(a.size()) ? ' ' : '\n');
}

int main() {
    const F f{1, 1};         // 1 + x
    print(f.inv(5));         // 1 / (1 + x) mod x^5
    print(f.pow(3, 5));      // (1 + x)^3 mod x^5
    print(f.log(5));         // log(1 + x) mod x^5
    print(F{0, 1}.exp(4));   // exp(x) mod x^4
}
```

出力は次のとおりです。$-1$ は $998244352$、$1/2$ は $499122177$ のように、法 $998244353$ での値で表されます。

```
1 998244352 1 998244352 1
1 3 3 1 0
0 1 499122176 332748118 249561088
1 1 499122177 166374059
```

多項式の商と余り、平行移動、多数の積、代入です。

```cpp
#include <iostream>
#include "Math/FormalPowerSeries.hpp"

using F = FPS<>;

void print(const F& a) {
    for (int i = 0; i < int(a.size()); ++i)
        std::cout << a[i] << (i + 1 < int(a.size()) ? ' ' : '\n');
}

int main() {
    const F a{8, 5, 3, 1};              // x^3 + 3x^2 + 5x + 8
    const F b{1, 1};                    // x + 1
    const auto [q, r] = a.divmod(b);    // a / b、a % b と同じ
    print(q);                           // x^2 + 2x + 3
    print(r);                           // 5
    print(F{0, 0, 1}.taylor_shift(2));  // (x + 2)^2
    print(F::product({ F{1, 1}, F{2, 1}, F{3, 1} }));  // (x + 1)(x + 2)(x + 3)
    std::cout << a.eval(2) << '\n';     // a(2) = 8 + 10 + 12 + 8
}
```

出力は次のとおりです。

```
3 2 1
5
4 4 1
6 11 6 1
38
```

因子を 1 つずつ渡して積を作ります。`push` は `F` を、`push_reduced` は `std::uint32_t` の配列（係数の個数 `n` を添える）を取り込みます。途中でも `finish()` で、そこまでの積を取り出せます。

```cpp
#include <cstdint>
#include <iostream>
#include <vector>
#include "Math/FormalPowerSeries.hpp"

using F = FPS<>;

void print(const F& a) {
    for (int i = 0; i < int(a.size()); ++i)
        std::cout << a[i] << (i + 1 < int(a.size()) ? ' ' : '\n');
}

int main() {
    F::Product acc;
    acc.push(F{1, 1});                                   // x + 1
    const std::vector<std::uint32_t> raw{2, 1};          // x + 2。全項が [0, mod) の範囲
    acc.push_reduced(raw.data(), int(raw.size()));
    print(acc.finish());                                 // (x + 1)(x + 2)
    acc.push(F{3, 1});                                   // finish の後も追加できる
    print(acc.finish());                                 // (x + 1)(x + 2)(x + 3)
    acc.push(F{0});                                      // 定数 0 を掛ける。長さは変わらない
    print(acc.finish());
    acc.push(F{});                                       // 空の因子。以後の結果は空
    std::cout << acc.finish().size() << '\n';
}
```

出力は次のとおりです。

```
2 3 1
6 11 6 1
0 0 0 0
0
```

平方根は `std::optional` で返ります。実行時に決める法は、値を作る前に `set_mod` で決めます。

```cpp
#include <iostream>
#include "Math/FormalPowerSeries.hpp"

template<class T>
void print(const T& a) {
    for (int i = 0; i < int(a.size()); ++i)
        std::cout << a[i] << (i + 1 < int(a.size()) ? ' ' : '\n');
}

int main() {
    using F = FPS<>;
    // x^2 (1 + x) の平方根。精度 4 では x^3 の係数が決まらないので 0 になる。
    const auto g = F{0, 0, 1, 1}.sqrt(4);
    if (g) print(*g);
    // 3 は平方非剰余、x は最低次が奇数なので、どちらも根がない。
    std::cout << F{3}.sqrt().has_value() << ' ' << F{0, 1}.sqrt(2).has_value() << '\n';

    ModInt::set_mod(17);              // 値を作る前に法を決める
    print(FPS<ModInt>{0, 1}.exp(5));  // exp(x) mod x^5 を法 17 で
}
```

出力は次のとおりです。

```
0 1 499122177 0
0 0
1 1 9 3 5
```

## 操作早見表

`F` は `FormalPowerSeries<Mint>`、`f` と `g` は `F`、`c` は `Mint`（整数も渡せます）、`n` は精度、`k` は指数またはシフト量です。戻り値は新しい値です。`f` を書き換えるのは `shrink()` と、`F&` を返す複合代入（`+=`、`<<=` など）だけです。`std::vector` の構築子もそのまま使えます（`std::vector<Mint>` からの変換も可能です）。前提条件は「条件と規約」にまとめています。

### 要素と形

| 呼び出し | 戻り値 | 内容 |
| --- | --- | --- |
| `f.coeff(i)` | `Mint` | $x^i$ の係数。範囲外（負を含む）は 0 |
| `f.pre(n)` | `F` | 長さがちょうど $n$ の先頭 $n$ 項。足りない分は 0 で埋め、超える分は切り捨てる |
| `f.shrink()` | `void` | `f` 自身の末尾の 0 を除く（破壊的）。全部 0 なら空になる |
| `f.rev()` | `F` | 係数を逆順にした列。長さは同じで、末尾の 0 は先頭の 0 になる |
| `f.eval(c)` | `Mint` | $f(c)$。空なら 0 |
| `f << k`、`f >> k`（`<<=`、`>>=`） | `F` | $x^k$ を掛ける（低次に 0 を $k$ 個足す）。$x^k$ で割って切り捨てる（低次を $k$ 個捨てる。$k$ が長さ以上なら空） |

### 四則（多項式として厳密）

| 呼び出し | 戻り値 | 内容 |
| --- | --- | --- |
| `f + g`、`f - g`（`+=`、`-=`） | `F` | 長さは長いほう。末尾の 0 は除かない |
| `-f` | `F` | 符号反転 |
| `f + c`、`c + f`、`f - c`、`c - f`（`+=`、`-=`） | `F` | 定数項に加減する。空の `f` は長さ 1 の列になる |
| `f * c`、`c * f`、`f / c`（`*=`、`/=`） | `F` | 全係数に `c` を掛ける、`c` で割る |
| `f * g`（`*=`） | `F` | 多項式の積。長さは `f.size() + g.size() - 1`。どちらかが空なら空 |
| `f / g`、`f % g`（`/=`、`%=`） | `F` | 多項式の商、余り。末尾の 0 は除かれる |
| `f.divmod(g)` | `std::pair<F, F>` | `{商, 余り}`。末尾の 0 は除かれる |

### 級数（精度 $n$ を指定）

結果は長さがちょうど $n$ です。精度の省略形は表の右側に書いています。

| 呼び出し | 省略形 | 内容 |
| --- | --- | --- |
| `f.mul_trunc(g, n)` | なし | $fg\bmod x^n$ |
| `f.inv(n)` | `f.inv()` | $1/f\bmod x^n$ |
| `f.div(g, n)` | `f.div(g)` | $f/g\bmod x^n$ |
| `f.log(n)` | `f.log()` | $\log f\bmod x^n$ |
| `f.exp(n)` | `f.exp()` | $\exp f\bmod x^n$ |
| `f.pow(k, n)` | `f.pow(k)` | $f^k\bmod x^n$。`k` は非負の `long long`。引数の順は指数、精度 |
| `f.sqrt(n)` | `f.sqrt()` | `std::optional<F>`。$\sqrt f\bmod x^n$、根がなければ `std::nullopt` |

微分と積分は精度を取りません。

| 呼び出し | 戻り値 | 内容 |
| --- | --- | --- |
| `f.diff()` | `F` | $f^{\prime}=\sum if_ix^{i-1}$。長さは `max(0, size - 1)` |
| `f.integral()` | `F` | $\int f=\sum f_ix^{i+1}/(i+1)$（定数項 0）。長さは `size + 1`（空なら `{0}`） |

### 多項式

| 呼び出し | 戻り値 | 内容 |
| --- | --- | --- |
| `f.taylor_shift(c)` | `F` | $f(x+c)$ の係数。長さは `f` と同じ |
| `F::product(std::vector<F> polys)` | `F` | 全多項式の積。`std::move` で渡すと、ベクタのコピーを省ける |

因子を 1 つずつ渡す `F::Product` です。`F::Product acc;` で作り（空の積）、`acc.push(...)` と `acc.push_reduced(...)` で因子を足します。

| 呼び出し | 戻り値 | 内容 |
| --- | --- | --- |
| `acc.push(const F& f)` | `void` | 因子 `f` を足す。取り込み後は `f` が不要 |
| `acc.push_reduced(const std::uint32_t* src, int n)` | `void` | `src[0..n)` を係数列とする因子を足す。`n` は係数の個数。全項が $[0,M)$ のときだけ使える。取り込み後は `src` が不要 |
| `acc.finish()` | `F` | ここまでの全因子の積。`const` で、何度でも呼べる。呼んだ後も `push` できる |

## 条件と規約

### 規約

- 添字は次数です。`size()` は持っている係数の個数で、末尾に 0 があってもかまいません。`F{}` と `F{0, 0}` はどちらも多項式として 0 ですが、`==` は長さも比べるので等しくありません。多項式を比べる前に `shrink()` します。
- 精度 $n$ を取る関数は、$\bmod x^n$ の先頭 $n$ 項を返します。`f` が $n$ 項より短ければ足りない項を 0 とみなし、次数 $n$ 以上の項は使いません（`pre(n)` と同じ読み方です）。
- 精度 $n=0$ は空を返します。検査するのは $n$ と $k$ の範囲だけです（`pow` の $k\ge0$、`log` と `exp` の $n\le M$ を含む）。`sqrt(0)` は法の検査より前に、空の `F` を持つ `std::optional` を返します。`size() == 0` の `f` に省略形を呼ぶと精度 0 になり、同じく空を返します。
- 主な前提の違反は `assert` で検査し、例外にはしません。`NDEBUG` を定義すると検査されず、結果は不定です。法が素数であることなど、すべての前提を検査するわけではありません。畳み込みの長さの上限だけは `std::length_error` の例外です。

### 前提条件

| 操作 | 前提 |
| --- | --- |
| `pre(n)`、`mul_trunc(g, n)`、`inv(n)`、`div(g, n)`、`log(n)`、`exp(n)`、`pow(k, n)`、`sqrt(n)` | $n\ge0$ |
| `f << k`、`f >> k` | $k\ge0$ |
| `integral()` | `size()` $\lt M$（$1,\dots,$ `size()` が法のもとで可逆） |
| `inv(n)` | $f_0$ が可逆（素数の法なら 0 以外）。$n\ge1$ で `f` が空なのは不可 |
| `div(g, n)` | $g_0$ が可逆。`f` は空でもよい |
| `log(n)` | $f_0=1$、かつ $n\le M$ |
| `exp(n)` | $f_0=0$（空の `f` は 0 の列として扱える）、かつ $n\le M$ |
| `pow(k, n)` | $k\ge0$（$n=0$ でも検査する）。`f` の定数項に条件はない |
| `sqrt(n)` | 法が奇数（奇素数） |
| `divmod`、`/`、`%` | 除数が零多項式でない（末尾の 0 を除いて 1 項以上）。最高次の係数が可逆 |
| `taylor_shift(c)` | `size()` $\le M$ |
| `f / c`、`f /= c` | `c` が可逆 |
| `Product::push_reduced(src, n)` | $n\ge0$。$n\ge1$ なら `src[0..n)` が読めて、全項が $[0,M)$（範囲は検査しない） |
| `Product` 全般 | 実行時の法は、`Product` を作ってから最後の `finish()` までの間に変えない |

- $M$ は `Mint::mod()` です。$n\le M$ や `size()` $\lt M$ は、$1,\dots,n-1$ による割り算が必要な操作の条件です。$M\approx10^9$ では、メモリの制約のほうが先に効きます。$M$ が小さい型で使うときだけ意識してください。
- `log` は $f_0=1$ だけを扱います。一般の $f_0$ に対する $\log f_0$ は、法のもとでは求まらないためです。`exp` は $e^{f_0}$ が分からないので $f_0=0$ だけです。$e^{f_0}$ が既知の値 `C` なら、`(f - f[0]).exp(n) * C` で求まります。
- 法は素数を前提とします。`sqrt` は奇素数が必須です。合成数の法での動作は保証せず、テストもしていません。

### `inv`、`div`、`log`、`exp`

- `inv(n)` と `div(g, n)` は $n\gt M$ でも使えます。割り算が定数項（$f_0$、$g_0$）だけだからです。`log` と `exp` は $n\le M$ が必要です。
- `div(g, n)` の `f` と `g` の長さは自由です。足りない項は 0 とみなします。

### `pow`

- `pow(k, n)` の `k` は `long long` で、$k\ge0$ です。$n=0$ なら空です。
- $k=0$ は $1,0,0,\dots$（長さ $n$）です。`f` が零列でも同じで、$0^0=1$ です。
- $k\ge1$ で `f` が零列（空を含む）なら、零列（長さ $n$）です。
- 一般には $f=x^sh$（$h_0\ne0$）と書いて $x^{sk}h^k$ を求めます。$sk\ge n$ なら零列です。定数項が 0 でも使えます。
- 有効精度 $L=n-sk$ が標数 $M$ を超えるときは、係数を次数で割る操作（$1/i$）が使えないので二進累乗に切り替えます。経路の使い分けは「計算量」の節にあります。

### `sqrt`

$f=x^sh$（$h_0\ne0$）と書きます。根があるのは、**最低次 $s$ が偶数で、その係数 $h_0$ が法のもとで平方根を持つ**ときだけです。そうでなければ `std::nullopt` です。

- 先頭 $n$ 項がすべて 0（`f` が零列や空の場合を含む）なら、零列（長さ $n$）を持つ `std::optional` を返します。`nullopt` ではありません。
- 先頭 $n$ 項が非零で $s=0$ で根が存在するなら、$\bmod x^n$ の根はちょうど 2 つで、級数全体が互いに符号反転した $g$ と $-g$ です。例えば $(1+x)^2$ の根は $1+x$ と $-1-x$ で、全係数が反転します。返すのは最低次の係数の代表元（`val()`）が小さいほうで、もう一方は `-*g` です。
- $s>0$ のときは、最低次の係数が $\pm$ の二択であるうえに、**上位 $s/2$ 項は入力から決まりません**。$\sqrt f=x^{s/2}\sqrt h$ の $h$ は先頭 $n-s$ 項しか分からないので、位置 $n-s/2$ 以降の係数は自由です。この実装は、決まらない上位 $s/2$ 項を 0 に固定して 1 つだけ返します。固定して初めて根が 2 通りになります（入力が厳密な多項式でも同じです）。2 通りのうち、最低次の係数の代表元（`val()`）が小さいほうを返します。
- $n\gt M$ でも使えます。

### `diff` と `integral`

- `diff()` は定数項を捨てます。`size() > M` のとき、次数が $M$ の倍数の項は微分で 0 になります。
- `integral()` は定数項を 0 にします。`integral().diff()` は元の `f` に戻りますが、`diff().integral()` は定数項が 0 になります。

### `taylor_shift`

`f(x + c)` を同じ長さで返します。`size() <= 1` と `c == 0` は `f` のコピーです。階乗の逆元を使うので `size()` $\le M$ が必要です。

### `product` と `Product`

静的関数 `F::product(std::vector<F> polys)` は、全多項式の積を返します。中身は、`F::Product` に全因子を順に `push` して `finish()` を呼ぶだけです。因子を 1 つずつ作れる場合（入力を読みながら渡すなど）は `F::Product` を直接使うと、全因子を `std::vector` に持たずに済みます。

`F::Product` は `FormalPowerSeries` の公開のネスト型で、既定構築すると空の積（定数 1）です。

| 操作 | 内容 |
| --- | --- |
| `push(const F& f)` | `f` を因子に足す。値を内部の配列に写すので、呼び出しの後は `f` が不要 |
| `push_reduced(const std::uint32_t* src, int n)` | 長さ `n` の因子を足す。`n` は係数の個数（次数 + 1）。`src[0..n)` は呼び出しの間だけ読み、後は不要 |
| `finish() const` | 全因子の積を `F` で返す |

- `push_reduced` は、`src[i]` が全項 $[0,M)$（`Mint::mod()` 未満の非負整数）のときだけ使えます。範囲は検査しないので、外れると結果が正しくなりません。`n` は $0$ 以上です。$n=0$ では `src` を読まないので `nullptr` でもかまいません。`Mint` の値を作る手間を省いて、読んだ整数をそのまま渡すための入口です。`push` との違いはそこだけで、結果は同じです。
- `finish()` は `const` で、`Product` を変えません。何度でも呼べ、呼んだ後にさらに `push` できます。そのときの結果は、それまでの全因子の積です。呼ぶたびに積を作り直すので、返した `F` は `Product` と独立しています。
- 因子を 1 つも足していない（空積）と `{1}`（定数 1）を返します。
- 長さ 0 の因子（空の `F`、または `n = 0` の `push_reduced`）が 1 つでもあると、`finish()` は空の `F` を返します。位置や個数、ほかの因子は関係ありません。空は多項式として 0 です。空の因子を足した後の `push` は、因子を読まずに無視します。`Product` を作り直せば空積に戻ります。
- 長さ 1 の因子は定数として扱い、最後に全体へ掛けます。因子がすべて長さ 1 なら、定数の積だけの長さ 1 の列です。
- 空の因子がないとき、結果の長さは、因子の長さを $\ell_i$ として $1+\sum_i(\ell_i-1)$ です。因子の末尾に 0 があっても、定数の因子が 0（長さ 1 の零）でも、その長さは変わりません。長さ 1 の零を足すと、結果は同じ長さの零列になります。例えば `F::product({ F{2}, F{0, 1}, F{2, 3, 4}, F{0} })` は、長さ 4 の零列です。必要なら `shrink()` します。
- 法は変えません。`Product` は、`Mint` の法のもとで掛け算するだけです。実行時に決める法（`ModInt`、`DynamicModInt<Id>`）では、`Product` を作ってから最後の `finish()` までの間に `set_mod` を呼ばないでください。取り込み済みの係数は整数のまま保持され、法を変えても更新されないためです。法を変えるなら、新しい `Product` を作り直します。
- `std::length_error`（「長さの制限」）が `push` や `finish()` から出たあとの `Product` の状態は保証しません。作り直してください。
- `F::product` の引数は値渡しですが、因子は変更しません。`std::move` で渡すと、ベクタのコピーだけを省けます。因子の分のメモリは、`product` が戻るまで残ります。

### 長さの制限

- `size()`、精度、シフト量は `int` に収まる必要があります。内部で長さを `int` として扱うので、$2^{31}$ 以上の長さは扱えません。
- 積は [convolution](https://mkr33m.github.io/mkreem_library/Math/convolution.hpp.html) を使うので、出力長の上限があります。法によらず少なくとも $2^{24}=16777216$ で、超えると `std::length_error` です。詳しい上限と法ごとの違いはそのページを参照してください。
  - `f * g`、`f *= g` は、どちらも空でないとき `f.size() + g.size() - 1` が上限以下であること。
  - `product` と `Product` は、結果の長さが上限以下であること。途中の積は結果より長くならないので、結果が上限以下なら途中でも超えません。超えるときの `std::length_error` は、`push` と `finish()` のどちらからも出ることがあります。異なる段の積は `finish()` まで掛けません。空の因子が来る前に、`push` で実際に計算する途中の積が上限を超えると、`push` で例外が出る場合があります。
  - 精度を取る演算、`divmod`、`taylor_shift` は、長さ $n$ 以下の 2 つの列の積を内部で作ります。出力長は高々 $2n-1$ なので、$n\le2^{23}$（`divmod` と `taylor_shift` では入力の長さが $2^{23}$ 以下）なら上限に当たりません。それを超える精度では、内部の積が上限を超えうります。

## 計算量

$n$ は精度、$t$ は先頭 $n$ 項に含まれる定数項以外の非零係数の個数です（$t=0$ もあるので、疎な経路は $O(n(t+1))$ と書きます）。畳み込み 1 回は、長さ $n$ 程度で $O(n\log n)$ です。NTT 向きでない法でも、3 素数の NTT で同じ次数です。空間はどの操作も入力と出力の長さに比例する $O(n)$ です（`product` は引数のベクタの分を除いて、結果の長さに比例します。`Product` は下の説明のとおりです）。

| 操作 | 密な入力（Newton 法など） | 非零項が少ない入力 |
| --- | --- | --- |
| `f * g`、`mul_trunc`、`taylor_shift` | $O(n\log n)$ | なし |
| `inv(n)` | $O(n\log n)$ | $f$ が疎: $O(n(t+1))$ |
| `div(g, n)` | $O(n\log n)$ | $g$ が疎（$f$ は密でもよい）: $O(n(t+1))$ |
| `log(n)` | $O(n\log n)$ | $f$ が疎: $O(n(t+1))$ |
| `exp(n)` | $O(n\log n)$ | $f$ が疎: $O(n(t+1))$ |
| `sqrt(n)` | $O(n\log n)$ | $f$ が疎で $n-s\le M$: $O(n(t+1))$ |
| `pow(k, n)` | 下の表 | 下の表 |
| `divmod`、`/`、`%` | $O(N\log N)$ | なし |
| `eval`、`diff`、`integral`、`pre`、加減算、定数倍、シフト | $O(n)$ | なし |
| `product`、`Product` の `push` 全体 | $O(K+N\log^2N)$ | なし |
| `Product::finish()` | $O(N\log N+1)$（1 回あたり） | なし |

- 疎な経路に入るのは、$t$ が実装内部の上限以下のときだけです。上限は調整用の値で、仕様ではありません。入るとき $t$ は定数以下なので $O(n(t+1))=O(n)$ ですが、定数倍は $t$ に比例して増えます。どちらの経路でも結果は同じです。
- 疎かどうかは、`inv` では `f`、`div` では分母 `g`（先頭 $n$ 項）、`log` と `exp` では `f` で判定します。`pow` と `sqrt` では先頭の 0 を取り除いた残りの級数について、定数項以外の非零係数を数えます。`sqrt` は、これとは別に最低次の係数の平方根（Tonelli–Shanks）を求める時間がかかります。
- `log(n)` は $f^{\prime}/f$ の `div` と積分なので、疎な $f$ ならその `div` が疎な経路に入ります。`exp(n)` の疎な経路は [SparseFPSExp](https://mkr33m.github.io/mkreem_library/Math/SparseFPSExp.hpp.html) の `sparse_fps_exp` です。
- `divmod` は、被除数と除数の末尾の 0 を除くために、長さに比例する走査が別に要ります。除いたあとの長さを被除数 $N$、除数 $m$ とします。$N\lt m$ なら商は空、余りは末尾の 0 を除いた被除数で、$O(N)$ です。$N\ge m$ のときだけ商の長さ $N-m+1$ を使います。商と除数のどちらかが短いときは筆算で $O(m(N-m+1))$、それ以外は逆数を使い $O(N\log N)$ です。
- `product` と `Product` は、足した因子の個数を $K$、$N$ を最初の空因子より前の因子の次数 $\ell_i-1$ の総和（空因子がなければ全体）とします。因子が定数だけのときは $N=0$ で、長さ $N+1=1$ の列を扱います。小さい積は畳み込みを使わず直接計算します。`push` 1 回あたりは、繰り上がりの回数で重さが変わるので、上の時間は $K$ 回の合計です。
- `Product` の空間は、これまでに足した因子の積の長さ $N+1$ に比例する $O(N+1)$ です。足した因子のオブジェクト自体は持ちませんが、一次式は係数を最大 256 本分だけ一時的に保持します。内部では係数を `std::uint32_t` で持ち、部分変換結果を持つ段は、変換長 $z$ に対して $2z+1$ 語を保存します。どちらも $O(N+1)$ です。`finish()` は、結果のほかに各段のコピーと畳み込み用の作業領域も使うので、追加の空間も $O(N+1)$ です。`F::product` は、引数のベクタが戻るまで残る分が上乗せされます。

`pow(k, n)` は、先頭の 0 を $s$ 個取り除いた $f=x^sh$ について、有効精度 $L=n-sk$ で計算します。どの経路でも、長さ $n$ の出力とシフトに $O(n)$ かかります。次の順に最初に当てはまる経路が使われます。行 2 以降に入る前に、`f` が零列のとき、または $sk\ge n$ のときは零列を返します。

| 順 | 経路 | 条件 | 時間（$O(n)$ を除く） |
| --- | --- | --- | --- |
| 1 | 直接処理 | $k=0,1$ は列を作るだけ、$k=2$ は 1 回の `mul_trunc` | $O(n)$、$k=2$ は $O(n\log n)$ |
| 2 | 定数項だけ | $L\le M$ で、$M$ が $k$ を割り切る（$h^M=h(x^M)$ なので、$x^{sk}$ を除いた $h^k$ は定数項だけ。それを次数 $sk$ の係数に置く） | $O(\log k)$ |
| 3 | 疎な漸化式 | $L\le M$ で、$h$ の非零項が少ない | $O(Lt+\log k)$ |
| 4 | 二進累乗 | $L\gt M$（$1/i$ が使えず、対数微分の経路に入れない）、または少数の積で済む小さい $k$ | 打ち切り積を $O(\log k)$ 回。$O(L\log L\cdot\log k)$ |
| 5 | 対数微分と $\exp$ 型の Newton 法 | 上のどれでもない | $O(L\log L)$ に $h_0^k$ の $O(\log k)$ が加わる。$k$ にほとんど依らない |

$M\approx10^9$ の型では $L\gt M$ にならないので、二進累乗になるのは $k$ が小さいときだけです。精度が標数を超えるのは、小さい法の型だけです。

## 原理

### 積の一部だけを求める

Newton 法の各段で必要なのは、積の一部の係数だけです（逆数の更新なら $fg_m$ の $[m,2m)$ 項）。長さ $z$ の巡回畳み込みは $x^z=1$ と見なし、$z$ 以上の項が下位に折り返します。折り返した項が不要な範囲に収まる最小の 2 冪を変換長にすると、積全体を作るより短い変換で済みます。この経路を使えるのは、$M-1$ が 64 の倍数となる素数の法（$998244353$ など。動的な法では実行時の値が $998244353$ のとき）です。それ以外の法では、通常の畳み込みで積全体を求めてから必要な範囲を切り出します。結果は同じです。

### 変換の再利用と必要な半分だけの復元

Newton 法の各段は、同じ列との積を続けて求めます。次の 3 つの経路を使うと、各段の変換と作業を減らせます。どれも、法がコンパイル時に決まる NTT 向きの素数（$998244353$ など。$M\lt2^{30}$）で、AVX2 が使え、変換長が 128 以上のときだけです。そうでなければ上の「一部だけを求める」経路に戻り、結果は同じです。動的な法はこの経路に入りません。

- **変換の再利用。** 段の途中で作った列の変換結果（逆数の更新なら $g_m$ の下位 $m$ 項、`exp` と `pow` なら $g$ と $h$）を、同じ段の次の積でもう一度使います。再利用するのは、変換長 $2m$ が法の容量内で、延ばす補正項数 $k$ が $m/2$ より大きい段だけです。`exp`、`pow`、`sqrt` の段は、さらに $m\ge128$ が要ります。それ以外の段は「一部だけを求める」経路です。作業用の配列は、`inv` や `exp` などの 1 回の呼び出しの中で、全段で使い回します。
- **上半分だけの復元。** 長さ $2m$ の巡回畳み込みでは、$m$ 項の列と最大 $2m$ 項の列の積の $x^{2m}$ 以上の項が、下位の $[0,m-1)$ に折り返します。必要な $[m,2m)$ 項には届かないので、上半分だけを取り出せば足ります。
- **下半分だけの復元。** 積 $P=P_0+x^mP_1$（$P_0$ と $P_1$ は $m$ 項以下）の下位 $m$ 項 $P_0$ だけが要るときです。長さ $2m$ の変換は、$x^{2m}-1=(x^m-1)(x^m+1)$ の 2 つの剰余を同時に与えます。$x^m=1$ と見た剰余が $P_0+P_1$、$x^m=-1$ と見た剰余が $P_0-P_1$ なので、2 つの和の半分が $P_0$ です。上位の $P_1$ は作りません。長さ $m$ の変換が残っていれば、$x^m=1$ 側はそれを使えます。

`inv` が続けて行う 2 回の積（$fg_m$ と $g_m\delta$）では、最初の中間積の倍率の補正（逆変換と Montgomery 還元による倍率の補正）を延期します。次の積の終段で、符号反転も含めてまとめて 1 回だけ補正します。

AVX-512F を有効にしてコンパイルしたときに限り、AVX2 の経路のうち、4 分割した各区間が 16 項以上のとき、16 項ずつ処理します。それ以外の環境でも、同じ API と結果です。

自前の固定法の `ModInt` では、必要な長さの係数が `size()` として連続して揃っていれば、作業用の配列へ写さずに、NTT の初段が係数を直接読みます。足りないときは 0 を補って写します。結果は同じです。

### 逆数

$g_m=1/f\bmod x^m$ とし、必要な精度を $n$ として、$fg_m=1+x^m\delta\pmod{x^{\min(2m,n)} }$ と書きます。

$$g_{2m}\equiv g_m\,(1-x^m\delta)\equiv g_m-x^m\,(g_m\delta\bmod x^m)\pmod{x^{\min(2m,n)} }$$

$fg_{2m}\equiv1-x^{2m}\delta^2\equiv1\pmod{x^{\min(2m,n)} }$ なので、精度は $\min(2m,n)$ 項になります。最後の段で $n\lt 2m$ のときは、更新後の積が 1 になるのは $\bmod x^{\min(2m,n)}$ まで、つまり $n$ 項までです。$\delta$ は $fg_m$ の $[m,2m)$ 項、上位の $m$ 項は $g_m\delta$ の下位 $m$ 項の符号反転です。

延ばす項数は、その段で必要な分だけです。$g$ は $m$ 項から $m+k$ 項（$k=\min(m,n-m)$）に延ばし、$n$ 項になった時点で終わります。2 冪まで延ばして切り捨てることはしません。$\delta$ も下位 $k$ 項だけを求め、$g_m\delta$ も下位 $k$ 項だけを求めます。`exp` と `sqrt` が持つ逆数 $h$ も、次の段が使う項数（次の段の $k$）まで延ばします。

### 級数の商

$2m\ge n$ を満たす最小の 2 冪を $m$ とし、$h=1/g\bmod x^m$ を求めます。

$$q_0=fh\bmod x^m,\qquad f-gq_0=x^mr\pmod{x^n},\qquad q=q_0+x^m\,(rh\bmod x^{n-m})$$

$f/g=q_0+x^mr/g$ で、$n-m\le m$ なので $h$ だけで足ります。$f\cdot(1/g)$ を精度 $n$ まで作るより、逆数が約半分の精度で済みます。

変換が使える法では、$q_0=fh$ と $rh$ で $h$ の変換を共用します。$f-gq_0$ は、$q_0$ と $g$ の長さ $2m$ の巡回積から、上半分の $[m,n)$ 項だけを取り出して作ります。

### log

ここでは定数項 1 の級数 $f$ に対して $\log f=\int f^{\prime}/f$ を定義し、結果の定数項は 0 とします（有限体では、任意の定数 $f_0$ の $\log f_0$ を前提にしません）。$f^{\prime}/f$ を $n-1$ 項求めて積分すると $n$ 項になります。積分は定数項を 0 にするので、$f_0=1$ が必要になります。

密な $f$ で級数の商の変換が使えるときは、$D=x\,d/dx$ を使って積分も商に含めます。分子を $Df=xf^{\prime}$ にすると、$Df/f$ の第 $i$ 項は $\log f$ の第 $i$ 項の $i$ 倍です。そこで、商を書き出すときに $i$ で割れば、積分したことになります。この割り算は $i\ge1$ の項だけで、定数項は 0 のままです。分子の係数 $if_i$ は商が読む位置でその場で作るので、$f^{\prime}$ の配列を作りません。変換が使えないとき、疎な $f$、$n\lt128$ のときは、上の $f^{\prime}$ の `div` と積分です。

### exp

$g\mapsto g\,(1+f-\log g)$ が Newton 法の更新です。$\log g_m$ を直接求める代わりに、$D=x\,d/dx$（係数に次数を掛ける）を使います。必要な精度を $n$、$h=1/g_m\bmod x^m$ として、次が $\bmod x^{\min(2m,n)}$ で成り立ちます。

$$f-\log g_m\equiv D^{-1}\bigl((g_m\,Df-Dg_m)\,h\bigr)\pmod{x^{\min(2m,n)} }$$

$g_m\equiv\exp f\pmod{x^m}$ なので、括弧の中の分子は下位 $m$ 項が 0 です。必要なのは $[m,2m)$ 項だけで、$Dg_m$ の次数は $m$ 未満なので分子は $g_m\,Df$ の $[m,2m)$ 項になります。$D^{-1}$ は係数を次数で割る操作（定数項は 0）で、$n\le M$ が要る理由です。$f-\log g_m\equiv x^mE$ とおくと、更新は次のとおりです。

$$g_{2m}\equiv g_m+x^m\,(g_mE\bmod x^m)\pmod{x^{\min(2m,n)} }$$

$h$ は各段で、逆数の更新と同じ式で、次の段が使う項数まで延ばします。

$k=\min(m,n-m)$ とすると、最終段（$n-m\lt m$）では $h$ は $1/g_m\bmod x^k$ があれば足ります。更新が必要なのは $[m,m+k)$ 項だけだからです。

変換を使える段では、$d=Df$ とおいて、$Dg=dg$ の補正を次のように求めます（`pow` も同じ式を別の $d$ で解きます）。$d$ を下位 $m$ 項と残りに分けて $d=d_0+x^md_1$ とします。$g_m$ は $Dg_m\equiv d\,g_m\pmod{x^m}$ を満たすので、$d_0g_m$ の下位 $m$ 項は $Dg_m$ と一致します。長さ $m$ の巡回積は下位 $m$ 項と $[m,2m)$ 項を足したものなので、そこから $Dg_m$ を引くと、$d_0g_m$ の $[m,2m)$ 項だけが残ります。これを $r$ とします。分子を $x^m$ で割ると $(d\,g_m-Dg_m)/x^m\equiv r+d_1g_m\pmod{x^m}$ で、$g_mh\equiv1$ なので、$h$ を掛けたときの $d_1g_m$ の項は $d_1$ に戻ります。$u=rh\bmod x^k$ とすると、$i\lt k$ について次のとおりです。

$$E_i=\frac{u_i+d_{1,i} }{m+i}$$

次に、$g_mE$ の下位 $k$ 項を求めます。$d_0g_m$ の巡回積のために作った $g_m$ の長さ $m$ の変換を、「下半分だけの復元」でもう一度使います。$h$ の変換は、$rh$ の積と $h$ の延長で共用します。条件を満たさない段は従来どおり、$g_mDf-Dg_m$ の $[m,2m)$ 項、$h$ との積、$g_mE$ の下位を「一部だけを求める」経路で求めます。

補正のあと、次の段のために $h$ を `next` 項延ばします。変換を使える段で `next` が $m/2$ を超えるときは、この段に残った変換を再利用します。更新前の $g_m h=1+x^mU$（$g_m$、$h$ はどちらも $m$ 項）なので、$g_m$ と $h$ の変換から長さ $m$ の巡回積 $1+U$ を取り出せます。$g_m(1+x^mE)$ に更新すると $h$ の追記分は $-h(U+E)$ の下位 `next` 項になり、新しく $g$ の変換を作らずに求まります。`next` が小さいときは、通常の逆数の延長で足ります。`sqrt` の更新は従来どおりです。

### pow

$f=x^sh$（$h_0\ne0$）と書くと、$k\ge1$ で次が成り立ちます。

$$f^k=x^{sk}\,h_0^k\exp\bigl(k\log(h/h_0)\bigr)$$

有効精度 $L$ が $M$ 以下なら、$j\lt M$ の範囲で $\binom kj\bmod M$ が $k\bmod M$ だけで決まる（Lucas の定理）ので、$\log$ の値に掛ける指数を $k\bmod M$ にしてよく、$k$ が $10^{18}$ でも $\log$ と $\exp$ の 1 組分（下の対数微分の 1 回）で済みます。$h_0^k$ は $k$ のまま計算します。$L\gt M$ だと、$\log$ と $\exp$ に必要な $1/i$ が $i=M$ で存在しない（$M$ の倍数に逆元がない）ので、二進累乗にします。

密な場合の実装は、$\log$ と $\exp$ を別々に呼びません。$D=x\,d/dx$ とすると、$y=h^k$ は次を満たします。

$$Dy=k\,\frac{Dh}{h}\,y,\qquad y_0=h_0^k$$

右辺の係数 $d=k\,Dh/h\bmod x^L$ を、級数の商 1 回で求めます。あとは `exp` と同じ Newton 法（$Dg=dg$ を解く）に渡します。$\log$ の最後の積分と、$\exp$ の最初の微分（$Df$）が打ち消し合うので、どちらも作りません。$\exp$ のときは $d=Df$、$g_0=1$ で、同じ解き方です。

商の変換が使えるときは、$Dh$ の係数 $ih_i$ を商が読む位置でその場で作り、商を書き出すときに $k$（法のもとの値）を掛けます。$Dh$ や $k\,Dh$ の配列を作りません。変換が使えないときは、分子 $kDh$ の第 $i$ 項 $ki\,h_i$ を作ってから級数の商を求めます。`exp` の節の補正は、$d$ がどちらの作り方でも同じです。

$h$ の非零項が少ないときは、$y=h^k$ が $hy^{\prime}=kh^{\prime}y$ を満たすことを使い、係数を低い次数から決めます。

$$i\,h_0\,y_i=\sum_{j\ge1}\bigl((k+1)j-i\bigr)h_jy_{i-j}$$

和は非零の $h_j$ だけ取り、1 係数あたり $O(t)$ です。$i\lt L$ の割り算が要るので、$L\le M$ のときに限ります。

### sqrt

$f=x^sh$（$h_0\ne0$）のとき $\sqrt f=x^{s/2}\sqrt h$ です。$s$ が奇数なら $f$ は平方にならないので根がありません。$h$ の根を、Newton 法で求めます。

$g_m^2\equiv h\pmod{x^m}$ から、$g_{2m}=g_m+(h-g_m^2)/(2g_m)$ で精度を倍にします。$h-g_m^2\equiv x^m\varepsilon$、$1/g_m\bmod x^m$ を $u$ とすると、必要な精度を $L$ とします。この節の $L$ は $n-s$ で、`pow` の $L$ とは別です。次の式になります。

$$g_{2m}\equiv g_m+x^m\,\frac{\varepsilon u\bmod x^m}{2}\pmod{x^{\min(2m,L)} }$$

変換が使える法では、$\varepsilon$ を長さ $2m$ の平方で作らず、長さ $m$ の巡回平方で作ります。$g_m^2\equiv h\pmod{x^m}$ なので、$v=g_m^2$ とおくと、$v$ の下位 $m$ 項は $h$ と一致します。$c$ を $g_m$ の長さ $m$ の巡回平方（$x^m=1$ と見なした積）とすると、第 $i$ 項（$i\lt m$）は $c_i=v_i+v_{m+i}$ です。$v_i=h_i$ より $v_{m+i}=c_i-h_i$ と上位 $m$ 項が復元できて、次を得ます。

$$\varepsilon_i=h_{m+i}-v_{m+i}=h_i+h_{m+i}-c_i$$

$\varepsilon/2$ に $u$ を掛けて下位を取れば、更新ができます。$u$ は $g$ の逆数です。$k=\min(m,L-m)$ とすると、最終段では $u=1/g_m\bmod x^k$ で足ります。`exp` と同様に延ばし、変換が使える段（変換長が法の容量内で補正項数が十分な段）では変換を共用します。

$g_0=\sqrt{h_0}$ は Tonelli–Shanks で求めます（Euler の判定 $h_0^{(M-1)/2}=1$ が平方剰余の条件です）。非零項が少ないときは、$k=1/2$ の漸化式（上の `pow` と同じ式）を使います。

### 多項式の商と余り

被除数 $f$ と除数 $g$ の、末尾の 0 を除いた長さを $N$、$m$ とします。$N\lt m$ なら商は空で、余りは $f$ 自身です。$N\ge m$ のときは商の長さを $\ell=N-m+1$ とし、係数列を逆順にした級数を $f^R$ のように書くと、$f=qg+r$（$r$ は $m-1$ 項以下）から次が成り立ちます。

$$f^R\equiv q^R\,g^R\pmod{x^\ell}$$

$g^R$ の定数項は $g$ の最高次の係数で、可逆です。$q^R=f^R/g^R\bmod x^\ell$ を級数の商で求めて逆順にし、$r=f-qg$ は下位 $m-1$ 項だけ計算します。$g^R$ は先頭の $\min(m,\ell)$ 項しか使いません。

$r$ の次数は $m-1$ 未満なので、$qg$ の位置 $m-1$ 以上の係数は $f$ と一致します。そこで、$z\ge\max(m,\ell)$ の最小の 2 冪を変換長とする巡回畳み込みで $qg$ を作り、折り返した分を $f$ から引き戻します。$v=qg$ とおき、巡回畳み込みを $c$ とします。位置 $i$ は $c_i=v_i+v_{i+z}$ で、$i+z\ge m-1$ だから $v_{i+z}=f_{i+z}$ です。

$$r_i=f_i-c_i+f_{i+z}\qquad(0\le i\lt m-1,\ i+z\lt N)$$

$i+z\ge N$ の項は $f_{i+z}$ を足しません。変換長を $qg$ の長さ $N$ 以上にしなくて済みます。この経路に入るのは、変換が使える法で、折り返しが実際に起き、$m$ と $\ell$ が変換長に比べて極端に小さくないときだけです。それ以外では、$qg$ の下位 $m-1$ 項を「一部だけを求める」経路で求めて引きます。結果は同じです。

### 平行移動

$f(x+c)$ の $x^j$ の係数は次のとおりです。

$$\frac1{j!}\sum_{i\ge j}\bigl(i!\,f_i\bigr)\frac{c^{i-j} }{(i-j)!}$$

$a_i=i!\,f_i$ を逆順にした列と、$b_k=c^k/k!$ の積の下位 $n$ 項だけで求まります。積 1 回と $O(n)$ の前計算です。$(n-1)!$ の逆元が要るので $n\le M$ です。

前計算の階乗、階乗の逆元、$c^i$ は、前の値に掛け続ける鎖です。$n\ge1024$ で、法がコンパイル時に決まる NTT 向きの素数（$M-1$ が 64 の倍数）、かつ $n$ が変換長の上限の半分以下（$998244353$ なら $n\le2^{22}$）のときは、階乗と階乗の逆元について、添字 $1,\dots,n-1$ を長さ $w=\lfloor(n-1)/8\rfloor$ の 8 区間と余りに分け、各区間を独立に求めます。冪 $c^i$ は区間ではなく、添字を 8 で割った余りで分けます。

- 区間 $j$ の階乗の部分積は、その区間の中だけで掛けます。$a_i=i!\,f_i$ に必要な「前の区間までの積」は、あとから区間の境界ごとに掛けて直します。
- 逆元は全体の階乗 $(n-1)!$ の 1 回だけです。そこから各区間を下向きに伸ばして、階乗の逆元を並べます。
- $c^i$ は、添字を 8 で割った余りごとの 8 本の列に分け、$c^0,\dots,c^7$ から $c^8$ ずつ掛けて求めます。

積は畳み込みの作業領域に直接書き込みます。条件に合わないときは、1 本の鎖で前計算して `mul_trunc` します。結果は同じです。

### 多数の積

`Product` は、因子を `push` するたびに次のように積をまとめます。因子の次数は $d=\ell-1$ です。次数が $(2^{j-1},2^j]$ の範囲にある積を、段 $j$ に高々 1 個だけ置きます（次数 1 は段 0）。同じ段に 2 個目が来たら掛けて、より上の段に移します。段 $j$ の 2 つの積の次数和は $(2^j,2^{j+1}]$ に入るので、掛けた結果は必ず段 $j+1$ に収まります。2 進数の繰り上がりと同じ動きで、掛ける 2 つは次数が 2 倍未満しか違いません。各因子が掛けられるのは $O(\log N)$ 回なので、合計は $O(N\log^2N)$ です。

- 法がコンパイル時に決まり $2^{30}$ 未満のとき、段 5 まで（次数 32 以下の積）は、畳み込みを使わず 64 bit の整数で直接計算します。
- 段 6 以上は、固定の NTT 向きの素数の法（$M\lt2^{30}$）で、変換長が法の容量内、かつ AVX2 が使えるとき、変換長 $2^{j+1}$ の巡回畳み込みで掛けます。次数和がちょうど $2^{j+1}$ のときは積の長さが $2^{j+1}+1$ になり、最高次の係数が定数項に折り返します。折り返す最高次の係数だけを先に別に求めて、あとで戻します。それ以外の法は、通常の畳み込みです。
- 上の NTT で掛けるとき、変換長 $z=2^{j+1}$ が $2^{20}$ 以下なら、結果の係数のほかに、8 項ずつまで分割した部分変換結果も、次の段のために保存します。保存領域は $2z+1$ 語です。次の段で再利用するには、その段の変換長 $2z$ も $2^{20}$ 以下で高速経路が使え、掛ける 2 つの入力の両方に保存された結果があることが必要です。片方だけのときは、どちらも普通に変換します。`finish()` が読むのは係数の部分だけです。
- 長さ 1 の因子は、`push` の時点で定数 `scalar` に掛け合わせ、段には入れません。
- 長さ 2 の因子（一次式）は、固定法が $10^9+7$ 以下のとき、段に入れずに内部の配列へ貯めます。通常は 32 本たまるたびに、平衡木で掛けて次数 32 の積にし、段に渡します。AVX2 が使えて法が奇数のときは、64 本ずつの 4 組（計 256 本）を、64 bit の列に並べて同時に掛け、次数 64 の積 4 つを順に段に渡します。各段の Montgomery 還元で積に余る定数倍は、`scalar` に掛け込みます。
- 段に入れる積の次数が 3、5、6、7 のときは、貯めてある一次式を必要な本数だけ掛け足して、次数を 4 または 8 にそろえます（本数が足りなければ、そのままです）。次数がちょうど 2 冪で同じ長さの積どうしは、段 5 までの直接計算で速く掛けられるためです。
- `finish()` は、貯めたままの一次式を掛け、続けて残っている段を下から順に掛けて、最後に `scalar` を 1 回だけ全体に掛けます。段は変えないので、`finish()` の後に `push` を続けられます。
- 空の因子は、その旨を覚えておき、以後の `push` を無視します。`finish()` は空を返します。
- 長さ 2 以上の因子は `std::uint32_t` の配列に写して取り込みます（長さ 1 は scalar に直接掛けます）。`push_reduced` は `Mint` を経由せずに同じ配列へ直接写します。

`F::product(polys)` は、`polys` の因子を `push` し、最後に `finish()` します。

## 関連ページ

- [SparseFPSExp](https://mkr33m.github.io/mkreem_library/Math/SparseFPSExp.hpp.html): 疎な級数の $\exp$ 専用です。`exp(n)` は、先頭 $n$ 項の非零項が少ないと内部で `sparse_fps_exp(n, terms)` に切り替えます。FPS が要らず疎な級数の $\exp$ だけが必要なら、`Math/SparseFPSExp.hpp` を単独で include して直接呼べます。項の渡し方と AVX2 の経路はそのページを参照してください。`pow` と `sqrt` の疎な経路は別の漸化式で、`sparse_fps_exp` は使いません。
- [convolution](https://mkr33m.github.io/mkreem_library/Math/convolution.hpp.html): `f * g` は `::convolution<Mint>(f, g)` で、`mul_trunc` と Newton 法の各段の積も同じ NTT を使います。出力長の上限、`std::length_error`、法ごとの方式はそのページの記述が正です。畳み込みだけが目的なら、FPS を介さず `::convolution` を直接使えます。
- [ModInt](https://mkr33m.github.io/mkreem_library/Math/ModInt.hpp.html): 法の指定、実行時の法を変えるときの注意（`set_mod` 後は値を作り直す）、`inverse_table` はそのページを参照してください。

## テスト

`tests/verify/fps/` の 8 問は、すべて `FPS<ModInt998244353>`（`io.hpp` の `Poly`）で解きます。`io.hpp` は入出力の補助で、ライブラリの一部ではありません。

| テスト | 問題 | 使う API |
| --- | --- | --- |
| [`inv_of_formal_power_series`](https://mkr33m.github.io/mkreem_library/tests/verify/fps/inv_of_formal_power_series.test.cpp.html) | [inv_of_formal_power_series](https://judge.yosupo.jp/problem/inv_of_formal_power_series) | `inv()` |
| [`log_of_formal_power_series`](https://mkr33m.github.io/mkreem_library/tests/verify/fps/log_of_formal_power_series.test.cpp.html) | [log_of_formal_power_series](https://judge.yosupo.jp/problem/log_of_formal_power_series) | `log()` |
| [`exp_of_formal_power_series`](https://mkr33m.github.io/mkreem_library/tests/verify/fps/exp_of_formal_power_series.test.cpp.html) | [exp_of_formal_power_series](https://judge.yosupo.jp/problem/exp_of_formal_power_series) | `exp()` |
| [`pow_of_formal_power_series`](https://mkr33m.github.io/mkreem_library/tests/verify/fps/pow_of_formal_power_series.test.cpp.html) | [pow_of_formal_power_series](https://judge.yosupo.jp/problem/pow_of_formal_power_series) | `pow(k)`（`k` は `long long`） |
| [`sqrt_of_formal_power_series`](https://mkr33m.github.io/mkreem_library/tests/verify/fps/sqrt_of_formal_power_series.test.cpp.html) | [sqrt_of_formal_power_series](https://judge.yosupo.jp/problem/sqrt_of_formal_power_series) | `sqrt()`。`nullopt` のとき `-1` を出力 |
| [`division_of_polynomials`](https://mkr33m.github.io/mkreem_library/tests/verify/fps/division_of_polynomials.test.cpp.html) | [division_of_polynomials](https://judge.yosupo.jp/problem/division_of_polynomials) | `divmod`。商と余りの長さ、商、余りの順に出力 |
| [`polynomial_taylor_shift`](https://mkr33m.github.io/mkreem_library/tests/verify/fps/polynomial_taylor_shift.test.cpp.html) | [polynomial_taylor_shift](https://judge.yosupo.jp/problem/polynomial_taylor_shift) | `taylor_shift(c)` |
| [`product_of_polynomial_sequence`](https://mkr33m.github.io/mkreem_library/tests/verify/fps/product_of_polynomial_sequence.test.cpp.html) | [product_of_polynomial_sequence](https://judge.yosupo.jp/problem/product_of_polynomial_sequence) | `FPS<>::Product`。入力を配列に先読みし、次数 $d$ の多項式を $d+1$ 項で読んで、読んだ整数をそのまま `push_reduced` に渡して、最後に `finish()` を書き出す |

回帰テストは `tests/formal_power_series.cpp` です。乱数の級数を、定義どおりの愚直な計算と比べます。

- 長さは 2 冪の前後を含む境界付近と乱数で、非零項が少ない入力と密な入力の両方を使います。
- 主な演算（積、逆数、商、`exp`、`log`、`pow`、`sqrt`、`divmod`、`taylor_shift`、`product` など）を、定義どおりの計算と比べます。
- 長さ $1024$ 以上の級数では、`inv`、`div`、`sqrt`、`pow`、`taylor_shift`、`exp` と `log`、`divmod` が互いに逆の関係になることを確かめます（例: `inv` と積、`taylor_shift(-11)` の後に `taylor_shift(11)`）。変換を再利用する経路や、`taylor_shift` の区間分割に入る長さを含みます。
- `Product` は、因子を 1 つ足すたびに `finish()` を呼び、そこまでの積を愚直な積と比べます。`push` と `push_reduced` の両方、次数が $2$ の冪の前後、末尾が 0 の因子、長さ 1 の零、空の因子、空積を使います。法は $998244353$、$1000000007$、$1004535809$ です。動的な法では、$998244353$、$1000000007$、$998244353$ の順に `set_mod` して、そのたびに `Product` を作り直します。
- 一次式のまとめ方は、一次式だけを 1024 個足す検査で調べます。$31,32,33,127,128,129,255,256,257,512,1024$ 個目で `finish()` を愚直な積と比べます。前半 512 個は同じ式、後半は乱数です。法は $998244353$、$1000000007$ のほか、$257$ と $167772161$ も使います。
- 部分変換結果を持つ段は、次数列 $(64,64,64,64)$、$(33,34,63,64)$（34 の因子は末尾が 0）、$(128,64,64)$、$(64,64,128)$ と、一次式と小さい次数の混在（次数をそろえる併合を含む）を、因子を 1 つ足すたびに愚直な積と比べます。部分変換結果を片方だけ持つ場合、両方持つ場合、最高次の折り返しを含みます。$1+x$ を 16384 個足した積は、$8192$ 個目と $16384$ 個目で `pow` と比べます。
- 密な `log` と `pow` の分子を作る経路は、97 項の短い入力を精度 $192$ から $512$ までで試し、`log` を `diff`、`div`、`integral` の組合せと、`pow(31)` を `log` と `exp` の組合せと比べます。258 項の `pow(k)`（$k=1,\dots,17$）は反復した積と、`inv` と `div` は精度 $128$ から $500$ までで積と比べます。
- `exp` と密な `pow` で $h$ を延ばす項数が $m/2$ をまたぐ精度（$447,448,449$、$895,896,897$、$1791,1792,1793$、$3585$）では、`exp` の導関数が `f.diff()` と `exp` の積に一致することと、`pow(33)` が `pow(32)` と `f` の積に一致することを確かめます。
- 級数の演算の法は $998244353$、$1000000007$、動的な法、小さい素数 $17$ です。$17$ では精度が標数を超える場合も確かめます。
- 境界は、精度 0、空と零の級数、$0^0$、非常に大きい $k$ の `pow`、根のない `sqrt`、`product` の空積や空の因子などです。
