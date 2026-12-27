---
title: FenwickTree
documentation_of: //DataStructure/FenwickTree.hpp
---

## 概要

Fenwick Tree（BIT）です。要素の加算と、区間和の取得を $O(\log N)$ で行います。このヘッダーには 2 つのクラスがあります。

| クラス | できること | 選ぶ場面 |
| --- | --- | --- |
| `FenwickTree<T>` | 一点加算、一点代入、接頭辞和・区間和、累積和の二分探索（非負列のみ） | 一点更新と区間和。個数を数えて $k$ 番目を探す |
| `RangeAddFenwick<T>` | 区間加算、一点取得、一点代入、接頭辞和・区間和 | 区間に加算して区間和を求める |

和以外の演算（最大値など）や、区間代入・区間への他の作用が必要なら [Segtree](https://mkr33m.github.io/mkreem_library/DataStructure/Segtree.hpp.html) や [LazySegtree](https://mkr33m.github.io/mkreem_library/DataStructure/LazySegtree.hpp.html) を使います。更新のない列の区間和は [PrefixSum](https://mkr33m.github.io/mkreem_library/DataStructure/PrefixSum.hpp.html)、加算をすべて済ませてから各位置の値を知るだけなら [Imos](https://mkr33m.github.io/mkreem_library/DataStructure/Imos.hpp.html) で足ります。C++17 以降で使えます。

## 目的別の選び方

| やりたいこと | 使うもの |
| --- | --- |
| 更新がなく、区間和だけを多数求める | [PrefixSum](https://mkr33m.github.io/mkreem_library/DataStructure/PrefixSum.hpp.html)（$O(1)$） |
| 区間加算をすべて行ってから、各位置の値をまとめて知る | [Imos](https://mkr33m.github.io/mkreem_library/DataStructure/Imos.hpp.html)（加算は $O(1)$） |
| 一点加算・一点代入と、区間和が混ざる | `FenwickTree` |
| 個数を数えて $k$ 番目を探す（非負列の二分探索） | `FenwickTree` の `lower_bound` / `upper_bound` |
| 区間加算と、一点の値・区間和が混ざる | `RangeAddFenwick` |
| 長さ $N$ の円環を、何周も含む区間で加算・合計する | `RangeAddFenwick` の `add_periodic` / `sum_periodic` |
| 和以外の演算（最大値など）と一点更新 | [Segtree](https://mkr33m.github.io/mkreem_library/DataStructure/Segtree.hpp.html) |
| 区間加算と、区間の最大・最小が混ざる | [LazySegtree](https://mkr33m.github.io/mkreem_library/DataStructure/LazySegtree.hpp.html) |
| 区間への可換な作用と、一点の取得が混ざる（和以外も） | [DualSegtree](https://mkr33m.github.io/mkreem_library/DataStructure/DualSegtree.hpp.html) |
| 二次元の盤面で矩形加算・矩形和 | [RectangleAddSum2D](https://mkr33m.github.io/mkreem_library/DataStructure/RectangleAddSum2D.hpp.html) |

添字は $0$ 以上の `int` です。負の座標や大きな座標は、平行移動か座標圧縮で $0\ldots N-1$ に直してから使います。円環状に何周もするなら、直す必要はなく `add_periodic` に直接渡せます。

## 使用例

```cpp
#include <vector>
#include "DataStructure/FenwickTree.hpp"

int main() {
    FenwickTree<long long> bit(std::vector<long long>{3, 1, 4, 1, 5});
    long long s1 = bit.sum(1, 4);      // 6（1 + 4 + 1）
    bit.add(2, 10);                    // {3, 1, 14, 1, 5}
    long long s2 = bit.sum(0, 3);      // 18
    long long s3 = bit.sum(3);         // 18（[0, 3) の和）
    long long g = bit.get(2);          // 14
    bit.set(0, 7);                     // {7, 1, 14, 1, 5}
    long long all = bit.all_sum();     // 28

    // 非負の列なら累積和 7, 8, 22, 23, 28 に対する二分探索ができる
    int lb = bit.lower_bound(8);       // 1（sum(2) = 8 >= 8 となる最小の i）
    int ub = bit.upper_bound(8);       // 2（sum(3) = 22 > 8 となる最小の i）
    int none = bit.lower_bound(100);   // 5（なければ N）

    // 区間加算
    RangeAddFenwick<long long> range(5);   // {0, 0, 0, 0, 0}
    range.add(1, 4, 2);                    // {0, 2, 2, 2, 0}
    range.add(3, 5, 1);                    // {0, 2, 2, 3, 1}
    long long r1 = range.sum(0, 5);        // 8
    long long r2 = range.get(3);           // 3

    (void)s1; (void)s2; (void)s3; (void)g; (void)all; (void)lb; (void)ub; (void)none;
    (void)r1; (void)r2;
}
```

初期値の `std::vector<T>` からの構築は $O(N)$ で、型 `T` は引数から推論できます（`FenwickTree bit(a);`）。長さだけを渡す `FenwickTree<long long> bit(n);` では `T` を明示します。

### 円環・複数周・空区間の例

`RangeAddFenwick` の `add_periodic(l, r, x)` と `sum_periodic(l, r)` は、長さ $N$ の列を円環とみなして、位置 $i\in[l,r)$ が要素 $i \bmod N$ を指すと読みます。`l`、`r` は `long long` で、負でも $N$ より大きくても、何周してもかまいません。

```cpp
#include <iostream>
#include "DataStructure/FenwickTree.hpp"

int main() {
    RangeAddFenwick<long long> bit(5);   // {0, 0, 0, 0, 0}
    bit.add_periodic(3, 14, 1);          // 位置 3..13 は 3,4,0,1,2,3,4,0,1,2,3 → {2, 2, 2, 3, 2}
    bit.add_periodic(-2, 0, 10);         // 位置 -2, -1 は 3, 4 → {2, 2, 2, 13, 12}
    bit.add_periodic(7, 7, 100);         // 空区間。何もしない

    std::cout << bit.all_sum() << '\n';             // 31
    std::cout << bit.sum_periodic(-3, 9) << '\n';   // 77（位置 -3..8 の 12 個。2 周と 2 個）
    std::cout << bit.sum_periodic(4, 4) << '\n';    // 0（空区間）
}
```

`FenwickTree` に周期の操作はありません。固定の列の周期的な区間和は [PrefixSum](https://mkr33m.github.io/mkreem_library/DataStructure/PrefixSum.hpp.html) の `sum_periodic` を使います。

## 操作早見表

添字は $0$ 始まり、区間は半開 $[l,r)$ です。$N$ は長さです。

### FenwickTree

| 操作 | 仕様 | 時間 |
| --- | --- | --- |
| `FenwickTree(n)` | 長さ `n`、すべて $0$ の列を作ります。既定は `n = 0`。 | $O(N)$ |
| `FenwickTree(a)` | `std::vector<T>` `a` の内容で初期化します。 | $O(N)$ |
| `size()` / `empty()` | 長さ、長さが $0$ かを返します。 | $O(1)$ |
| `add(i, x)` | `a[i] += x`。 | $O(\log N)$ |
| `set(i, x)` | `a[i] = x`。 | $O(\log N)$ |
| `get(i)` | `a[i]` を返します。 | $O(\log N)$ |
| `sum(r)` | $[0,r)$ の和を返します。$0\le r\le N$。 | $O(\log N)$ |
| `sum(l, r)` | $[l,r)$ の和を返します。空区間は $0$。 | $O(\log N)$ |
| `all_sum()` | `sum(N)` を返します。 | $O(\log N)$ |
| `lower_bound(x)` | **非負列のみ**。`sum(i + 1) >= x` となる最小の `i`。なければ $N$。 | $O(\log N)$ |
| `upper_bound(x)` | **非負列のみ**。`sum(i + 1) > x` となる最小の `i`。なければ $N$。 | $O(\log N)$ |
| `to_vector()` | 現在の列を `std::vector<T>` で返します。 | $O(N)$ |

### RangeAddFenwick

| 操作 | 仕様 | 時間 |
| --- | --- | --- |
| `RangeAddFenwick(n)` | 長さ `n`、すべて $0$ の列を作ります。既定は `n = 0`。 | $O(N)$ |
| `RangeAddFenwick(a)` | `std::vector<T>` `a` の内容で初期化します。 | $O(N)$ |
| `size()` / `empty()` | 長さ、長さが $0$ かを返します。 | $O(1)$ |
| `add(l, r, x)` | $[l,r)$ のすべての要素に `x` を加えます。`l == r` なら何もしません。 | $O(\log N)$ |
| `add(i, x)` | `a[i] += x`。 | $O(\log N)$ |
| `add_periodic(l, r, x)` | 長さ $N$ の円環とみなし、位置 $i\in[l,r)$ ごとに要素 $i \bmod N$（負でも $0\le\cdot<N$）へ `x` を加えます。`l`、`r` は `long long`。$l\le r$、空区間は何もしません。 | $O(\log N)$ |
| `set(i, x)` | `a[i] = x`。 | $O(\log N)$ |
| `get(i)` | `a[i]` を返します。 | $O(\log N)$ |
| `sum(r)` / `sum(l, r)` | $[0,r)$、$[l,r)$ の和を返します。 | $O(\log N)$ |
| `sum_periodic(l, r)` | 位置 $i\in[l,r)$ の要素 $i \bmod N$ の総和を返します。`l`、`r` は `long long`。$l\le r$、空区間は $0$。 | $O(\log N)$ |
| `all_sum()` | `sum(N)` を返します。 | $O(\log N)$ |

`RangeAddFenwick` に二分探索と `to_vector` はありません。`add_periodic` と `sum_periodic` は、区間が空でなければ $N>0$ が必要です。区間の長さが何周分でも、呼び出し 1 回の変更・取得は高々 2 区間と全周分で、$O(\log N)$ です。

## 仕様と注意

- 範囲外の添字、`l > r`、負の長さは `assert` で検出します。長さは `int` の範囲に収まる必要があります。
- **二分探索の前提**: `lower_bound` / `upper_bound` は、すべての要素が $0$ 以上で、全接頭辞和が `T` に収まることを前提にします。負の値があると結果は不定です。`x` が $0$ 以下なら `lower_bound(x)` は $0$ を返します。modint のような剰余環の型での大小の探索は対象外です。
- **$k$ 番目の探索**: 各値の個数を数える BIT で、小さい方から $k$ 番目（$1$ 始まり）の値の添字は `lower_bound(k)`、$0$ 始まりなら `upper_bound(k)` です。個数の総和が $k$ 未満（$0$ 始まりでは総数 $\le k$）なら失敗し、$N$ が返ります。
- **オーバーフロー**: 整数型の `T` は内部で符号なし整数として加減算するので、途中であふれても結果は法 $2^{\text{ビット数}}$ で保たれます。最終的な値が `T` に収まるなら、途中の桁あふれは影響しません（`RangeAddFenwick<long long>` に `LLONG_MIN` と `LLONG_MAX` を入れても `all_sum()` は $-1$ になります）。整数以外の `T`（`double` やモジュラー整数など）は `T` のまま計算します。`FenwickTree` は `+=`、`-=`、零の値の初期化が必要です。`set` は二項 `-`、二分探索は `+` と `<` も使います。`RangeAddFenwick` はさらに乗算、二項 `-`、符号なし整数からの変換が必要です。`double` では二分探索の結果に丸め誤差が響きます。
- **型の表現範囲**: 最終的な値や和が `T` に収まらない場合の結果は保証しません。個数を数える BIT でも、総和が `int` を超えるなら `long long` を使います。`add_periodic` の周回数との積、`sum_periodic` の `sum(a, b)` と周回数の積も、整数型では同じく法 $2^{\text{ビット数}}$ で計算するので、最終的な値が `T` に収まれば正しい値になります（`RangeAddFenwick<long long>(1)` に `add_periodic(LLONG_MIN, -1, 1)` を行うと、`get(0)` は `LLONG_MAX` です）。
- **周期の範囲**: `add_periodic` と `sum_periodic` の区間の長さ `r - l` は `long long` に収まらなくてもかまいません（`LLONG_MIN` から `LLONG_MAX` など）。空でない区間で $N=0$ の場合は `assert` で検出します。
- **メモリ配置**: 整数型の `FenwickTree` は内部で 1024 要素ごとに 1 要素の余白を挟みます（2 の冪の倍数への集中アクセスを分散するためです）。使用量は約 $N(1+1/1024)$ 要素分で、API と計算量は変わりません。
- **区間和の走査**: `sum(l, r)` は `sum(r) - sum(l)` ではなく、右端側を加算、左端側を減算しながら両端の共通祖先まで順に辿ります。計算量は従来通り $O(\log N)$ です。整数の範囲内など厳密な算術では結果は同じです。浮動小数点では、共通項を含めた 2 つの接頭辞和の差とは丸めの結果が異なることがあります（`tests/array_tools.cpp` の `decimals.sum` は、巨大な共通項 `1e20` を含む列で `sum(1025, 1027) == 2.0` を確認しています）。
- `RangeAddFenwick` は差分とその重み付き和の 2 本の BIT を持つので、空間は `FenwickTree` の約 $2$ 倍、定数倍もやや重くなります。
- 一点更新と一点取得だけなら `FenwickTree` の `add` / `get` で足ります。区間加算が不要なら `RangeAddFenwick` は使わないでください。

## Verify

- Library Checker Point Add Range Sum: `FenwickTree`、入出力は [FastIO](https://mkr33m.github.io/mkreem_library/Others/FastIO.hpp.html)（`tests/verify/array_tools/point_add_range_sum.test.cpp`）
- ABC340 E「Mancala 2」: `RangeAddFenwick` の区間加算と一点取得。球を円環状に配るので、`get`、`set` と `add_periodic(b + 1, b + 1 + x, 1)` を使います（`tests/verify/array_tools/abc340_e.test.cpp`）
- 回帰テスト: `tests/array_tools.cpp`（素朴な配列との比較、`lower_bound` / `upper_bound`、`LLONG_MIN` / `LLONG_MAX` の境界）
- 回帰テスト: `tests/contest_array.cpp`（`RangeAddFenwick` の `add_periodic`・`sum_periodic` を、負の座標を含む多数の区間で素朴な配列と比較。`add_periodic(LLONG_MIN, -1, 1)` の境界）
