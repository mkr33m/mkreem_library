---
title: ModInt
documentation_of: //Math/ModInt.hpp
---

## 概要

整数を法 $M$ で割った余りとして扱い、四則演算と累乗をそのまま書ける型です。`#include "Math/ModInt.hpp"` だけで使え、ACL（AtCoder Library）は不要です。`all_includes.hpp` にも含まれます。C++17 以降と、`__int128` を持つ GCC / Clang が前提です。

| 状況 | 使うもの |
| --- | --- |
| 法がコンパイル時に決まる | `ModInt998244353`、`ModInt1000000007`、その他は `StaticModInt<M>` |
| 法を実行時に決める | `ModInt`（`DynamicModInt<>`）と `set_mod` |
| 法の異なる動的な型を同時に使う | `DynamicModInt<Id>`。`Id` ごとに法が独立 |
| 法が合成数で、逆元があるか分からない | `try_inv()` |
| 多くの要素の逆元が必要 | `batch_inv` |
| $1,2,\dots,n$ の逆元が必要 | `inverse_table<T>(n)` |

型の実体は `modular::detail::Number<...>` で、コンパイルエラーにはこの名前が出ます。直接は使わず、下の別名を使ってください。

## 使用例

固定の法、動的な法、合成数での可逆性の判定、一括逆元です。入力はありません。

```cpp
#include <cassert>
#include <cstddef>
#include <iostream>
#include <vector>
#include "Math/ModInt.hpp"

int main() {
    // 固定の法: 法は型で決まる。
    using mint = ModInt998244353;
    const mint a = -1;                        // 998244352 に補正される
    assert(a.val() == 998244352 && a + 1 == 0);
    assert(mint(2).pow(10) == 1024);
    assert(mint(1) / 2 == 499122177);         // 2 の逆元
    assert(mint(2).pow(-1) == 499122177);     // 負の指数は逆元の累乗

    // 動的な法と、合成数での可逆性の判定。
    ModInt::set_mod(12);
    assert((ModInt(5) * 5).val() == 1);       // 25 mod 12
    for (const int x : {5, 4}) {
        const auto r = ModInt(x).try_inv();
        if (r) std::cout << x << " -> " << *r << '\n';
        else std::cout << x << " has no inverse\n";
    }

    // 一括逆元: 逆元の計算は 1 回だけ（空の配列なら 0 回）。
    const std::vector<mint> v{1, 2, 3, 4, 5};
    const std::vector<mint> w = batch_inv(v);
    for (std::size_t i = 0; i < v.size(); ++i) assert(v[i] * w[i] == 1);
    std::cout << w[2] << '\n';                // 3 の逆元
}
```

出力は次のとおりです。

```
5 -> 5
4 has no inverse
332748118
```

128 bit の整数と入力です。`DynamicModInt<7>` は `ModInt` とは別の法を持ちます。

```cpp
#include <cassert>
#include <sstream>
#include "Math/ModInt.hpp"

int main() {
    using mint = ModInt998244353;
    const unsigned __int128 big = static_cast<unsigned __int128>(1) << 100;
    assert(mint(big) == mint(2).pow(100));                     // 128 bit の値から構築
    assert(mint(2).pow(big) == mint(2).pow(big % 998244352));  // 指数も 128 bit。Fermat の小定理

    using dmint = DynamicModInt<7>;
    dmint::set_mod(1000);
    std::istringstream in("-9876543210987654321098765432109876543210123 12x");
    dmint x;
    const bool first = bool(in >> x);         // 43 桁。128 bit を超える桁数でも読める
    const bool second = bool(in >> x);        // 不正なトークン。failbit になり x は変わらない
    assert(first && !second && x.val() == 877);  // -123 mod 1000
}
```

## 型と別名

| 名前 | 内容 |
| --- | --- |
| `StaticModInt<M>` | 法 $M$ が定数。$1\le M\le$ `INT_MAX`（$M\le0$ は `static_assert`） |
| `DynamicModInt<Id = -1>` | 法を `set_mod` で決める。既定の法は $998244353$。`Id` が違えば別の型で、法も別 |
| `ModInt` | `DynamicModInt<-1>`（動的） |
| `ModInt998244353` | `StaticModInt<998244353>` |
| `ModInt1000000007` | `StaticModInt<1000000007>` |
| `modular::static_modint<M>`、`modular::dynamic_modint<Id>`、`modular::modint998244353`、`modular::modint1000000007`、`modular::modint` | 上の 5 つと同じ型の小文字の別名 |

どの型も `mint` という名前で自分自身を指す別名（`T::mint`）を持ちます。1 要素は 4 byte で、trivially copyable です。異なる法の型同士、および ACL の型との間に暗黙の変換はなく、混ぜた演算はコンパイルエラーです。

## API 早見表

以下の `T` は `StaticModInt<M>` または `DynamicModInt<Id>` です。固定法の演算は `constexpr` です。

| 操作 | 戻り値・意味 |
| --- | --- |
| `T()` | 0 |
| `T(x)` | 整数 `x` を $[0,M)$ に補正した値。暗黙変換でも書ける |
| `T::raw(int x)` | 補正せず `x` をそのまま値にする。$0\le x<M$ の保証が必要 |
| `val()` | `unsigned`。値 $[0,M)$ |
| `T::mod()` | `int`。法 |
| `T::set_mod(int m)` | 動的な法のみ。`void`。$1\le m\le$ `INT_MAX` |
| `+`、`-`、`*`、`/` | 片方が整数でもよい（`T(x)` に補正してから計算）。`/` は右辺が可逆であること |
| `+=`、`-=`、`*=`、`/=` | 左辺は `T` に限る（右辺は整数でもよい）。`/=` は右辺が可逆であること |
| 単項 `+`、`-`、前置・後置の `++`、`--` | `++` は $M-1$ の次が 0、`--` は 0 の前が $M-1$ |
| `==`、`!=` | 整数との比較は、整数を補正してから比べる（`ModInt998244353(5) == 998244358` は真）。`<` などの大小比較はない |
| `pow(n)` | $x^n$。`n` は 128 bit までの整数型。負なら $x$ が可逆であること |
| `inv()` | 逆元。可逆であること |
| `try_inv()` | `std::optional<T>`。可逆なら逆元、不可逆なら `std::nullopt` |
| `os << x` | `os << x.val()` と同じ。既定は十進で、ストリームの設定（`std::hex` など）に従う |
| `is >> x` | 十進トークンを 1 つ読む |
| `batch_inv(a)` | `std::vector<T>`。`a` の各要素の逆元。グローバル関数（後述） |
| `inverse_table<T>(n)` | `std::vector<T>`（長さ $n+1$）。添字 0 は 0、添字 $i$ は $i$ の逆元。グローバル関数（後述）。`T` は明示する |

大小比較やハッシュが必要なときは `val()` を使ってください。

## 法と可逆性

### 動的な法

- 既定の法は $998244353$ で、`set_mod` なしでも使えます。
- 同じ `Id` の型は法を共有します。`set_mod` はその型のすべての値に影響し、他の `Id` や固定法には影響しません。
- `set_mod` は、すでにある値を新しい法に変換しません。**同じ `Id` で法を変えた後は、変更前の値や階乗表などを使わず、元の整数から作り直してください。** 古い値は $[0,M)$ に入っている保証がなく、以降の結果は不定です。複数の法を並べて使うなら `Id` を分けます。
- 複数テストケースで法が変わる問題では、ケースの先頭で `set_mod` を呼び、そのケースの値だけを使います。

### 前提条件

違反しても例外は出ません。`assert` で検査するものは、`NDEBUG` を定義すると検査されません。

| 対象 | 前提 | 違反したとき |
| --- | --- | --- |
| `StaticModInt<M>` | $M\ge1$ | `static_assert` |
| `set_mod(m)` | $m\ge1$ | `assert` |
| `raw(x)` | $0\le x<M$ | 検査なし。以降の演算結果が不定 |
| `inv()`、`/`、`/=`、負の指数の `pow` | 値が $M$ と互いに素 | `assert`。`NDEBUG` では不正な値になる |
| `batch_inv(a)` | 全要素が可逆 | 同上 |
| `inverse_table<T>(n)` | $0\le n<M$、かつ $1,\dots,n$ がすべて可逆 | `assert`（$n$ の範囲も同じ）。`NDEBUG` では不正な値になる |

範囲が保証できる添字には `raw`、それ以外は通常のコンストラクタを使います。例えば [montmort_number_mod](https://mkr33m.github.io/mkreem_library/tests/verify/modint/montmort_number_mod.test.cpp.html) は、$n<M$ のときだけ `raw(k)` を使い、そうでなければ `++` で $k \bmod M$ を数えています。

### 合成数の法

値 $x$ が可逆であるのは $\gcd(x,M)=1$ のときで、素数の法なら 0 以外です。このクラスは法が素数かどうかを調べません。

- 可逆性が分からないときは `try_inv()` を使います。`x / y` も、$x$ が $y$ の倍数であっても、$y$ が不可逆なら定義されません。
- 法 1 では唯一の値 0 が可逆で、逆元は 0 です。`try_inv()` は 0 を返します。

### 補正と累乗の境界

- `T(x)` は、負の値、$M$ 以上の値、符号付き整数の最小値（`INT_MIN`、`LLONG_MIN`、`__int128` の最小値）も $[0,M)$ に補正します。`-x` は 0 のとき 0 のままです。
- `pow(0)` は常に 1 で、$0^0=1$ です。法 1 では 0 になります。
- `pow` の負の指数は $x^{-1}$ の累乗です。符号付きの最小値も扱えます。底が不可逆な負の指数は前提違反です。
- 法が `INT_MAX` でも、加算・乗算・累乗の途中でオーバーフローしません。

## 入出力と 128 bit の違い

| 対象 | 扱える範囲 |
| --- | --- |
| `T(x)`、`pow(n)` の指数 | `bool`、`char` 系を含む整数型。`__int128` と `unsigned __int128` まで |
| `val()` | 32 bit の `unsigned` |
| `os << x` | `val()` の出力（既定は十進）。128 bit 整数の出力ではない |
| `is >> x` | 空白区切りの十進トークン 1 つ。先頭に `+` か `-` を 1 つ付けてよい。桁数に上限がなく、128 bit を超えても法で補正して読む |

`is >> x` は、空のトークン、符号だけ、数字以外の文字を含むトークンを不正とみなし、`failbit` を設定して `x` を変えません。トークンは読み捨てられます。入力が尽きたときも `x` は変わりません。

`__int128` を `std::cin`・`std::cout` で読み書きするには [INT128](https://mkr33m.github.io/mkreem_library/Others/INT128.hpp.html) を使います。そちらは範囲外で `failbit` になりますが、`T` の `>>` は範囲外がなく補正します。`unsigned __int128` の入出力はどちらにもありません。

`>>` は 1 トークンごとに `std::string` を作ります。入力が多いときは、整数として読んでから `T(x)` に変換してください。

## batch_inv

```cpp
template<class Mint>
std::vector<Mint> batch_inv(const std::vector<Mint>& a);
```

`b[i] = a[i]` の逆元となる配列を返します。`a` は変更しません。

- 空の `a` には空の配列を返します。
- 空の `a` では逆元を計算しません。
- 全要素が可逆であることが前提です。1 つでも不可逆なら、内部で逆元を求める 1 回の `inv()` が失敗します（`NDEBUG` では結果が不定）。
- 累積積を作り、全体の逆元を（空でなければ）1 回だけ求めて、後ろから各逆元を復元します。乗算の依存を短くするため、累積積を複数の系列に分けて進めます。可逆性の前提、結果、計算量はどの経路でも同じです。
  - 既定（スカラー）: 最大 6 系列。
  - このライブラリの `StaticModInt`・`DynamicModInt` で、x86-64 の GCC / Clang、実行 CPU が AVX2 対応、法が奇数、要素数が 64 以上のとき: 自動的に、8 要素ずつ 4 系列の Montgomery 積を使います。4 系列の総積は 8 個にまとめ、端数の要素と合わせて（最大 15 個）スカラーの処理に渡すので、逆元の計算は全体で 1 回です。
  - `MODINT_PORTABLE` を定義すると、AVX2 の経路を使わずスカラーに固定します。`ModInt.hpp` の include より前に定義してください。
- 別の型を渡すには、`Mint` が次を満たす必要があります。コピー・代入ができ、既定構築できる。整数 `1` を代入すると単位元になる。`*`、`*=` が可換な積である。`inv()` がある。ACL の `modint` はこれを満たしますが、AVX2 の経路は使いません。

## inverse_table

```cpp
template<class Mint>
std::vector<Mint> inverse_table(int n);
```

$1,2,\dots,n$ の逆元の表を返します。`t = inverse_table<Mint>(n)` とすると、`t` の長さは $n+1$ で、`t[0]` は 0（番兵。0 の逆元ではありません）、$1\le i\le n$ で `t[i]` は $i$ の逆元です。テンプレート引数の `Mint` は引数から推論できないので、明示します。

- 前提は $0\le n<M$ で、$1,\dots,n$ がすべて可逆なことです。素数の法なら $0\le n<M$ だけで足ります。違反しても例外は出ません（`assert` は `NDEBUG` で無効）。
- `n = 0` は長さ 1 の `{0}` を返し、逆元は計算しません。
- 合成数の法では、$M$ の最小の素因数を $p$ として $n<p$ が必要です。例えば $M=12$ は $n=1$ まで、$M=1009\cdot1013$ は $n=1008$ までです。範囲に不可逆な値があると、内部の `inv()` が失敗します（`NDEBUG` では結果が不定）。
- 調和数 $\sum 1/i$ や、漸化式の中で $x/i$ を何度も求める場面など、添字そのものの逆元を引くときに使います。入力の配列を作らず、結果以外の作業領域は定数です。
- `batch_inv` との使い分けです。逆元がほしい値が $1,\dots,n$ ならこちらを、任意の値の列なら `batch_inv` を使います。`batch_inv(a)` は入力の配列 `a` を 1 つだけ渡し、逆元の配列を戻り値で受け取ります。`inverse_table<Mint>(n)` は整数 `n` を 1 つだけ渡せばよく、入力の配列は要りません。
- 型は、このライブラリの `StaticModInt`・`DynamicModInt` のほか、`Mint::mod()`、`Mint::raw(int)`、`*`、`*=`、`inv()` があり、既定構築で 0 になる型（ACL の `modint` など）が使えます。
- 逆元を計算する回数は次のとおりです。可逆性の前提、結果、計算量の式はどの経路でも同じです。
  - 既定（スカラー）: 添字から $1,\dots,n$ を作りながら `batch_inv` と同じ累積積で求めます。逆元の計算は、$n=0$ なら 0 回、$n\ge1$ なら 1 回です。
  - このライブラリの型で、x86-64 の GCC / Clang、実行 CPU が AVX2 対応、法が奇数かつ $2^{30}$ 未満、$n\ge512$ のとき: 自動的に AVX2 の経路を使います。区間に分けて進み、区間ごとに逆元を 1 回計算します。区間の幅は先頭から順に広がり、最大 4096 です。偶数の逆元は $1/(2k)=(1/k)/2$ で、すでに求めた値から作ります。
  - `MODINT_PORTABLE`（`ModInt.hpp` の include より前に定義）では、AVX2 の経路を使いません。ACL の型もスカラーです。

使用例です。入力はありません。

```cpp
#include <cassert>
#include <iostream>
#include <vector>
#include "Math/ModInt.hpp"

int main() {
    using mint = ModInt998244353;
    const int n = 5;
    const std::vector<mint> t = inverse_table<mint>(n);   // 長さ n + 1
    assert(t.size() == std::size_t(n) + 1 && t[0] == 0);
    for (int i = 1; i <= n; ++i) assert(t[i] * i == 1);
    std::cout << t[4] << '\n';                            // 4 の逆元
}
```

出力は次のとおりです。

```
748683265
```

## 計算量

| 操作 | 時間 |
| --- | --- |
| 構築、`+`、`-`、`*`、`++`、`--`、比較、`val`、`raw`、`set_mod` | $O(1)$ |
| `inv`、`try_inv`、`/` | $O(\log M)$（素数の法でも拡張 Euclid 法。終盤の小さい余りは係数表でまとめて処理） |
| `pow(n)` | $O(\log(1+\lvert n\rvert))$ 回の乗算（`n = 0` を含む）。負の指数は逆元 1 回を追加 |
| `batch_inv(a)`（$n$ 要素） | 逆元は $n=0$ なら 0 回、$n\ge1$ なら 1 回。乗算は $O(n)$ 回。$O(n+\log M)$ 時間、追加空間は結果の $O(n)$ |
| `inverse_table<T>(n)` | $O(n+1)$ 時間（法のビット長を一定とする）。結果以外の追加空間は $O(1)$。逆元の計算は、スカラーで $n=0$ なら 0 回、$n\ge1$ なら 1 回、AVX2 で $O(1+n/4096)$ 回 |
| `is >> x`（トークン長 $L$） | $O(L)$ 時間、$O(L)$ 空間 |

128 bit の整数からの構築は 128 bit の剰余を使うので、64 bit 以下の型より遅くなります。必要なときだけ使ってください。

## ACL からの置換

ACL の `atcoder::modint` 系は、名前を次のように置き換えます。

| ACL | このライブラリ |
| --- | --- |
| `atcoder::static_modint<M>` | `StaticModInt<M>` |
| `atcoder::dynamic_modint<Id>` | `DynamicModInt<Id>` |
| `atcoder::modint998244353` | `ModInt998244353` |
| `atcoder::modint1000000007` | `ModInt1000000007` |
| `atcoder::modint` | `ModInt` |

`mod()`、`val()`、`raw()`、`pow`、`inv`、`set_mod`、四則演算、`++`、`--`、整数からの構築、既定の法 $998244353$ は ACL と同じ使い方です。次の点が増えます。

- `pow` の指数は任意の整数型で、負でもよい（ACL は `long long` で $n\ge0$）。
- `try_inv`、`batch_inv`、`inverse_table`、`std::istream`・`std::ostream` との入出力。
- 128 bit の指数と、桁数に上限のない十進入力。（128 bit 整数からの構築は同梱の ACL でも可能です。）

置き換えるときの注意です。

- ACL の型とは別の型です。ACL の `modint` を要求する関数（`atcoder::convolution` の `modint` 版など）や、ACL の内部の型判定には直接渡せません。畳み込みは、下のようにこのライブラリの `::convolution` を使います。
- 自分で定義した `operator<<`・`operator>>` が置き換え後の型に一致すると、曖昧になりコンパイルエラーです。その定義は削除してください。
- `ModInt` と `atcoder::modint` はどちらも `Id` が $-1$ ですが、法は別々に管理されます。法を変えるなら、それぞれに `set_mod` が必要です。どちらも既定の法 $998244353$ のままなら、`set_mod` は不要です。
- `using namespace atcoder;` と `using namespace modular;` を同時に書くと、`modint` などの名前が曖昧になります。

畳み込みの例です。[Math/convolution.hpp](https://mkr33m.github.io/mkreem_library/Math/convolution.hpp.html) の `::convolution(a, b)` には、固定法・動的法の `std::vector<T>` をそのまま渡せ、整数への変換は要りません。動的法では、呼ぶ時点の `T::mod()` で計算します。

```cpp
#include <cassert>
#include <vector>
#include "Math/ModInt.hpp"
#include "Math/convolution.hpp"

int main() {
    using mint = ModInt998244353;
    const std::vector<mint> a{1, 2, 3}, b{4, 5};
    const std::vector<mint> c = ::convolution(a, b);   // (1+2x+3x^2)(4+5x)
    assert(c.size() == 4);
    assert(c[0] == 4 && c[1] == 13 && c[2] == 22 && c[3] == 15);
}
```

## 他のページとの関係

内部ヘッダー `Math/detail/modint_traits.hpp` が、このライブラリの型と ACL の型の両方について、法が固定か動的かを判別します。直接 include する必要はありません。

- [Matrix](https://mkr33m.github.io/mkreem_library/Math/Matrix.hpp.html)、[MatrixProduct](https://mkr33m.github.io/mkreem_library/Math/MatrixProduct.hpp.html)、[SparseMatrix](https://mkr33m.github.io/mkreem_library/Math/SparseMatrix.hpp.html)、[LinearAlgebra](https://mkr33m.github.io/mkreem_library/Math/LinearAlgebra.hpp.html): 行列積の専用処理は、演算が既定の `AddMulOps` で、法が固定で、行列の寸法などの条件を満たすときに使われます（条件は MatrixProduct のページを参照）。行列式・逆行列などの消去は素数の法が前提で、固定法ではコンパイル時に、動的法では実行時に素数かを検査します（動的法で素数でなければ `std::domain_error`）。
- [zeta_mobius](https://mkr33m.github.io/mkreem_library/Math/zeta_mobius.hpp.html): 固定法の `StaticModInt` が高速な経路の対象です（条件はそのページを参照）。動的法は汎用の経路で動きます。
- [LinearRecurrence](https://mkr33m.github.io/mkreem_library/Math/LinearRecurrence.hpp.html): 固定法・動的法のどちらも使えます。畳み込みには、[convolution](https://mkr33m.github.io/mkreem_library/Math/convolution.hpp.html) と共通の NTT を使います。`LinearRecurrence` のコード自体は ACL の `modint` ヘッダーに依存するため、使う提出には ACL が必要です。`ModInt.hpp` 単体が ACL に依存しないことは変わりません。
- [Binom](https://mkr33m.github.io/mkreem_library/Math/Binom.hpp.html): `BinomMod<ModInt998244353>` のように渡せます。動的法の `BinomMod` は、法を変えたら作り直してください。
- [BinomPrimeBatch](https://mkr33m.github.io/mkreem_library/Math/BinomPrimeBatch.hpp.html): 素数の法で、多数の二項係数をまとめて求めます。`batch_inv` を使うのは AVX2 経路の分母だけで、通常経路は階乗と逆階乗の表から求めます。
- [SparseFPSExp](https://mkr33m.github.io/mkreem_library/Math/SparseFPSExp.hpp.html): 疎な形式的冪級数の `exp` です。素数の法が前提です。AVX2 の直接計算（条件と、圧縮後の最大次数が 8 以下であることはそのページを参照）だけは、`inverse_table` と同じ内部処理で連続整数の逆元表を出力の配列に作り、計算済みの逆元を係数で順に上書きします。他の経路は `batch_inv` を内部で使います。公開 API、入出力、計算量は変わりません。

## Verify

- [`tests/verify/modint/binomial_coefficient_prime_mod.test.cpp`](https://mkr33m.github.io/mkreem_library/tests/verify/modint/binomial_coefficient_prime_mod.test.cpp.html): [Library Checker `binomial_coefficient_prime_mod`](https://judge.yosupo.jp/problem/binomial_coefficient_prime_mod)。`DynamicModInt<>` に `set_mod` で法を設定し、[BinomPrimeBatch](https://mkr33m.github.io/mkreem_library/Math/BinomPrimeBatch.hpp.html)`<ModInt>` を $\min(p-1,\,9999999)$ までの範囲で構築します。クエリは 16384 件ずつ `comb` に渡して答えを出力します。`comb` が分母を `batch_inv` にまとめて逆元にするのは AVX2 経路だけで、通常経路は階乗と逆階乗の表を使います。階乗の求め方などは BinomPrimeBatch のページを参照してください。
- [`tests/verify/modint/exp_of_formal_power_series_sparse.test.cpp`](https://mkr33m.github.io/mkreem_library/tests/verify/modint/exp_of_formal_power_series_sparse.test.cpp.html): [Library Checker `exp_of_formal_power_series_sparse`](https://judge.yosupo.jp/problem/exp_of_formal_power_series_sparse)。`ModInt998244353` で項を `raw` で読み、[SparseFPSExp](https://mkr33m.github.io/mkreem_library/Math/SparseFPSExp.hpp.html) の `sparse_fps_exp(n, terms)` を呼びます。漸化式の解き方、逆元の求め方、AVX2 の経路は SparseFPSExp のページを参照してください。
- [`tests/verify/modint/montmort_number_mod.test.cpp`](https://mkr33m.github.io/mkreem_library/tests/verify/modint/montmort_number_mod.test.cpp.html): [Library Checker `montmort_number_mod`](https://judge.yosupo.jp/problem/montmort_number_mod)。`DynamicModInt<>` で $D_k=kD_{k-1}+(-1)^k$ を求めます。$\pm1$ は `++`、`--` で加減します。$n<M$ なら `raw(k)` を掛け、$n\ge M$ なら `++` で $M$ を法として数えた値を $k$ の代わりに掛けます。
