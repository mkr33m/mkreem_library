---
title: SlopeTrick
documentation_of: //DataStructure/SlopeTrick.hpp
---

## 概要

整数 $x$ を変数とする凸な区分線形関数 $f(x)$ を、折れ点の多重集合で持つ Slope Trick です。「ある範囲での最小をとる」「$\lvert x-a\rvert$ を足す」を繰り返す DP を、関数ごと更新して解きます。たとえば $dp_0(x)=0$、$dp_i(x)=\lvert x-a_i\rvert+\min_{\lvert x-y\rvert\le d_i}dp_{i-1}(y)$ は、`shift(-d, d)` と `add_abs(a)` の繰り返しです。

`#include "DataStructure/SlopeTrick.hpp"` で使えます（C++17 以上）。テンプレート引数は `SlopeTrick<T = long long, Sum = T>` で、`T` が座標、`Sum` が関数の値の型です。

関数は、左の折れ点の多重集合 $L$、右の折れ点の多重集合 $R$（$\max L\le\min R$）、最小値 $m$ で持ちます。

$$f(x)=m+\sum_{l\in L}\max(l-x,0)+\sum_{r\in R}\max(x-r,0)$$

$m$ は `min_value()`、最小点の全体は閉区間 $[\max L,\min R]$ で、`argmin()` が返します。$L$ が空なら最小点は左に、$R$ が空なら右に無限に続きます。`size()` は $\lvert L\rvert+\lvert R\rvert$ で、重複も数えます。定数関数では 0 です。

### 使い分け

| やりたいこと | 使うもの |
| --- | --- |
| $\lvert x-a\rvert$ を足す | `add_abs(a)` |
| $\max(a-x,0)$ を足す（$x<a$ のときだけ $a-x$ の罰則） | `add_a_minus_x(a)` |
| $\max(x-a,0)$ を足す（$x>a$ のときだけ $x-a$ の罰則） | `add_x_minus_a(a)` |
| 定数を足す | `add_all(c)` |
| 直前の値 $y$ との差 $x-y$ が $l$ 以上 $r$ 以下（窓の最小をとる） | `shift(l, r)`。$l=r=d$ なら `shift(d)` |
| 直前の値以上に限る（広義単調増加）、つまり $\min_{y\le x}$ | `prefix_min()` |
| 直前の値以下に限る（広義単調減少）、つまり $\min_{y\ge x}$ | `suffix_min()` |
| 2 つの関数を点ごとに足す | `merge(g)` |
| 最小値、最小点の区間、ある点での値 | `min_value()`、`argmin()`、`eval(x)` |

- 重み $w$ の折れ点は、同じ折れ点を $w$ 個入れるものとして、`add_*` を $w$ 回呼びます。
- 折れ点を 1 個ずつ取り除く操作はありません。要素の追加と削除をしながら $\sum_i\lvert x_i-c\rvert$ の最小値だけを求めるなら、[TopkSumStructure](https://mkr33m.github.io/mkreem_library/DataStructure/TopkSumStructure.hpp.html) の `MedianSum` を使えます。
- 直線 $y=ax+b$ の最小値が必要な DP には、[ConvexHullTrick](https://mkr33m.github.io/mkreem_library/DataStructure/ConvexHullTrick.hpp.html) や [LiChaoTree](https://mkr33m.github.io/mkreem_library/DataStructure/LiChaoTree.hpp.html) を使います。

## 使用例

$dp_0(x)=0$、$dp_i(x)=\lvert x-a_i\rvert+\min_{\lvert x-y\rvert\le d_i}dp_{i-1}(y)$（$i=1,2,3$）を、$a=(1,5,2)$、$d=(0,1,1)$ で解きます。配列は 0 始まりなので、ループの `i` 回目が $dp_{i+1}$ です。

```cpp
#include <cassert>
#include <iostream>
#include <vector>
#include "DataStructure/SlopeTrick.hpp"

int main() {
    const std::vector<long long> a = {1, 5, 2};
    const std::vector<long long> d = {0, 1, 1};
    const int n = int(a.size());
    SlopeTrick<> f;                        // dp_0(x) = 0
    f.reserve(n);
    for (int i = 0; i < n; ++i) {
        f.shift(-d[i], d[i]);              // dp_i から min_{|x-y|<=d[i]} dp_i(y) をとる
        f.add_abs(a[i]);                   // + |x-a[i]| で dp_{i+1} になる
        const auto [lo, hi] = f.argmin();  // 最小点は閉区間 [lo, hi]
        std::cout << f.min_value() << ' ' << *lo << ' ' << *hi << '\n';
    }
    assert(f.min_value() == 3);
    assert(f.argmin().first == 2 && f.argmin().second == 2);
    assert(f.size() == 6);                 // 左の折れ点 -1, 1, 2 と右の折れ点 2, 6, 6
    assert(f.eval(0) == 6 && f.eval(4) == 5);
}
```

出力は次のとおりです。各行は、$dp_1$、$dp_2$、$dp_3$ の最小値と、最小点の区間の両端です。`add_abs` の後は両側に折れ点があるので、`argmin()` の 2 つの値を `*` で取り出せます。

```text
0 1 1
3 2 5
3 2 2
```

- $dp_1(x)=\lvert x-1\rvert$ は、$x=1$ だけで最小値 0 をとります。
- $dp_2(x)=\lvert x-5\rvert+\max(\lvert x-1\rvert-1,0)$ は、$2\le x\le5$ で最小値 3 をとります。
- $dp_3$ は $x=2$ だけで最小値 3 をとります。`eval(0)` は $dp_3(0)=2+\min(dp_2(-1),dp_2(0),dp_2(1))=2+4=6$、`eval(4)` は $dp_3(4)=2+\min(dp_2(3),dp_2(4),dp_2(5))=2+3=5$ です。

## API 早見表

$n$ は操作時点の `size()` です。

| 操作 | 内容 | 計算量 |
| --- | --- | --- |
| `SlopeTrick<T, Sum> f;` | 零関数 $f(x)=0$ を作る | $O(1)$ |
| `size()` | 左右の折れ点の総数（重複込み）。定数関数では 0 | $O(1)$ |
| `reserve(q)` | 左右それぞれ、ヒープ用とスタック用の各バッファに $q$ 個分の容量を確保する。`size()` は変わらない | $O(q)$ |
| `clear()` | 零関数に戻す。確保済みの容量は保つ | 償却 $O(1)$ |
| `min_value()` | 最小値（`Sum`） | $O(1)$ |
| `argmin()` | 最小点の閉区間 $[lo,hi]$ を `std::pair<std::optional<T>, std::optional<T>>` で返す。左が無限なら `first`、右が無限なら `second` が `std::nullopt` | $O(1)$ |
| `eval(x)` | $f(x)$（`Sum`）。$f$ は変えない | 最悪 $O(n)$ |
| `add_all(c)` | $f(x)\leftarrow f(x)+c$ | $O(1)$ |
| `add_abs(a)` | $f(x)\leftarrow f(x)+\lvert x-a\rvert$ | 償却 $O(\log(n+2))$ |
| `add_a_minus_x(a)` | $f(x)\leftarrow f(x)+\max(a-x,0)$ | 償却 $O(\log(n+2))$ |
| `add_x_minus_a(a)` | $f(x)\leftarrow f(x)+\max(x-a,0)$ | 償却 $O(\log(n+2))$ |
| `prefix_min()` | $f(x)\leftarrow\min_{y\le x}f(y)$。右の折れ点を捨てる | 償却 $O(1)$ |
| `suffix_min()` | $f(x)\leftarrow\min_{y\ge x}f(y)$。左の折れ点を捨てる | 償却 $O(1)$ |
| `shift(l, r)` | $f(x)\leftarrow\min_{x-r\le y\le x-l}f(y)$。$l\le r$ | $O(1)$ |
| `shift(d)` | $f(x)\leftarrow f(x-d)$ | $O(1)$ |
| `merge(g)` | $f\leftarrow f+g$（点ごとの和）。別の `g` は零関数に戻る。自己なら $2f$ | 下の「`merge`」 |

- `argmin()` の `first` は最小点の下端、`second` は上端です。最小点が 1 点なら両者は等しくなります。零関数や定数関数では両方が `std::nullopt` で、`add_x_minus_a(a)` だけを足した関数なら `{std::nullopt, a}` です。
- `shift(l, r)` は、新しい $x$ と直前の値 $y$ の差 $x-y$ が $[l,r]$ に入る範囲での最小です。DP の窓が $\lvert x-y\rvert\le d$ なら `shift(-d, d)`、$d\ge0$ です。
- `merge` の引数は非 const の左辺値で、`T`、`Sum` が同じ `SlopeTrick` に限ります。

## 制約・計算量・注意点

### 型

- 座標（`add_abs`、`add_a_minus_x`、`add_x_minus_a` の引数、`argmin()` の値）、`shift` の引数、各側に溜まる遅延量、内部に格納する相対座標（座標から遅延量を引いた値）は、`T` の範囲に収めます。相対座標は座標が非負でも負になりえるので、`T` は符号付き整数を推奨します。遅延量は、その側に折れ点がある間の `shift` の `l` の総和（左）と `r` の総和（右）です。`shift(-d, d)` を繰り返すと $\sum d$ まで大きくなるので、座標が `int` に収まっても、累積で溢れるなら `T = long long` にします。
- 値（`min_value()`、`add_all` の引数）、値の差（`a - r`、`eval` の $x-a$）、座標変換（`T` から `Sum` への変換）、`merge` 中の各評価、途中和は、`Sum` の範囲に収めます。
- `Sum` だけを広げる例は `SlopeTrick<long long, __int128>` です。座標が `long long` の全範囲を取りうると、2 点の差は $2^{64}-1$ まで大きくなり、`long long` に収まりません。`Sum = __int128` なら、この差も `min_value()` と `eval` も正しく計算できます（`tests/slope_trick.cpp` が `LLONG_MIN` と `LLONG_MAX` で確認）。座標、`shift` の量、遅延量、相対座標は `T` のままで、広がりません。`__int128` は `std::cout` に直接出力できないので、出力するときは変換します。
- `T`、`Sum` は `int`、`long long`、`__int128` などの通常の算術型を想定します。`T{}` が 0 で、`<`、`>`、`<=`（`shift` の `assert`）、`+`、`-`、`+=`、`T` から `Sum` への変換を使います。浮動小数点数では、相対座標を作る減算で丸めが入るので、折れ点の座標が与えた値と一致しないことがあります。

### 計算量

- 表の「償却」は、零関数から始めた操作列全体でならした値です。配列の再確保で、1 回の操作が表より遅くなることがあります。追加する折れ点の個数が分かっているなら、`reserve(q)` で再確保を減らせます。各バッファに $q$ 個分の容量を確保しますが、消費済みの先頭も一時的に保持するので、再確保を常に避けられるとは限りません。1 回の `add_*` で片側に増える折れ点は高々 1 個です。保持される容量は、現在の `size()` だけでなく、過去の最大の折れ点数や予約した数に依存します。
- `prefix_min`、`suffix_min`、`clear` は配列を空にします。一般の型では、時間は削除する折れ点の数に比例しますが、通常の整数型では破棄処理が不要です。折れ点は挿入のときに先払いできるので、償却 $O(1)$ です。
- `eval(x)` は、$x$ が最小点の区間の内側なら $O(1)$ です。外側では、$x$ のある側の折れ点をすべて調べるので、最悪 $O(n)$ です。DP のループで毎回呼ぶと $O(n^2)$ になります。

### `merge`

`merge(g)` は、折れ点の少ない方を `g` 側にしてから足します（入れ替えは $O(1)$）。多い方の折れ点数を $n$、少ない方を $m$（$n\ge m$）とします。

- 小さい側が小さい場合（$m<128$、または $m<\lfloor n/4\rfloor$）は、小さい側の折れ点を 1 個ずつ `add_a_minus_x`、`add_x_minus_a` で挿入します。償却 $O(m\log(n+m+2)+1)$ です。
- 同程度の大きさの場合（$m\ge128$ かつ $m\ge\lfloor n/4\rfloor$）は、全折れ点を `std::nth_element` で左右に分け、ヒープを作り直します。平均 $O(n+m)$ で、一時領域も $O(n+m)$ です。
- `merge` の後の `g` は、確保した領域も含めて零関数に戻ります。`*this` の領域は、入れ替えが起きると元の `g` のものになるので、`reserve` で確保した量は保証されません。
- `f.merge(f)` は、`f` のコピーを作ってから足します。コピーのために $O(n)$ の時間と領域が余分にかかります。

### 注意点

- `shift(l, r)` の $l\le r$ は `assert` で検査します。`-DNDEBUG` を付けると検査されません。
- 各 `add_*` の前提を検査する処理はありません。座標や値が `T`、`Sum` の範囲を超えると、符号付き整数ではオーバーフローで未定義動作です。
- 折れ点には重みがありません。重みつきの追加は、回数分の呼び出しになります。

## アルゴリズム

$L$ の最大 $\max L$ と $R$ の最小 $\min R$ が、最小点の区間の端です。`shift` は片側の折れ点をまとめてずらすので、各側に遅延量を持ち、格納する値は「座標 − 遅延量」にします。

各側は、最優先の折れ点（重複なら、そのうちの 1 個）を端点として 1 個だけ別に持ちます。端点も遅延量を除いた値で、`argmin()` と端点の参照は、これを読むだけです。スタックやヒープとは比べません。残りの折れ点は、次の 2 つで持ちます。

- 単調スタック: 新しい最優先の折れ点を追加するときに、旧端点があればそれを積みます。端点を取り除いて別の折れ点に替える場合は積みません。末尾ほど優先順が高い単調な列になります。
- 優先順の配列、または 4 分ヒープ: 配列が優先順を保つ間は、先頭の位置を進めるだけで取り出し、ときどき詰め直します。順序が崩れたら、整列済みの列をそのまま 4 分ヒープとして使います。

端点を取り除いて新しい値を加えるときは、旧端点は捨て、新しい値、スタック末尾、ヒープ先頭のうち最優先のものが次の端点になります。

### 追加

$\max(a-x,0)$ を足すときは、$r=\min R$ と比べます。

- $a\le r$ なら、$a$ を $L$ に入れるだけです。$x=r$ で $\max(a-x,0)=0$ なので、最小値は変わりません。$R$ が空なら $r$ は使わず、$a$ 以上の十分大きな点を最小点にとれば同じです。
- $a>r$ なら、$x=r$ より右では $f$ の傾きが 1 以上、左では 0 以下です。$\max(a-x,0)$ の傾き $-1$ を足しても $x=r$ は最小点の一つのままで、最小値は $a-r$ 増えます。$r$ は $R$ から $L$ へ移り、代わりに $a$ が $R$ に入ります。

$\max(x-a,0)$ は左右を入れ替えて同じです。`add_abs(a)` は $\max(a-x,0)$ と $\max(x-a,0)$ の両方を足します。$a$ が最小点の区間の内側なら、$L$ と $R$ に 1 個ずつ入れるだけで、旧端点をスタックに積み、$a$ を新しい端点にします。ヒープを使わず償却 $O(1)$ です。外側なら、最小値は $a$ から最小点の区間までの距離だけ増え、境界の折れ点が反対側へ 1 個移ります。$a$ が越えた側から旧端点を 1 個除き、その側に $a$ を 2 個追加します。その側の次の端点は、残った折れ点と $a$ のうち最優先のもので、$a$ になるとは限りません。たとえば左に $2,5$ があり $a=1$ なら、次の左端点は $2$ です。$a$ の 2 個分は、1 回の端点の取り除きにまとめて処理します。反対側では、移った旧端点が新しい端点になり、その側に旧端点があればスタックに積みます。

### shift、prefix_min、suffix_min

`shift(l, r)` は窓の最小です。最小点の区間 $[\max L,\min R]$ は $[\max L+l,\min R+r]$ になり、$L$ の折れ点は $l$、$R$ の折れ点は $r$ だけずれます。左右の遅延量に $l$、$r$ を足すだけで済み、最小値は変わりません。`prefix_min` は増加する側の $R$ を、`suffix_min` は減少する側の $L$ を捨てます。最小値は変わりません。

### merge

小さい側の挿入は、$g$ の最小値 $m_g$ を足し、$g$ の左の折れ点を $\max(l-x,0)$、右の折れ点を $\max(x-r,0)$ として 1 個ずつ足すだけです。

同程度の大きさのときは、一括で作り直します。折れ点は、左右の別を問わず、通過するたびに傾きが 1 ずつ増えます。$f$ と $g$ の左の折れ点の総数を $k$ とすると、和の傾きは左端で $-k$ です。重複込みで小さい方から $k$ 番目と $(k+1)$ 番目の折れ点の間が、最小点の閉区間です（2 つが等しければ 1 点）。そこで、全折れ点（重複込み）のうち小さい方から $k$ 個を $L$、残りを $R$ とします。完全に整列する必要はなく、$k$ 番目で分ける `std::nth_element` で足ります。最小値は、小さい方から $(k+1)$ 番目の折れ点 $x$ が最小点の一つなので、$f(x)+g(x)$ を `eval` で求めます。$f$、$g$ とも左が空（または右が空）のときは、$x\to-\infty$（$x\to+\infty$）で両方が同時に最小値をとるので、最小値は単に足します。

## Verify

AtCoder の問題は公開サンプルで確認しています。提出が AC になることを確認したものではありません。

- [ABC127 F](https://atcoder.jp/contests/abc127/tasks/abc127_f): `add_abs` と `add_all` で $\sum_i\lvert x-a_i\rvert+\sum_i b_i$ を作り、`argmin().first` と `min_value()` を出力（`tests/verify/slope_trick/abc127_f.test.cpp`）
- [ABC217 H](https://atcoder.jp/contests/abc217/tasks/abc217_h): `shift(prev - t, t - prev)` と、`add_a_minus_x`、`add_x_minus_a`。初期位置を 0 に固定する条件は、`add_abs(0)` を $n$ 回呼んだ罰則で表す（`tests/verify/slope_trick/abc217_h.test.cpp`）
- [ARC070 E](https://atcoder.jp/contests/arc070/tasks/arc070_c): 幅を $w_i=r_i-l_i$ として、隣り合う左端の差が $[-w_i,w_{i-1}]$ に入る非対称な窓を `shift(l - r, prev_width)`、費用を `add_abs(l)` で表す（`tests/verify/slope_trick/arc070_e.test.cpp`）
- [Library Checker Min Plus Convolution (Convex, Convex)](https://judge.yosupo.jp/problem/min_plus_convolution_convex_convex): 列ごとに別の `f`、`g` を用意し、隣り合う差を `add_x_minus_a` で入れる。$k=1,\dots,n+m-2$ について、`argmin().second`（右端点）の小さい方（`nullopt` は大きい値として扱う）に、十分大きい $u$ で `add_a_minus_x(u)` と `suffix_min()` を行い、最小の差を $u$ に置き換える。出力は、初項の和を加えた $a_0+b_0+ku-\min f-\min g$。各列ごとに優先順を保てるので、全体で償却線形（`tests/verify/slope_trick/min_plus_convolution_convex_convex.test.cpp`）

回帰テストの `tests/slope_trick.cpp` は、乱数で作った操作列（`add_*`、`shift`、`prefix_min`、`suffix_min`、`merge`、`clear`）を、範囲を区切った値の表を直接更新する愚直な計算と比べます。`min_value`、`size`、`argmin`、範囲内のすべての `eval` を照合します。`shift` と `add_abs` による有界の DP、折れ点が数百個ある 2 つの関数の `merge`（一括で作り直す経路）と自己 `merge`、`SlopeTrick<long long, __int128>` の `LLONG_MIN`、`LLONG_MAX` の場合も確認します。
