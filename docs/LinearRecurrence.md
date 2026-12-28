---
title: LinearRecurrence
documentation_of: //Math/LinearRecurrence.hpp
---

線形漸化式の第 $n$ 項、区間和、連続する項を、$n$ が $10^{18}$ でも求めます。漸化式が分からない列には、先頭の項から漸化式を復元する `berlekamp_massey` を使います。

漸化式は、次数 $d$、初期値 $a_0,\ldots,a_{d-1}$、係数 $c_0,\ldots,c_{d-1}$ で与えます。

$$a_n=c_0a_{n-1}+c_1a_{n-2}+\cdots+c_{d-1}a_{n-d}\quad(n\ge d)$$

`c[0]` が直前の項 $a_{n-1}$ の係数で、`c[d-1]` が $d$ 個前の項 $a_{n-d}$ の係数です。Fibonacci 数なら `a = {0, 1}`、`c = {1, 1}` です。添字は 0 始まりで、区間は半開区間 $[l,r)$ です。`#include "Math/LinearRecurrence.hpp"` だけで使えます（C++17 以上。内部で ACL を読み込みます）。自前の [ModInt](https://mkr33m.github.io/mkreem_library/Math/ModInt.hpp.html) を使うときは、`#include "Math/ModInt.hpp"` も書きます。

## 目的別の使い分け

| やりたいこと | 使うもの | 結果 |
| --- | --- | --- |
| $a_n$ を 1 回だけ求める | `linear_recurrence(a, c, n)` | `T` |
| 同じ漸化式で $a_n$ を何度も求める | `LinearRecurrence<T> f(a, c)` を作り、`f[n]`（`f.nth(n)`） | `T` |
| $a_0+\cdots+a_{r-1}$ | `f.prefix_sum(r)` | `T` |
| $a_l+\cdots+a_{r-1}$ | `f.sum(l, r)` | `T` |
| $a_k,\ldots,a_{k+count-1}$ をまとめて | `f.terms(k, count)` | `std::vector<T>` |
| 同じ `c` で初期値だけ違う列の $a_n$ | `w = f.coefficients(n)` を 1 回求め、$\sum w_ib_i$ を自分で計算する | `std::vector<T>` |
| 先頭の項だけが分かっていて、漸化式が未知 | `berlekamp_massey(s)`、または `LinearRecurrence<T>::from_sequence(s)` | 係数、またはモデル |

- `prefix_sum(r)` と `sum(l, r)` は $a_r$ を含みません。$a_0+\cdots+a_r$ を求めるときは、`r < UINT64_MAX` なら `prefix_sum(r + 1)` です。`r` が最大値（`UINT64_MAX`）のときは `r + 1` が桁あふれするので、`prefix_sum(r) + f[r]` とします。
- 連続する項は、`terms` で 1 回にまとめて計算できます。`terms` のほうが必ず速いとは限りません。
- `f` は結果を保存しません。`f[n]` は呼ぶたびに同じ計算をするので、同じ値は変数に取っておきます。
- 体が必要なのは `berlekamp_massey` と `from_sequence` だけです。それ以外は、単位元のある可換環（整数型、ACL の modint、自前の [ModInt](https://mkr33m.github.io/mkreem_library/Math/ModInt.hpp.html)、素数でない法の modint など）で使えます。
- $d\times d$ 行列の累乗で書ける DP は、1 つの成分が次数 $d$ 以下の線形漸化式を満たします。素数の法なら、愚直な DP で先頭の $2d$ 項を求めて `from_sequence` に渡す方法が使えます。BM が使えない法では [MatrixPower](https://mkr33m.github.io/mkreem_library/Math/MatrixPower.hpp.html) や [Matrix](https://mkr33m.github.io/mkreem_library/Math/Matrix.hpp.html) を使います。

## 使用例

整数型での基本です。Fibonacci 数 $0,1,1,2,3,5,8,13,21,34,55,\ldots$ を使います。

```cpp
#include <cassert>
#include <vector>
#include "Math/LinearRecurrence.hpp"

int main() {
    const LinearRecurrence<long long> fib({0, 1}, {1, 1});
    assert(fib.order() == 2);
    assert(fib[10] == 55);
    assert(fib.prefix_sum(10) == 88);  // a[0] + ... + a[9]
    assert(fib.sum(3, 7) == 18);       // a[3] + a[4] + a[5] + a[6] = 2 + 3 + 5 + 8
    assert((fib.terms(10, 3) == std::vector<long long>{55, 89, 144}));
    assert((fib.coefficients(10) == std::vector<long long>{34, 55}));  // a[10] = 34 * a[0] + 55 * a[1]

    // 1 回だけなら関数でよい。波括弧では T を推定できないので T を書く
    assert(linear_recurrence<long long>({0, 1}, {1, 1}, 10) == 55);

    // 末尾の係数が 0 でもよい。c がすべて 0 なら先頭の d 項だけの列（7, 2, 5, 0, 0, ...）
    const LinearRecurrence<long long> finite({7, 2, 5}, {0, 0, 0});
    assert(finite[2] == 5 && finite[3] == 0);
    assert(finite.prefix_sum(1000000000000000000ULL) == 14);

    // 空の 2 列は零列
    const LinearRecurrence<long long> zero({}, {});
    assert(zero[12345] == 0 && zero.sum(0, 100) == 0);
}
```

modint では、$n=10^{18}$ や $k+count>2^{64}$ も扱えます。周期 3 の列 $1,2,3,1,2,3,\ldots$（`a[n] = a[n-3]`）で確かめます。

```cpp
#include <atcoder/modint>
#include <cassert>
#include <cstdint>
#include <vector>
#include "Math/LinearRecurrence.hpp"

int main() {
    using mint = atcoder::modint998244353;

    const LinearRecurrence<mint> p({1, 2, 3}, {0, 0, 1});
    const std::uint64_t n = 1000000000000000000ULL;  // 10^18
    assert(p[n] == 2);                                // 10^18 mod 3 = 1 なので a[1]
    assert(p.prefix_sum(n) == mint(1999999999999999999ULL));  // 6 * (10^18 / 3) + a[0]
    // 添字は 2^64-2, 2^64-1, 2^64, 2^64+1。k + count が 2^64 を超えてよい
    assert((p.terms(UINT64_MAX - 1, 4) == std::vector<mint>{3, 1, 2, 3}));

    // 同じ c で初期値だけ違う列: Fibonacci 数 (0, 1) と Lucas 数 (2, 1)
    const LinearRecurrence<mint> fib({0, 1}, {1, 1});
    const auto w = fib.coefficients(50);  // a[50] = w[0] * a[0] + w[1] * a[1]
    assert(w[1] == mint(12586269025LL));                // F(50)
    assert(w[0] * 2 + w[1] * 1 == mint(28143753123LL));  // L(50)
}
```

漸化式が分からないときは、先頭の項から復元します。復元には体が必要です。ここでは素数を法とする modint を使います。Tribonacci 数（`a[n] = a[n-1] + a[n-2] + a[n-3]`）の先頭 10 項を渡します。

```cpp
#include <atcoder/modint>
#include <cassert>
#include <vector>
#include "Math/LinearRecurrence.hpp"

int main() {
    using mint = atcoder::modint998244353;

    const std::vector<mint> seq = {0, 0, 1, 1, 2, 4, 7, 13, 24, 44};
    const auto c = berlekamp_massey(seq);
    assert((c == std::vector<mint>{1, 1, 1}));

    const auto f = LinearRecurrence<mint>::from_sequence(seq);  // 初期値は seq の先頭 3 項
    assert(f.order() == 3);
    assert(f[20] == 35890);

    assert(berlekamp_massey(std::vector<mint>{}).empty());   // 空列は次数 0
    assert(berlekamp_massey(std::vector<mint>(5)).empty());  // 全て 0 の列も次数 0
}
```

法を実行時に決める `atcoder::modint` は、`set_mod` を先に呼びます。合成数の法でも `prefix_sum` や `nth` は使えます（ABC293 E の形です）。

```cpp
#include <atcoder/modint>
#include <cassert>
#include "Math/LinearRecurrence.hpp"

int main() {
    using mint = atcoder::modint;
    mint::set_mod(6);                           // 値や LinearRecurrence を作る前に決める
    const LinearRecurrence<mint> pw({1}, {3});  // a[n] = 3^n
    assert(pw.prefix_sum(4).val() == 4);        // 1 + 3 + 9 + 27 = 40 ≡ 4 (mod 6)
}
```

自前の `ModInt` でも、ACL の modint と同じ書き方で使えます。固定法は `ModInt998244353`、`StaticModInt<M>`、動的な法は `ModInt`（`DynamicModInt<Id>`）です。

```cpp
#include <cassert>
#include <cstdint>
#include <vector>
#include "Math/LinearRecurrence.hpp"
#include "Math/ModInt.hpp"

int main() {
    using mint = ModInt998244353;
    const LinearRecurrence<mint> p({1, 2, 3}, {0, 0, 1});
    const std::uint64_t n = 1000000000000000000ULL;  // 10^18
    assert(p[n] == 2);
    assert(p.prefix_sum(n) == mint(1999999999999999999ULL));

    const auto f = LinearRecurrence<mint>::from_sequence(std::vector<mint>{0, 0, 1, 1, 2, 4, 7, 13, 24, 44});
    assert(f.order() == 3 && f[20] == 35890);

    // 動的な法は set_mod を先に呼ぶ
    ModInt::set_mod(6);
    const LinearRecurrence<ModInt> pw({1}, {3});  // a[n] = 3^n
    assert(pw.prefix_sum(4).val() == 4);          // 40 ≡ 4 (mod 6)
}
```

## API

`n`、`r`、`l`、`k` は `std::uint64_t`、`count` は `std::size_t` です。`d` は次数 `order()`、$L$ は `berlekamp_massey` に渡す列の長さです。

| 呼び出し | 結果 |
| --- | --- |
| `linear_recurrence(a, c, n)` | $a_n$。`a` と `c` の長さが違えば `std::invalid_argument` |
| `LinearRecurrence<T> f(a, c)` | 初期値 `a`、係数 `c` を持つ。値渡しなので右辺値は移動される。長さが違えば `std::invalid_argument` |
| `LinearRecurrence<T>::from_sequence(s)` | `berlekamp_massey(s)` の係数と、`s` の先頭から係数の個数分の項を初期値にした `LinearRecurrence<T>` |
| `f.order()` | $d$（`std::size_t`） |
| `f.nth(n)`、`f[n]` | $a_n$ |
| `f.coefficients(n)` | 長さ $d$ の `std::vector<T>` の `w`。$a_n=\sum_{i<d}w_ia_i$ |
| `f.prefix_sum(r)` | $\sum_{i<r}a_i$。$r=0$ なら 0 |
| `f.sum(l, r)` | $\sum_{l\le i<r}a_i$。`l == r` なら 0。`l > r` は `std::invalid_argument` |
| `f.terms(k, count)` | $a_k,\ldots,a_{k+count-1}$ の `std::vector<T>`。`count == 0` なら空 |
| `berlekamp_massey(s)` | `s` を生成できる最小次数の係数 `c`（`std::vector<T>`）。$a_n=\sum_jc_ja_{n-1-j}$ |

`const` なのは非 static の照会関数（`order`、`nth`、`operator[]`、`coefficients`、`prefix_sum`、`sum`、`terms`）です。コンストラクタと static な `from_sequence` は対象外です。

## 仕様と制約

- 初期値と係数の長さは同じ $d$ です。$n<d$ の項は `a[n]` そのものです。
- $d=0$（空の 2 列）は零列です。`nth`、`prefix_sum`、`sum` は 0、`terms` は 0 が `count` 個です。係数が 0 でもよく、末尾の `c[d-1]` が 0 でも構いません。
- `coefficients(n)` の `w` は、$x^n$ を $x^d-c_0x^{d-1}-\cdots-c_{d-1}$ で割った余りの係数です。$n<d$ なら $w_n=1$ で他は 0、$d=0$ なら空です。`w` は初期値に依存しないので、同じ `c` の別の初期値 `b` では $\sum w_ib_i$ で $b_n$ が得られます。
- `terms(k, count)` は、$k\ge d$ では添字 $k+count$ を計算しません。$k<d$ のときだけ、先頭から $k+count$ 項を展開しますが、`count` を先に検査するので加算は安全な範囲に限られます。$k\ge d$ なら $k+count$ が $2^{64}$ を超えてもよく、各項は正しく求まります。
- 添字の型は符号なしです。負の `int` を渡すと $2^{64}$ に近い巨大な値になります。たとえば `f.sum(-1, 5)` は `l > r` なので `std::invalid_argument` ですが、`f[-1]` は例外にならず、巨大な添字の項を返します。
- `berlekamp_massey` と `from_sequence` 以外の `T` の条件は次のとおりです。`T(0)` と `T(1)` を作れ、`+` と `*` が使えて、乗法が可換で単位元があることです。`prefix_sum` と `sum` は `-` も使います。`==`、除算、`+=` は使いません。
- `berlekamp_massey` と `from_sequence` の `T` は体です。`==`、`-`、`/` が必要で、ACL の modint や自前の `ModInt` なら素数の法に限ります。
- ACL の `static_modint`・`dynamic_modint` と、自前の `StaticModInt<M>`・`DynamicModInt<Id>`（`ModInt`、`ModInt998244353` など）には、同じ条件で高速な経路があります。それ以外の型には一般の計算（Kitamasa 法）を使います。
- 自前の `ModInt` は、漸化式の内部で ACL の NTT や畳み込みを使うときに、値を ACL の型へ変換します。`LinearRecurrence` 自体は ACL に依存したままです。変換する場面は「AVX2」の節にまとめています。

| 場面 | 結果 |
| --- | --- |
| `LinearRecurrence(a, c)` または `linear_recurrence(a, c, n)` で `a.size() != c.size()` | `std::invalid_argument` |
| `sum(l, r)` で `l > r` | `std::invalid_argument` |
| `terms(k, count)` で、空列（`d == 0`）、`count` が 0 または 1、結果が初期値に収まる場合を除き、`count > a.max_size() - (d - 1)`（`a` は初期値の `std::vector<T>`） | `std::length_error` |

## 注意点

- 整数型を使うときは、答えが収まるだけでは足りません。`coefficients` の `w` や、途中の積・和も型に収まる必要があります。`long long` などの符号付き整数のオーバーフローは未定義動作です。`std::uint64_t` なら $2^{64}$ を法とする環として計算されます。収まる保証がなければ modint を使います。
- `atcoder::modint`（`dynamic_modint`）と自前の `ModInt`（`DynamicModInt<Id>`）は、値や `LinearRecurrence` を作る前に `set_mod` で法を決め、使い終わるまで変えません。法の変更を検出する処理はなく、変えると答えが誤ります。法を変えるときは、新しい法で初期値と係数から作り直します。
- 合成数の法でも、`nth`、`prefix_sum`、`sum`、`terms`、`coefficients` は使えます。除算を使うのは `berlekamp_massey` と `from_sequence` だけです。
- `linear_recurrence({0, 1}, {1, 1}, 10)` のように波括弧を直接渡すと、`T` を推定できずにコンパイルエラーになります。`std::vector<T>` の変数を渡すか、`linear_recurrence<long long>(...)` のように `T` を書きます。

### berlekamp_massey の結果をどこまで信じるか

`berlekamp_massey(s)` は、与えた有限列 `s` を生成できる最小の次数 $\ell$ の係数を返します。$\ell\le L$ です。空列と全て 0 の列は空の `std::vector` を返し、`from_sequence` は零列を返します。

返るのは、観測と矛盾しない最短の漸化式だけです。将来の項は保証されません。たとえば `{1, 2, 4}` を渡すと `{2}`（$a_n=2a_{n-1}$）が返りますが、真の列が $1,2,4,7,\ldots$ でも 3 項では区別できません。

- 真の列が次数 $D$ 以下の漸化式を満たすと分かっているなら、先頭の $2D$ 項があれば最小の漸化式が一意に決まり、真の列と一致します。$D$ は、DP の状態数や遷移行列の次数などから見積もります。
- $D$ が分からないときは、返った次数 $\ell$ が $2\ell\le L$ になっているか確かめます。$\ell$ が $L$ に近いときは、項を増やして $\ell$ が変わらないことを確認します。

## 計算量

### 操作ごとの目安

| 操作 | 一般の `T`（Kitamasa 法） | ACL の modint で速くなる条件 |
| --- | --- | --- |
| `nth`、`[]`、`linear_recurrence` | $O(1+d^2\log(n+2))$ 時間、$O(1+d)$ 空間 | 次数が大きいと $O(d\log d\log n)$（下の表） |
| `coefficients(n)` | 同じ | $O(d\log d\log n)$。条件は最後の箇条書き |
| `prefix_sum(r)` | $r\le d$ なら $O(r)$。それ以外は次数 $d+1$ の `nth` | 次数 $d+1$ で下の表を判定する |
| `sum(l, r)` | 空区間（`l == r`）は $O(1)$。1 項（`r-l == 1`）は `nth(l)`。ほかは `prefix_sum` 2 回 | 同じ |
| `terms(k, count)` | $d=0$、または結果が初期値に収まるなら $O(count)$。`count == 0` は $O(1)$。$k\ge d$ なら `coefficients(k)` に $O(d\cdot count)$ を加えたもの。$O(d+count)$ 空間 | $k\ge d$、$d>96$、$count>96$、$d+count\le2^{23}$ なら $O((d+count)\log(d+count))$ を加えたもの |
| `berlekamp_massey(s)`、`from_sequence(s)` | $O(L^2)$ 時間、$O(L)$ 空間 | 同じ |

`terms(k, count)` は、次の順に処理します。

1. `count == 0` または $d=0$ なら、0 が `count` 個の列を返します（`count == 0` は $O(1)$、それ以外は $O(count)$）。
2. `count == 1` なら `nth(k)` です。
3. $k<d$ で `count` が初期値の範囲に収まれば、初期値をそのまま返します。$O(count)$ 時間です。
4. `count > a.max_size() - (d - 1)` なら `std::length_error` です。
5. $k<d$ なら、先頭から $k+count$ 項を展開します。$O(d\cdot count)$ 時間です。
6. $k\ge d$ なら、$x^k$ の余り `w = coefficients(k)` を 1 回だけ求め、$a_{k+j}=\sum_iw_ia_{i+j}$ で連続項を作ります。この式で使う項は $a_{d+count-2}$ までなので、添字 $k+count$ は現れません。

`prefix_sum(r)` は、$r>d$ のとき、元の特性多項式に $(x-1)$ を掛けた次数 $d+1$ の漸化式で $S_r$ を求めます。`sum(l, r)` は、$r-l\ge2$ のとき `prefix_sum(r) - prefix_sum(l)` を計算します。

### nth の経路（ACL・自前の modint）

以下の「`static_modint`」は ACL の `static_modint` と自前の `StaticModInt<M>`、「動的な法」は ACL の `dynamic_modint` と自前の `DynamicModInt<Id>` を指し、どちらも同じ条件で判定します。

$m$ を法として、素数の `static_modint` に限り、$2^e$ を $m-1$ を割り切る最大の 2 冪とします（$998244353$ なら $e=23$）。$e$ は素数の `static_modint` についてだけ定義され、法 1 を含む素数でない法や動的な法は、この判定に入りません。

| 条件（上から順に判定） | 方法 | 時間 |
| --- | --- | --- |
| $d=0$、または $n<d$ | 0、または初期値 | $O(1)$ |
| $d=1,2$ | 閉じた形 | $O(\log n)$ |
| $n-d<48$（modint 以外は $<8$） | 項を順に展開 | $O(d(n-d+1))$ |
| $d\le3$ | Kitamasa 法 | $O(\log n)$ |
| 小〜中次数 | 内積による Bostan–Mori 法 | $O(d^2\log n)$ |
| 素数の `static_modint`、$e\ge7$、$2d\le2^e$ | 変換領域の Bostan–Mori 法 | $O(d\log d\log n)$ |
| 上記以外で $d\le2^{22}$ | 3 素数 CRT の Bostan–Mori 法 | $O(d\log d\log n)$ |
| 上記以外で $d>2^{22}$ | Kitamasa 法（`coefficients` と同じ） | 最後の箇条書き |

- 「小〜中次数」はおよそ $d\le200$（AVX2 が使えるときは約 100）です。変換長が 2 倍になった直後の次数（$d=257$ 前後から約 320 まで。AVX2 では 129 から約 160 まで）も内積を使います。NTT に向かない法（素数でない、動的、$2d>2^e$）では $d\le768$ まで内積を使います。これらは速度調整用の値で、変わることがあります。
- 変換領域の方法の条件は $2d\le2^e$ です。$998244353$ なら $d\le2^{22}$、$469762049$（$e=26$）なら $d\le2^{25}$ です。
- 3 素数 CRT は、$167772161$、$469762049$、$754974721$ で畳み込み、法 $m$ に戻します。$m<2^{31}$ なら成立するので、$10^9+7$、動的な法、素数でない法でも使えます。符号付きの積の上界から $d\le2^{22}$ に制限されます。変換領域の方法より定数が大きくなります。
- `coefficients(n)` は Kitamasa 法です。$n<d$ なら単位ベクトル、$n-d<8$ なら項を順に展開します。素数の `static_modint` で $e\ge7$、$d\ge96$、$2d\le2^e$ なら変換領域の乗算で、そうでなくても $512\le d\le2^{23}$ なら多項式の積（ACL の畳み込み、または 3 素数 CRT）で、どちらも $O(d\log d\log n)$ です。それ以外は $O(d^2\log n)$ です。

### AVX2

x86-64 の GCC / Clang では、実行時に CPU が AVX2 に対応していれば、NTT に AVX2 を自動で使います。対象は、3 素数 CRT の変換と、法 $m<2^{30}$ のときの変換領域の方法・`coefficients` の変換です。$m<2^{30}$ なら、内積を使う次数の境界も下げます。コンパイルオプションは要りません。無効にするには、`#include` より前に `#define MKREEM_RECURRENCE_PORTABLE` を書くか、`-DMKREEM_RECURRENCE_PORTABLE` を付けます。それ以外の環境では最初から使いません。答えは同じで、変わるのは速度だけです。

自前の `StaticModInt<M>` を NTT に使うとき、AVX2 を使う変換は値をそのまま扱います。次の場合は、変換の前後で ACL の `static_modint<M>` に値を写します。

- 通常の畳み込み（`mul`）のうち、同じ法で ACL の `convolution` を呼ぶ分岐（法が NTT 向きで、積の長さが上限以下、かつ両方の長さが 60 を超えるとき）。この分岐では常に変換します。小さいサイズの直接積では変換しません。
- AVX2 を使わない変換で、ACL のバタフライを呼ぶとき。`MKREEM_RECURRENCE_PORTABLE` を定義したとき、CPU が AVX2 に対応しないとき、$m\ge2^{30}$ のとき、長さが 16 未満のときです。

3 素数 CRT は、法の種類にかかわらず ACL の型で畳み込みます。答えは変わりません。回帰テストの CI 用スクリプトは、通常の設定（GCC）と `-DMKREEM_RECURRENCE_PORTABLE`（Clang）の両方でビルドして実行する構成です。

## アルゴリズムの要点

- Kitamasa 法: $P(x)=x^d-c_0x^{d-1}-\cdots-c_{d-1}$ として、$x^n\bmod P(x)=\sum_iw_ix^i$ を求めると $a_n=\sum_iw_ia_i$ です。$n$ の上位ビットから、二乗して $P$ で割り、ビットが 1 なら $x$ 倍します。
- Bostan–Mori 法: $Q(x)=1-c_0x-\cdots-c_{d-1}x^d$、$P(x)=A(x)Q(x)\bmod x^d$ とすると $\sum_na_nx^n=P(x)/Q(x)$ です。分子と分母に $Q(-x)$ を掛けると、分母は $x^2$ の多項式 $V(x^2)$ になります。分子は $n$ の偶奇に応じた側だけを残すので、次数を $d$ に保ったまま $n$ が半分になります。この積を、内積、変換領域、3 素数 CRT のいずれかで計算します。
- `prefix_sum`: $S_r=a_0+\cdots+a_{r-1}$ は、元の特性多項式に $(x-1)$ を掛けた次数 $d+1$ の漸化式を満たします。初期値は $S_0,\ldots,S_d$ です。
- `berlekamp_massey`: 先頭から 1 項ずつ予測の誤差を調べ、誤差が出るたびに係数を直します。最小の次数が必要な場合だけ係数の長さを伸ばします。

## 検証

`tests/verify/linear_recurrence/` には、次の問題に入力をそのまま渡す検証コードがあります。

- [Library Checker: Kth Term of Linearly Recurrent Sequence](https://judge.yosupo.jp/problem/kth_term_of_linearly_recurrent_sequence): `modint998244353` で `linear_recurrence(a, c, k)` を使います（`kth_term_of_linearly_recurrent_sequence.test.cpp`）。
- [Library Checker: Consecutive Terms of Linear Recurrent Sequence](https://judge.yosupo.jp/problem/consecutive_terms_of_linear_recurrent_sequence): `LinearRecurrence<modint998244353>` に `a`、`c` を移動して渡し、`terms(k, m)` を出力します（`consecutive_terms_of_linear_recurrent_sequence.test.cpp`）。
- [Library Checker: Find Linear Recurrence](https://judge.yosupo.jp/problem/find_linear_recurrence): `berlekamp_massey` の長さと係数を出力します。係数が空のときは、長さ 0 の次に空行を出力します（`find_linear_recurrence.test.cpp`）。
- [AtCoder ABC293 E](https://atcoder.jp/contests/abc293/tasks/abc293_e): 実行時に法 $M$ を決める `atcoder::modint` で `LinearRecurrence<atcoder::modint> powers({1}, {a})` を作り、`prefix_sum(x)` で $\sum_{i<x}A^i\bmod M$ を求めます（`abc293_e.test.cpp`）。

`tests/regression/linear_recurrence.cpp` は、直接展開した列と `nth`、`prefix_sum`、`sum`、`coefficients`、`terms` を比較します。次数は 0 から 12 までのすべてと、31 から 1025 までの代表的な値です。法 $10^9+7$ では、次数 2049 の大きな積も確かめます。型は `modint998244353` などです。次の場合も含みます。

- 法 1、8、$10^9+6$、$2\times10^9$ の動的な modint。
- `std::uint64_t`（$2^{64}$ を法とする）。
- `==`、除算、`+=` を持たない環。
- 添字が $2^{64}-1$ に達する周期列。
- 長さ 8 以下の GF(2) の全ての列での `berlekamp_massey` の最小性。
- $2d$ 項からの予測。

`tests/modint_integration.cpp` は、自前の `ModInt998244353`（次数 384）と、法 $10^9$ の `ModInt`（次数 780）で、`nth`、`terms`、`coefficients` を直接展開した列と比較します。
