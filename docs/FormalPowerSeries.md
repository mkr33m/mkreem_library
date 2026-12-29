---
title: FormalPowerSeries
documentation_of: //Math/FormalPowerSeries.hpp
---

形式的冪級数（FPS）$f=\sum_{i\ge0}f_ix^i$ の先頭 $n$ 項に対する逆数・商・$\log$・$\exp$・冪・平方根と、多項式の積・商・余り・平行移動を、素数の法 $M$ のもとで求めます。`FormalPowerSeries<Mint>` は `std::vector<Mint>` を継承した型で、`f[i]` が $x^i$ の係数です（添字は次数）。別名 `FPS<Mint>` もあります。どちらも `Mint` の既定は `ModInt998244353` なので、`FPS<>` は法 $998244353$ の型です。

`#include "Math/FormalPowerSeries.hpp"` だけで使えます（C++17 以上。ACL は不要）。係数には [ModInt](https://mkr33m.github.io/mkreem_library/Math/ModInt.hpp.html) の型を使います。法が定数なら `ModInt998244353`、`ModInt1000000007`、`StaticModInt<M>`、実行時に決めるなら `ModInt`（`DynamicModInt<>`）や `DynamicModInt<Id>` です。`Math/ModInt.hpp`、[convolution](https://mkr33m.github.io/mkreem_library/Math/convolution.hpp.html)、[SparseFPSExp](https://mkr33m.github.io/mkreem_library/Math/SparseFPSExp.hpp.html) も読み込まれ、`all_includes.hpp` にも含まれます。

## 目的別の使い分け

| やりたいこと | 使うもの |
| --- | --- |
| 多項式の積（厳密） | `f * g`（長さ `f.size() + g.size() - 1`）。多数の多項式の積は `FPS<>::product` |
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
| `F::product(std::vector<F> polys)` | `F` | 全多項式の積。`std::move` で渡すとコピーしない |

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
- 有効精度 $L=n-sk$ が標数 $M$ を超えるときは、$\log$ と $\exp$ が使えないので二進累乗に切り替えます。経路の使い分けは「計算量」の節にあります。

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

### `product`

静的関数 `F::product(std::vector<F> polys)` は、全多項式の積を返します。

- 因子を 1 つも渡さない（空積）と `{1}`（定数 1）を返します。
- 長さ 0 の因子（空の `F`）が 1 つでもあると、空の `F` を返します。位置や個数、ほかの因子は関係ありません。空は多項式として 0 です。
- 長さ 1 の因子は定数として扱い、最後に全体へ掛けます。因子がすべて長さ 1 なら、定数の積だけの長さ 1 の列です。
- 空の因子がないとき、結果の長さは、因子の長さを $\ell_i$ として $1+\sum_i(\ell_i-1)$ です。因子の末尾に 0 があっても、定数の因子が 0 でも、その長さは変わりません。例えば `F::product({ F{2}, F{0, 1}, F{2, 3, 4}, F{0} })` は、長さ 4 の零列です。必要なら `shrink()` します。
- 引数は値渡しで、因子は内部で移動して使います。渡した後に因子が要らなければ `std::move` で渡すと、コピーを省けます。

### 長さの制限

- `size()`、精度、シフト量は `int` に収まる必要があります。内部で長さを `int` として扱うので、$2^{31}$ 以上の長さは扱えません。
- 積は [convolution](https://mkr33m.github.io/mkreem_library/Math/convolution.hpp.html) を使うので、出力長の上限があります。法によらず少なくとも $2^{24}=16777216$ で、超えると `std::length_error` です。詳しい上限と法ごとの違いはそのページを参照してください。
  - `f * g`、`f *= g` は、どちらも空でないとき `f.size() + g.size() - 1` が上限以下であること。
  - `product` は、結果の長さが上限以下であること。
  - 精度を取る演算、`divmod`、`taylor_shift` は、長さ $n$ 以下の 2 つの列の積を内部で作ります。出力長は高々 $2n-1$ なので、$n\le2^{23}$（`divmod` と `taylor_shift` では入力の長さが $2^{23}$ 以下）なら上限に当たりません。それを超える精度では、内部の積が上限を超えうります。

## 計算量

$n$ は精度、$t$ は先頭 $n$ 項に含まれる定数項以外の非零係数の個数です（$t=0$ もあるので、疎な経路は $O(n(t+1))$ と書きます）。畳み込み 1 回は、長さ $n$ 程度で $O(n\log n)$ です。NTT 向きでない法でも、3 素数の NTT で同じ次数です。空間はどの操作も入力と出力の長さに比例する $O(n)$ です（`product` は全因子の長さの和）。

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
| `product` | $O(K+N\log^2N)$ | なし |

- 疎な経路に入るのは、$t$ が実装内部の上限以下のときだけです。上限は調整用の値で、仕様ではありません。入るとき $t$ は定数以下なので $O(n(t+1))=O(n)$ ですが、定数倍は $t$ に比例して増えます。どちらの経路でも結果は同じです。
- 疎かどうかは、`inv` では `f`、`div` では分母 `g`（先頭 $n$ 項）、`log` と `exp` では `f` で判定します。`pow` と `sqrt` では先頭の 0 を取り除いた残りの級数について、定数項以外の非零係数を数えます。`sqrt` は、これとは別に最低次の係数の平方根（Tonelli–Shanks）を求める時間がかかります。
- `log(n)` は $f^{\prime}/f$ の `div` と積分なので、疎な $f$ ならその `div` が疎な経路に入ります。`exp(n)` の疎な経路は [SparseFPSExp](https://mkr33m.github.io/mkreem_library/Math/SparseFPSExp.hpp.html) の `sparse_fps_exp` です。
- `divmod` は、被除数と除数の末尾の 0 を除くために、長さに比例する走査が別に要ります。除いたあとの長さを被除数 $N$、除数 $m$ とします。$N\lt m$ なら商は空、余りは末尾の 0 を除いた被除数で、$O(N)$ です。$N\ge m$ のときだけ商の長さ $N-m+1$ を使います。商と除数のどちらかが短いときは筆算で $O(m(N-m+1))$、それ以外は逆数を使い $O(N\log N)$ です。
- `product` は、因子の個数を $K$、$N=\sum_i(\ell_i-1)$ とします。小さい積は直接の積も使います。

`pow(k, n)` は、先頭の 0 を $s$ 個取り除いた $f=x^sh$ について、有効精度 $L=n-sk$ で計算します。どの経路でも、長さ $n$ の出力とシフトに $O(n)$ かかります。次の順に最初に当てはまる経路が使われます。行 2 以降に入る前に、`f` が零列のとき、または $sk\ge n$ のときは零列を返します。

| 順 | 経路 | 条件 | 時間（$O(n)$ を除く） |
| --- | --- | --- | --- |
| 1 | 直接処理 | $k=0,1$ は列を作るだけ、$k=2$ は 1 回の `mul_trunc` | $O(n)$、$k=2$ は $O(n\log n)$ |
| 2 | 定数項だけ | $L\le M$ で、$M$ が $k$ を割り切る（$h^M=h(x^M)$ なので、$x^{sk}$ を除いた $h^k$ は定数項だけ。それを次数 $sk$ の係数に置く） | $O(\log k)$ |
| 3 | 疎な漸化式 | $L\le M$ で、$h$ の非零項が少ない | $O(Lt+\log k)$ |
| 4 | 二進累乗 | $L\gt M$（$\log$ と $\exp$ が使えない）、または少数の積で済む小さい $k$ | 打ち切り積を $O(\log k)$ 回。$O(L\log L\cdot\log k)$ |
| 5 | $\log$ と $\exp$ | 上のどれでもない | $O(L\log L)$ に $h_0^k$ の $O(\log k)$ が加わる。$k$ にほとんど依らない |

$M\approx10^9$ の型では $L\gt M$ にならないので、二進累乗になるのは $k$ が小さいときだけです。精度が標数を超えるのは、小さい法の型だけです。

## 原理

### 積の一部だけを求める

Newton 法の各段で必要なのは、積の一部の係数だけです（逆数の更新なら $fg_m$ の $[m,2m)$ 項）。長さ $z$ の巡回畳み込みは $x^z=1$ と見なし、$z$ 以上の項が下位に折り返します。折り返した項が不要な範囲に収まる最小の 2 冪を変換長にすると、積全体を作るより短い変換で済みます。この経路を使えるのは、$M-1$ が 64 の倍数となる素数の法（$998244353$ など。動的な法では実行時の値が $998244353$ のとき）です。それ以外の法では、通常の畳み込みで積全体を求めてから必要な範囲を切り出します。結果は同じで、変わるのは速度だけです。

### 逆数

$g_m=1/f\bmod x^m$ とし、必要な精度を $n$ として、$fg_m=1+x^m\delta\pmod{x^{\min(2m,n)} }$ と書きます。

$$g_{2m}\equiv g_m\,(1-x^m\delta)\equiv g_m-x^m\,(g_m\delta\bmod x^m)\pmod{x^{\min(2m,n)} }$$

$fg_{2m}\equiv1-x^{2m}\delta^2\equiv1\pmod{x^{2m} }$ なので、精度が $m$ から $2m$ に倍増します（最後の段は $n$ 項まで）。$\delta$ は $fg_m$ の $[m,2m)$ 項、上位の $m$ 項は $g_m\delta$ の下位 $m$ 項の符号反転です。

### 級数の商

$2m\ge n$ を満たす最小の 2 冪を $m$ とし、$h=1/g\bmod x^m$ を求めます。

$$q_0=fh\bmod x^m,\qquad f-gq_0=x^mr\pmod{x^n},\qquad q=q_0+x^m\,(rh\bmod x^{n-m})$$

$f/g=q_0+x^mr/g$ で、$n-m\le m$ なので $h$ だけで足ります。$f\cdot(1/g)$ を精度 $n$ まで作るより、逆数が約半分の精度で済みます。

### log

$f_0=1$ のとき、$\log f=\int f^{\prime}/f$ です。$f^{\prime}/f$ を $n-1$ 項求めて積分すると $n$ 項になります。$\log f$ の定数項は $\log f_0$ で、$f_0=1$ のときだけ 0 です。積分は定数項を 0 にするので、$f_0=1$ が必要になります。

### exp

$g\mapsto g\,(1+f-\log g)$ が Newton 法の更新です。$\log g_m$ を直接求める代わりに、$D=x\,d/dx$（係数に次数を掛ける）を使います。必要な精度を $n$、$h=1/g_m\bmod x^m$ として、次が $\bmod x^{\min(2m,n)}$ で成り立ちます。

$$f-\log g_m\equiv D^{-1}\bigl((g_m\,Df-Dg_m)\,h\bigr)\pmod{x^{\min(2m,n)} }$$

$g_m\equiv\exp f\pmod{x^m}$ なので、括弧の中の分子は下位 $m$ 項が 0 です。必要なのは $[m,2m)$ 項だけで、$Dg_m$ の次数は $m$ 未満なので分子は $g_m\,Df$ の $[m,2m)$ 項になります。$D^{-1}$ は係数を次数で割る操作（定数項は 0）で、$n\le M$ が要る理由です。$f-\log g_m\equiv x^mE$ とおくと、更新は次のとおりです。

$$g_{2m}\equiv g_m+x^m\,(g_mE\bmod x^m)\pmod{x^{\min(2m,n)} }$$

$h$ は各段で、逆数の更新と同じ式で $m$ 項から $2m$ 項に延ばします。

### pow

$f=x^sh$（$h_0\ne0$）と書くと、$k\ge1$ で次が成り立ちます。

$$f^k=x^{sk}\,h_0^k\exp\bigl(k\log(h/h_0)\bigr)$$

有効精度 $L$ が $M$ 以下なら、$j\lt M$ の範囲で $\binom kj\bmod M$ が $k\bmod M$ だけで決まる（Lucas の定理）ので、$\log$ の値に掛ける指数を $k\bmod M$ にしてよく、$k$ が $10^{18}$ でも 1 回の $\log$ と $\exp$ で済みます。$h_0^k$ は $k$ のまま計算します。$L\gt M$ だと、$\log$ と $\exp$ に必要な $1/i$ が $i=M$ で存在しない（$M$ の倍数に逆元がない）ので、二進累乗にします。

$h$ の非零項が少ないときは、$y=h^k$ が $hy^{\prime}=kh^{\prime}y$ を満たすことを使い、係数を低い次数から決めます。

$$i\,h_0\,y_i=\sum_{j\ge1}\bigl((k+1)j-i\bigr)h_jy_{i-j}$$

和は非零の $h_j$ だけ取り、1 係数あたり $O(t)$ です。$i\lt L$ の割り算が要るので、$L\le M$ のときに限ります。

### sqrt

$f=x^sh$（$h_0\ne0$）のとき $\sqrt f=x^{s/2}\sqrt h$ です。$s$ が奇数なら $f$ は平方にならないので根がありません。$h$ の根を、Newton 法で求めます。

$g_m^2\equiv h\pmod{x^m}$ から、$g_{2m}=g_m+(h-g_m^2)/(2g_m)$ で精度を倍にします。$h-g_m^2\equiv x^m\varepsilon$、$1/g_m\bmod x^m$ を $u$ とすると、必要な精度を $L$ とします。この節の $L$ は $n-s$ で、`pow` の $L$ とは別です。次の式になります。

$$g_{2m}\equiv g_m+x^m\,\frac{\varepsilon u\bmod x^m}{2}\pmod{x^{\min(2m,L)} }$$

$g_0=\sqrt{h_0}$ は Tonelli–Shanks で求めます（Euler の判定 $h_0^{(M-1)/2}=1$ が平方剰余の条件です）。非零項が少ないときは、$k=1/2$ の漸化式（上の `pow` と同じ式）を使います。

### 多項式の商と余り

被除数 $f$ と除数 $g$ の、末尾の 0 を除いた長さを $N$、$m$ とします。$N\lt m$ なら商は空で、余りは $f$ 自身です。$N\ge m$ のときは商の長さを $\ell=N-m+1$ とし、係数列を逆順にした級数を $f^R$ のように書くと、$f=qg+r$（$r$ は $m-1$ 項以下）から次が成り立ちます。

$$f^R\equiv q^R\,g^R\pmod{x^\ell}$$

$g^R$ の定数項は $g$ の最高次の係数で、可逆です。$q^R=f^R/g^R\bmod x^\ell$ を級数の商で求めて逆順にし、$r=f-qg$ は下位 $m-1$ 項だけ計算します。

### 平行移動

$f(x+c)$ の $x^j$ の係数は次のとおりです。

$$\frac1{j!}\sum_{i\ge j}\bigl(i!\,f_i\bigr)\frac{c^{i-j} }{(i-j)!}$$

$a_i=i!\,f_i$ を逆順にした列と、$b_k=c^k/k!$ の積の下位 $n$ 項だけで求まります。積 1 回と $O(n)$ の前計算です。$(n-1)!$ の逆元が要るので $n\le M$ です。

### 多数の積

各因子の次数を見て、次数が $[2^j,2^{j+1})$ の範囲にある積を、段 $j$ に高々 1 個だけ置きます。同じ段に 2 個目が来たら掛けて、より上の段に移します。2 進数の繰り上がりと同じ動きで、掛ける 2 つは次数が 2 倍未満しか違いません。各因子が掛けられるのは $O(\log N)$ 回なので、合計は $O(N\log^2N)$ です。積は、小さい場合には畳み込みを使わず直接計算します。最後に残った段を下から順に掛けます。長さ 1 の因子はあらかじめ定数として掛け合わせ、最後に 1 回だけ全体に掛けます。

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
| [`product_of_polynomial_sequence`](https://mkr33m.github.io/mkreem_library/tests/verify/fps/product_of_polynomial_sequence.test.cpp.html) | [product_of_polynomial_sequence](https://judge.yosupo.jp/problem/product_of_polynomial_sequence) | `FPS<>::product`。次数 $d$ の多項式を $d+1$ 項で読む |

回帰テストは `tests/formal_power_series.cpp` です。乱数の級数を、定義どおりの愚直な計算と比べます。

- 長さは 2 冪の前後を含む境界付近と乱数で、非零項が少ない入力と密な入力の両方を使います。
- 主な演算（積、逆数、商、`exp`、`log`、`pow`、`sqrt`、`divmod`、`taylor_shift`、`product` など）を、定義どおりの計算と比べます。
- 法は $998244353$、$1000000007$、動的な法、小さい素数 $17$ です。$17$ では精度が標数を超える場合も確かめます。
- 境界は、精度 0、空と零の級数、$0^0$、非常に大きい $k$ の `pow`、根のない `sqrt`、`product` の空積や空の因子などです。
