---
title: 畳み込み（NTT・任意法・long long）
documentation_of: //Math/convolution.hpp
---

2 つの数列 $a,b$ の畳み込み $c_k=\sum_{i+j=k}a_ib_j$（長さ $n+m-1$）を、法を取って、または整数のままで求めます。関数は法で選びます。

- 整数の列で、法が $998244353$: `::convolution(a, b)`
- 整数の列で、法が定数（$1\le\mathrm{Mod}\le2^{31}-1$。合成数でもよい）: `::convolution<Mod>(a, b)`
- modint の列（`Math/ModInt.hpp` の `ModInt998244353`、`StaticModInt<M>`、`ModInt` など）: `::convolution(a, b)`。法は型から決まります。
- 整数の列で、法が実行時に決まる: `::convolution_mod(a, b, mod)`
- 法を取らず整数のまま（全ての係数が `long long` に収まるとき）: `::convolution_ll(a, b)`

入力を `std::vector` に入れず、使い回せる領域へ直接書き込んで掛けたいときは `ConvolutionWorkspace<Mod>` を使います。要素は `std::uint32_t`、法は定数 `Mod` です。どれを選ぶかは「ConvolutionWorkspace の使い方と制約」にまとめています。

`#include "Math/convolution.hpp"` だけで使えます（C++17 以上）。ACL には依存しません。modint を渡すときだけ、その型のヘッダ（通常は `Math/ModInt.hpp`）を別に include します。

## 使用例

整数の例です。法を取る呼び出しの結果は `[0, 法)` で、入力は負でもかまいません。

```cpp
#include <cassert>
#include <stdexcept>
#include <vector>
#include "Math/convolution.hpp"

int main() {
    using V = std::vector<int>;
    const V a = {1, 2, 3}, b = {4, 5};

    // 既定の法は 998244353。(1 + 2x + 3x^2)(4 + 5x) = 4 + 13x + 22x^2 + 15x^3
    assert((::convolution(a, b) == V{4, 13, 22, 15}));
    assert(::convolution(a, V{}).empty());  // 空なら空

    // 法は定数で指定できる。(5 - x)(2 - x) = 10 - 7x + x^2 で、-7 は 1000000000
    assert((::convolution<1000000007>(V{5, -1}, V{2, -1}) == V{10, 1000000000, 1}));

    // 法を実行時に決める。合成数でも 1 でもよい
    assert((::convolution_mod(a, b, 10) == V{4, 3, 2, 5}));
    assert((::convolution_mod(a, b, 1) == V{0, 0, 0, 0}));
    const V c = {999999999, 999999999};  // 法 10^9 では -1 と同じ
    assert((::convolution_mod(c, c, 1000000000) == V{1, 2, 1}));
    try {
        (void)::convolution_mod(a, b, 0);  // 法は 1 以上
        assert(false);
    } catch (const std::invalid_argument&) {
    }

    // 法を取らない。係数が long long に収まるなら厳密な値が得られる
    using L = std::vector<long long>;
    assert((::convolution_ll(L{1, -2}, L{3, 4}) == L{3, -2, -8}));
    // (3e9 - x)(2e9 + x)。最大の係数 6e18 は 32 bit を超えるが long long に収まる
    assert((::convolution_ll(L{3000000000LL, -1}, L{2000000000LL, 1})
            == L{6000000000000000000LL, 1000000000LL, -1}));
}
```

modint の例です。`Math/ModInt.hpp` の型をそのまま渡せます。

```cpp
#include <cassert>
#include <vector>
#include "Math/ModInt.hpp"
#include "Math/convolution.hpp"

int main() {
    using mint = ModInt998244353;
    const std::vector<mint> x = {1, 2}, y = {3, 4};
    const std::vector<mint> expected = {3, 10, 8};  // (1 + 2x)(3 + 4x)
    assert(::convolution(x, y) == expected);
    assert(::convolution<998244353>(x, y) == expected);  // 法を明示してもよい

    // 法を実行時に決める modint。set_mod は値を作る前に呼ぶ
    ModInt::set_mod(10);
    const std::vector<ModInt> p = {1, 2, 3}, q = {4, 5};
    const std::vector<ModInt> r = {4, 3, 2, 5};
    assert(::convolution(p, q) == r);
}
```

`std::vector<std::uint32_t>` を 2 本とも右辺値で渡すと、入力の領域を再利用できる場合があります。法は `::convolution<Mod>` の `Mod`（省略時は $998244353$）で、結果は左辺値で呼んだときと同じです。変換長 $z$（出力長 $n+m-1$ 以上の最小の 2 冪）以上の容量を `reserve` で先に確保してから入力します。

```cpp
#include <cassert>
#include <cstdint>
#include <utility>
#include <vector>
#include "Math/convolution.hpp"

int main() {
    using V = std::vector<std::uint32_t>;
    V a, b;
    a.reserve(8);  // 変換長以上の容量。(1 + 2x + 3x^2)(4 + 5x) は長さ 4 なので 4 以上
    b.reserve(8);
    a = {1, 2, 3};
    b = {4, 5};
    const V c = ::convolution(std::move(a), std::move(b));
    assert((c == V{4, 13, 22, 15}));
    // a、b の中身は未規定なので、以後は使わない

    V x = {1, 2};
    assert((::convolution(std::move(x), std::move(x)) == V{1, 4, 4}));  // 同じ入力の自己積
}
```

この長さでは領域を再利用する条件を満たさず、通常の経路で計算します。再利用が働くのは長さが 64 以上の入力などです（詳しくは「仕様と制約」）。

入力を `std::vector` を介さず `ConvolutionWorkspace` の領域へ直接書き込む例です。`reset` で長さを変えて、同じ領域を使い回せます。

```cpp
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <vector>
#include "Math/convolution.hpp"

int main() {
    using V = std::vector<std::uint32_t>;
    ConvolutionWorkspace<> work(3, 2);  // 法は 998244353。a() は長さ 3、b() は長さ 2

    // 領域は初期化されない。a()、b() の全要素を書き込む
    const V a = {1, 2, 3}, b = {4, 5};
    std::copy(a.begin(), a.end(), work.a().begin());
    std::copy(b.begin(), b.end(), work.b().begin());
    // 全要素が [0, 法) と分かっているので multiply_reduced。(1 + 2x + 3x^2)(4 + 5x)
    const auto c = work.multiply_reduced();
    assert(c.size() == 4 && c.data() == work.a().data());  // 結果は a() の領域の先頭
    const V first(c.begin(), c.end());  // 結果を残すなら、次の呼び出しの前にコピー
    assert((first == V{4, 13, 22, 15}));

    // 長さを変えて使い回す。reset の後は中身が不定なので、a()、b() を全て書き直す
    work.reset(2, 2);
    work.a()[0] = 1;
    work.a()[1] = 998244354;  // 法以上の値があるので multiply。法 998244353 では 1
    work.b()[0] = 2;
    work.b()[1] = 3;
    const auto d = work.multiply();  // (1 + x)(2 + 3x) = 2 + 5x + 3x^2
    assert((V(d.begin(), d.end()) == V{2, 5, 3}));
}
```

使う手順は次の通りです。

1. `ConvolutionWorkspace<Mod> work(n, m)` で作ります。長さを変えるときは `work.reset(n, m)` です。
2. `work.a()` の $n$ 個と `work.b()` の $m$ 個を、毎回全て書き込みます。
3. 全要素が $[0,\mathrm{Mod})$ と保証できるときは `work.multiply_reduced()`、そうでなければ `work.multiply()` を呼びます。
4. 返る `View` から結果を読みます。残したいときは、次の `reset` や積の前にコピーします。次の積に進むときは 2 に戻ります。

上の例は長さが短いので、通常の経路で計算します。領域の中で直接変換する条件は、「ConvolutionWorkspace の使い方と制約」にあります。

## 操作早見表

$n$、$m$ を `a`、`b` の長さとします。`a` と `b` は同じ型の `std::vector` で、戻り値は長さ $n+m-1$ の `std::vector` です。どちらかが空なら空を返します。

| 呼び出し | 要素型 | 法 | 戻り値の要素 |
| --- | --- | --- | --- |
| `::convolution(a, b)` | `int`、`unsigned`、`long long`、`unsigned long long` | $998244353$ | `[0, 法)` の `T` |
| `::convolution<Mod>(a, b)` | 同上 | 定数 `Mod`（$1\le$ `Mod` $\le2^{31}-1$） | 同上 |
| `::convolution<Mod>(std::move(a), std::move(b))` | `std::uint32_t` のみ。2 本とも右辺値 | 同上 | `std::uint32_t` |
| `::convolution(a, b)` | modint `Mint` | `Mint::mod()`（動的な modint は呼び出し時の値） | `Mint` |
| `::convolution<Mod>(a, b)` | 法が固定の modint | `Mod`（`Mint::mod()` と等しいときだけ呼べる） | `Mint` |
| `::convolution_mod(a, b, mod)` | 整数 4 型 | 実行時の `int mod`（$1\le$ `mod`） | `[0, mod)` の `T` |
| `::convolution_ll(a, b)` | `long long` のみ | なし | 厳密な値の `long long` |

`ConvolutionWorkspace<Mod>` の操作です。`Mod` の省略時は $998244353$ で、長さの引数は `std::size_t` です。`View` は領域へのポインタと長さの組で、`data()`、`size()`、`begin()`、`end()`、`operator[]` を持ちます。

| 呼び出し | 内容 |
| --- | --- |
| `ConvolutionWorkspace<Mod> work(n, m)` | 長さ $n$、$m$ の入力用の領域を確保します。入力は初期化されません。 |
| `work.reset(n, m)` | 長さを $n$、$m$ に変えます。確保済みの領域に収まれば再確保しません。入力の中身と、以前の `View` は使えなくなります。 |
| `work.a()`、`work.b()` | 左、右の入力の `View`（長さ $n$、$m$）。 |
| `work.multiply()` | 積を求めます。入力の各要素は任意の `std::uint32_t` です。 |
| `work.multiply_reduced()` | 同上。ただし両入力の全要素が $[0,\mathrm{Mod})$ のときだけ使えます。 |

`multiply`、`multiply_reduced` の戻り値は、`a().data()` から始まる長さ $n+m-1$ の `View` で、各要素は $[0,\mathrm{Mod})$ です。どちらかが空なら長さ 0 です。

## 仕様と制約

- 左辺値の `a`、`b` は `const&` で受け取り、変更しません。同じオブジェクトを 2 つ渡す `::convolution(a, a)` は、NTT を使う場合に、使う素数ごとに変換が 1 回減ります。
- 右辺値のオーバーロードは `std::vector<std::uint32_t>` を 2 本とも右辺値で渡したときだけ選ばれます。片方でも左辺値なら上の `const&` 版です。引数の意味、制約、計算量、例外は左辺値版と同じで、結果も変わりません。
- 右辺値版は、次の条件が全て成り立つときだけ入力の領域を再利用します。成り立たなければ、入力を変更せず左辺値版と同じ経路で計算します。ただし、どちらの場合も呼び出し後の入力の中身は仮定できません。
  - 法 `Mod` が素数で、$64\mid\mathrm{Mod}-1$、$\mathrm{Mod}<2^{30}$ で、`a`、`b` の長さがともに 64 以上。
  - 変換長 $z$ が直接 NTT の長さの上限 $2^e$ 以下で、`a.capacity()`、`b.capacity()` がともに $z$ 以上。$2^e$ は $\mathrm{Mod}-1$ を割り切る最大の 2 冪です（「計算量と内部の使い分け」）。
  - 短い側の長さが $z/16$ より大きい。
  - 出力長 $n+m-1$ が $z/2$ を超える分を $d$ として、$d^2>z$（偏った長さや、末尾を分離したほうが有利な長さは通常の経路に任せます）。
  - 実行 CPU が AVX2 に対応し、$z\ge128$（x86-64 の GCC / Clang で、`CONVOLUTION_PORTABLE` を指定していない場合）。
  - 変換長 $z$ が 4 の冪でなくても、長い側の長さが $z/2$ を超えていても、上の条件を満たせば再利用します。
- 同じオブジェクトを 2 つ渡す `::convolution(std::move(a), std::move(a))` も使えます。
- 整数の入力は、負でも法以上でもかまいません。法で割った非負の余りとして扱います。modint の入力は `val()` を使います。
- 法 1 の結果は、長さ $n+m-1$ の全て 0 です。`::convolution<Mod>` の `Mod` が範囲外ならコンパイルエラー（`static_assert`）、`convolution_mod` の `mod < 1` は例外です。
- 整数型は `int`、`unsigned`、`long long`、`unsigned long long` を対象とします。他の整数型（`short` など）は対象外です。
- modint 型 `Mint` には、静的関数 `Mint::mod()`（`int`）、`val()`、静的関数 `Mint::raw(int)` が必要です。`Math/ModInt.hpp` の `ModInt998244353`、`ModInt1000000007`、`StaticModInt<M>`、`ModInt`、`DynamicModInt<Id>` はそのまま使えます。外部の ACL v1.6 の `static_modint` と `dynamic_modint` も、この 3 つを持つので使えます。
- 出力長 $n+m-1$ の上限は、基本は $2^{24}$ です。法がコンパイル時に分かる素数 $\mathrm{Mod}$ で、$\mathrm{Mod}-1$ を割り切る最大の 2 冪 $2^e$ が $2^{24}$ より大きいときだけ、$2^e$ まで使えます（`::convolution<Mod>` と法が固定の modint。$469762049$ は $e=26$）。`convolution_mod` と動的な modint は常に $2^{24}$ までです。`convolution_ll` も $2^{24}$ までです。
- `convolution_ll` は、出力の全ての係数が `long long` に収まることが条件です。小さい場合（短い側が 128 以下）の途中の積和は $2^{64}$ を法として計算するので、途中の値が範囲外でもかまいません。長い場合は 1〜3 素数の NTT と、必要なら CRT で復元します。条件を満たさないときは例外にならず、値は保証されません。引数は `std::vector<long long>` に限り、`std::vector<int>` は暗黙に変換されません。

| 場面 | 結果 |
| --- | --- |
| `convolution_mod` で `mod < 1` | `std::invalid_argument`（入力が空でも） |
| 出力長 $n+m-1$ が上限を超える（どちらかが空なら対象外） | `std::length_error` |
| `ConvolutionWorkspace` の構築と `reset` で、$n$、$m$ のどちらかが上限を超える、または両方が 1 以上で $n+m-1$ が上限を超える | `std::length_error`（一方が空でも、もう一方が上限を超えれば対象） |

## ConvolutionWorkspace の使い方と制約

`ConvolutionWorkspace<Mod>` は、2 つの入力の領域を 1 回の確保で用意し、積をその領域の中で求めます。入力を `std::vector` に入れる手間と、積ごとの確保を省けます。要素型は `std::uint32_t` だけで、負の数や `long long` は、法で割った非負の余りに直してから書き込みます。

既存の `std::vector` 版との選び分けは次の通りです。

| 状況 | 使うもの |
| --- | --- |
| 入力を残したい。`int`、`long long`、modint を使う。法が任意または実行時に決まる。結果を `std::vector` で受けたい | `::convolution` 系の `const&` 版 |
| `std::vector<std::uint32_t>` で、入力が不要になり、変換長以上の容量を `reserve` できる | 2 本とも右辺値で渡す版 |
| 入力を `FastIO` などから領域へ直接読み込む。同じ領域を、長さを変えて何度も使う。要素は `std::uint32_t`、法は定数 | `ConvolutionWorkspace` |

`ConvolutionWorkspace` が領域の中で直接変換するのは、次を全て満たすときです。

- 法 `Mod` が素数で、$64\mid\mathrm{Mod}-1$、$\mathrm{Mod}<2^{30}$。
- 変換長 $z$ が直接 NTT の長さの上限 $2^e$ 以下。
- 短い側の長さが 64 以上で、$z/16$ より大きい。
- 出力長 $n+m-1$ が $z/2$ を超える分を $d$ として、$d^2>z$。
- 実行 CPU が AVX2 に対応（x86-64 の GCC / Clang で、`CONVOLUTION_PORTABLE` を指定していない場合）。

満たさないときは、入力を一時的な `std::vector` にコピーして `::convolution<Mod>` で計算し、結果を `a()` の領域へ書き戻します。結果は同じですが、通常版の計算にコピーが加わるだけです。法や長さがこの条件に合わないなら、`::convolution<Mod>` のほうが無駄がありません。

- `Mod` は $1\le\mathrm{Mod}\le2^{31}-1$ の定数で、範囲外はコンパイルエラー（`static_assert`）です。コピーはできません。
- 構築と `reset(n, m)` は、長さの検査と領域の確保だけを行います。`a()`、`b()` の中身は初期化されません。長さの上限は `::convolution<Mod>` と同じ $L$（$2^{24}$。$2^e$ が $2^{24}$ より大きければ $2^e$）で、$n$、$m$ がそれぞれ $L$ 以下、かつ両方が 1 以上なら $n+m-1\le L$ が必要です。検査に失敗して `std::length_error` になったとき、長さと入力は変わりません。
- `reset` は、確保済みの領域に収まれば再確保せず、領域を縮めることもありません。再確保しなくても、`b()` の位置は長さによって変わります。`reset` の後は、以前に取った `View` を使わず、`a()`、`b()` を取り直して全要素を書き込みます。
- `View` は境界を検査しません。`a()` は添字 $0$ から $n-1$ まで、`b()` は $0$ から $m-1$ までだけを書き込みます。2 つの領域は重なりません。`ConvolutionWorkspace` を破棄した後は、どの `View` も使えません。
- 空入力（$n=0$ または $m=0$。$0,0$ も可）では、`multiply`、`multiply_reduced` は長さ 0 の `View` を返します。
- `multiply()` の入力は、任意の 32 bit 値です。法 `Mod` で割った非負の余りとして扱い、`::convolution<Mod>` に `std::vector<std::uint32_t>` を渡したときと同じ結果になります。
- `multiply_reduced()` は、両入力の全要素が $[0,\mathrm{Mod})$ のときだけ使えます。入力の縮約を省くための版で、範囲外の値があると結果は保証されません（例外にもなりません）。範囲を保証できないときは `multiply()` を使います。
- どちらの積も、`a()` と `b()` の内容を壊します。結果は `a()` の領域の先頭に書かれ、`b()` は作業に使われます。同じ長さで続けて掛けるときも、毎回 `a()` の $n$ 個と `b()` の $m$ 個を全て書き込み直します。`a().size()` は $n$ のままなので、結果の長さは戻り値の `size()` で読みます。
- 戻り値の `View` が使えるのは、次の `reset`、`multiply`、`multiply_reduced`、`a()` への書き込み、または `ConvolutionWorkspace` の破棄までです。残したいときはコピーします（`std::vector<std::uint32_t> c(r.begin(), r.end());`）。

## 計算量と内部の使い分け

$n\ge m$ とします。空間は $O(n+m)$ です。次の順に条件を判定します（法は `Mod`、`mod`、`Mint::mod()` のいずれか）。

| 条件 | 方法 | 時間 |
| --- | --- | --- |
| 法が 1 | 全て 0 | $O(n+m)$ |
| $m=1$ | 定数倍 | $O(n)$ |
| $m\le32$（直接 NTT が使えるとき）、$m\le96$（使えないとき） | 愚直な積和。64 bit に収まる個数ごとに剰余 | $O(nm)$ |
| 直接 NTT が使える | 法そのものでの NTT | $O((n+m)\log(n+m))$ |
| それ以外 | 3 素数の NTT と CRT | $O((n+m)\log(n+m))$（補助素数での畳み込みを最大 3 回） |

- 直接 NTT が使えるのは、法がコンパイル時に分かる素数 $\mathrm{Mod}$ で、$64\mid\mathrm{Mod}-1$ かつ出力長が $2^e$ 以下のときです。$998244353$ なら $e=23$ です。法が実行時に $998244353$ になる `convolution_mod` や動的な modint も、この経路を使います。$10^9+7$ や素数でない法では直接 NTT が使えず、上の愚直な経路に当たらなければ 3 素数の経路です。
- 3 素数の経路は、$469762049$、$754974721$、$167772161$ で畳み込み、法に戻します。まず入力を法で正規化し、その最大値 $A$、$B$ と短い側の長さ $m$ を求めます。各係数の真の値は $mAB$ 以下なので、これが素数の積に収まる最小個数（0〜3 個）だけ使います。どちらかが全て 0 なら、変換せずに全て 0 を返します。法が $2^{31}-1$ 以下で $m\le2^{23}$ なら、3 個で必ず足ります（$469762049\cdot754974721\cdot167772161>2^{23}(2^{31}-1)^2$）。
- 長さが大きく違うときは、短い側の変換を使い回して長い側を分割し、$O(n\log m)$ 程度になります。$m$ の境界（32 と 96）は速度調整用の値で、変わることがあります。
- `ConvolutionWorkspace` の `multiply`、`multiply_reduced` は $O((n+m)\log(n+m))$、空間は $O(n+m)$ です。確保する領域は、変換長 $z$ の 2 倍強の 32 bit 語です。直接変換できない場合の内訳は、通常版と同じです。`reset` は、確保済みの領域に収まれば $O(1)$ です。再確保するときも、入力は初期化しません。
- `convolution_ll` は、$m\le128$ なら愚直な $O(nm)$ です。どちらかが全て 0 なら全て 0 を返します。それ以外では、$\lVert a\rVert_1\lVert b\rVert_\infty$ と $\lVert a\rVert_\infty\lVert b\rVert_1$ の小さい方（係数の絶対値の上界）から、3 素数のうち使う個数（1〜3 個）を決め、NTT と必要なら CRT で復元します。時間は $O((n+m)\log(n+m))$ です。係数が小さいほど速くなります。
- 使う素数の積を $M$ とします。`a` と `b` の非零項の符号が、それぞれの列内で一定なら、積の符号が分かります。この場合は上界が $M$ 未満なら復元できます。符号が分からない場合は、従来通り上界が $M/2$ 以下になるまで素数を増やします。ただし素数は 3 個で打ち切ります。符号が分からず、上界の見積もりが 3 素数の積の半分より大きくなっても、最終的な係数が `long long` に収まるという前提のもとで、3 素数から厳密に復元できます。

## AVX2

x86-64 の GCC / Clang では、実行時に CPU が AVX2 に対応していれば、長さ 16 以上の変換に AVX2 を自動で使います。対象は、変換に使う素数が $2^{30}$ 未満のときです。3 素数の経路は全て該当し、直接 NTT は $\mathrm{Mod}<2^{30}$ のときです。コンパイルオプションは要りません。

長い側を分割しない場合に、使う素数が $2^{30}$ 未満で実際の変換長が 128 以上なら、変換を 4 分割し、下位 3 段を 8 項の直接積に置き換える最適化も入ります。答えは変わりません。

入力の上半分が零で、変換長が 4 の冪のときは、先頭の 3 段をまとめて処理します。入力が `std::uint32_t` で長さがちょうど変換長の半分のときは、変換長が 4 の冪でなく 4 分割になる場合も含め、初段が入力を直接読み、正規化とコピーを省きます。右辺も、左辺と長さが等しければ直接読みます。

右辺値版と `ConvolutionWorkspace` は、入力の領域をそのまま変換に使うので、長さが変換長の半分を超える入力でも、初段が入力を直接読みます。右辺値版と `multiply` は初段で 32 bit 値を縮約し、`multiply_reduced` は入力が $[0,\mathrm{Mod})$ と分かっているので縮約を省きます。

この変換の根と Shoup 乗算の商の表は、正変換と逆変換で共用します。表の拡張では、根と商を整数演算で 4 組ずつ同時に作ります。変換長 $2^{20}$ までは、法とスレッドごとに最大約 512 KiB を保持して再利用します。それより長い変換では、毎回作ります。初段では不要な縮約を省き、8 項の直接積も命令数を減らしています。逆変換の最終段では、変換長の逆数と Montgomery 還元の補正（倍率）を、その段の回転因子の乗算に組み込みます。倍率のための別の走査は無く、各要素に倍率を掛けるのは最終段の中の 1 回だけです。結果、公開 API、対応範囲、計算量は変わりません。

32 bit 整数（`int`、`unsigned`）の入力を使う素数で正規化する処理にも AVX2 を使います。ただし、長い側を分割する経路では使いません。

3 素数を全て使うときの CRT 復元にも AVX2 を使います。対象は、法がコンパイル時に決まり（`::convolution<Mod>` と法が固定の modint）、$469762049\le\mathrm{Mod}<2^{30}$ のときだけです。実行時にのみ分かる法（`convolution_mod` や動的な modint）は、この復元には使いません。ただし、実行時に指定した法が $998244353$ の場合は法が固定の経路を使うため、3 素数を使う長さなら AVX2 による復元の対象になり得ます。

無効にするには、`#include` より前に `#define CONVOLUTION_PORTABLE` を書くか、`-DCONVOLUTION_PORTABLE` を付けます。この指定は、同じ NTT を使う [LinearRecurrence](LinearRecurrence.hpp.html) の変換にも効きます。答えは同じで、変わるのは速度だけです。`ConvolutionWorkspace` も動きますが、直接変換の経路は使わず、通常版と同じ計算になります。Linux で、変換長が $2^{18}$ 以上の領域に対して行うヒュージページの助言（`madvise`）も行いません（助言の成否は結果に影響しません）。翻訳単位が複数あるときは、全てで同じ指定にします。それ以外の環境では最初から使いません。

## 注意点

- 外部の ACL の `<atcoder/convolution>` も併用するときは、`::convolution`、`::convolution_ll` と `::` を付けて呼びます。付けないと、ACL の固定 modint（`atcoder::modint998244353` など）の `std::vector` を渡す呼び出しでは、引数依存の名前探索（ADL）で ACL の `convolution` も候補に入ります。`using namespace atcoder;` の下では、整数の列でも同名の関数が候補に入ります。どちらも、曖昧になるか ACL 側が選ばれます。
- `::convolution<Mod>` に法が固定の modint を渡すときは、`Mod` が `Mint::mod()` と一致している必要があります。一致しなければコンパイルエラーです。動的な modint では `Mod` を指定せず、`::convolution(a, b)` を使います。
- 動的な modint は、`set_mod` を呼んでから値と `std::vector` を作ります。法を変えるときは、`std::vector` も新しい法で作り直します。
- `convolution_ll` で桁ごとに分けた大きな整数の積を求めるときは、各係数の上界を見積もります。$10^6$ 進の桁なら、項数が $3\times10^5$ 程度でも係数は `long long` に収まります。各数の桁の符号を一定にしておけば（符号は先頭の桁でなく全ての桁に付ける）、積の符号が既知なので、この大きさなら 2 素数で復元できます。

## 検証

NTT 本体は内部ヘッダ `Math/detail/ntt.hpp` にあります。`tests/verify/convolution/` には、次の問題を解く検証コードがあります。

- [Library Checker: convolution_mod](https://judge.yosupo.jp/problem/convolution_mod): 先に `FastIO` の `try_map_input()` を呼び、`ConvolutionWorkspace<> work(n, m)` の `a()`、`b()` へ `read_n` で直接読み込みます。係数は全て $[0,998244353)$ なので `multiply_reduced()` で掛け、結果の `View` を `write_padded(c.data(), c.size(), 9)` でそのまま出力します（`convolution_mod.test.cpp`）。`FastIO` の各関数は [FastIO](https://mkr33m.github.io/mkreem_library/Others/FastIO.hpp.html) を参照してください。
- [Library Checker: convolution_mod_1000000007](https://judge.yosupo.jp/problem/convolution_mod_1000000007): `std::vector<unsigned>` の `::convolution<1000000007>(a, b)` です。入出力は `FastIO` です（`convolution_mod_1000000007.test.cpp`）。
- [Library Checker: multiplication_of_big_integers](https://judge.yosupo.jp/problem/multiplication_of_big_integers): $10^6$ 進の符号付きの桁に分けて `::convolution_ll` で掛け、繰り上げます。各数の桁の符号は一定で、2 素数で足ります（`multiplication_of_big_integers.test.cpp`）。

`tests/convolution.cpp` は、128 bit 整数による愚直な計算と比べます。長さは 0 から数百までの境界付近に加え、8192、16384、$2^{15}+1$ も含みます。`unsigned` の入力は、変換長が 4 の冪の場合と 4 の冪でない場合の両方で、32 bit 全域の値を初段が直接読む長さも確かめます。法は $1$、$2$、$257$、$10^4$、$998244353$、$10^9+7$、$2^{31}-1$、$1073741825$、$1811939329$ などです。整数 4 型、`ModInt.hpp` の固定・動的 modint と外部 ACL v1.6 の固定・動的 modint（固定の $998244353$ は ACL の結果とも比較）、`convolution_mod` の不正な法、`convolution_ll` の `LLONG_MIN` と `LLONG_MAX` を含む入力や、符号が既知の係数がちょうど素数の積に達する境界も確かめます。`std::uint32_t` を右辺値で渡す版は、`reserve` 済みの入力と自己積について、法 $998244353$、$167772161$、$10^9+7$ で愚直な計算と比べます。長さには、変換長が 4 の冪でない $256\times256$ や、長い側が変換長の半分を超える $513\times493$ も含みます。

`ConvolutionWorkspace` は、法 $998244353$、$10^9+7$、$1$ で、`multiply` と `multiply_reduced`（入力を $[0,\mathrm{Mod})$ に直したもの）を愚直な計算と比べます。長さは $(0,0)$、$(0,7)$、$(9,0)$ から $(97,2051)$、$(1024,1024)$ までで、領域の拡張と再利用、片側だけが変換長の半分を超える組を含みます。非空の結果では、`data()` が `a().data()` と一致することも確かめます。`reset` が長さの超過で `std::length_error` になっても、長さと入力が変わらず、続けて `multiply` できることも確かめます。`benchmarks/convolution.cpp` の `workspace` ケースは、領域を使い回し、呼び出しごとに入力を全て書き戻す使い方の例です（計測用で、検証には含みません）。

回帰テストの CI 用スクリプトは、通常の設定（GCC、UBSan 付き）と `-DCONVOLUTION_PORTABLE`（Clang）の両方でビルドして実行する構成です。
