---
title: Imos
documentation_of: //DataStructure/Imos.hpp
---

## 概要

一次元のいもす法です。「区間への加算を多数行い、そのあとで各位置の値を知りたい」場合に使います。`add` は差分に記録するだけで $O(1)$、全位置の値は `build()` で $O(N)$ でまとめて復元します。区間に等差数列を足す `add_arithmetic`、盤面の外へはみ出す区間を切り詰める `add_clipped`、長い区間を円環として何周も足す `add_periodic` もあります。C++17 以降で使えます。

加算と値の照会が交互に混ざるなら、[FenwickTree](https://mkr33m.github.io/mkreem_library/DataStructure/FenwickTree.hpp.html) の `RangeAddFenwick` を使います。値が固定の列の区間和は [PrefixSum](https://mkr33m.github.io/mkreem_library/DataStructure/PrefixSum.hpp.html)、二次元の盤面は [Imos2D](https://mkr33m.github.io/mkreem_library/DataStructure/Imos2D.hpp.html) です。

## 目的別の選び方

| やりたいこと | 使うもの |
| --- | --- |
| 加算を全部行ってから、各位置の値をまとめて知る | `Imos` |
| 加算と、一点の値・区間和の照会が交互に混ざる | [RangeAddFenwick](https://mkr33m.github.io/mkreem_library/DataStructure/FenwickTree.hpp.html)（$O(\log N)$） |
| 区間加算と、区間の最小・最大などの照会が混ざる | [LazySegtree](https://mkr33m.github.io/mkreem_library/DataStructure/LazySegtree.hpp.html) |
| 区間への可換な作用と、一点の取得が混ざる | [DualSegtree](https://mkr33m.github.io/mkreem_library/DataStructure/DualSegtree.hpp.html) |
| 更新がなく、区間和だけを多数求める | [PrefixSum](https://mkr33m.github.io/mkreem_library/DataStructure/PrefixSum.hpp.html) |
| 区間に等差数列を足してから、各位置の値を知る | `Imos` の `add_arithmetic` |
| 座標が負、または盤面より大きい区間を切り詰める | `add_clipped` |
| 長さ $N$ の円環を、何周も含む区間で加算する | `add_periodic` |
| 二次元の盤面 | [Imos2D](https://mkr33m.github.io/mkreem_library/DataStructure/Imos2D.hpp.html) |

## 使用例

長さ 6 の列に、通常の加算、盤面外を切り詰める加算、等差数列、円環の加算を順に行います。区間はすべて $0$ 始まりの半開区間 $[l,r)$ です。

```cpp
#include <algorithm>
#include <iostream>
#include <vector>

#include "DataStructure/Imos.hpp"

int main() {
    Imos<int> imos(6);                   // {0, 0, 0, 0, 0, 0}
    imos.add(1, 4, 2);                   // [1,4) に +2    → {0, 2, 2, 2, 0, 0}
    imos.add_clipped(-3, 2, 1);          // [0,2) に切り詰めて +1 → {1, 3, 2, 2, 0, 0}
    imos.add_clipped(5, 100, 5);         // [5,6) に切り詰めて +5 → {1, 3, 2, 2, 0, 5}
    imos.add_arithmetic(2, 5, 10, 3);    // 位置 2, 3, 4 に 10, 13, 16 → {1, 3, 12, 15, 16, 5}
    imos.add_periodic(4, 9, 1);          // 位置 4, 5, 0, 1, 2 に +1（6 を法とする）

    const std::vector<int> a = imos.build();
    for (int x : a) std::cout << x << ' ';
    std::cout << '\n';                   // 2 4 13 15 17 6

    // 競技プログラミングでよくある閉区間 [a, b] の加算は add(a, b + 1, x)
    Imos<int> days(10);
    days.add(3, 7 + 1, 1);               // 3 日目から 7 日目まで
    days.add(5, 9 + 1, 1);               // 5 日目から 9 日目まで
    const std::vector<int> c = days.build();
    int best = 0;
    for (int x : c) best = std::max(best, x);
    std::cout << best << '\n';           // 2（5〜7 日目が重なる）
}
```

実際の問題での使い方は、`tests/verify/contest_array/abc014_c.test.cpp`（ABC014 C。閉区間 $[a,b]$ を `add(a, b + 1, 1)` で足し、`build()` の最大値を求める）にあります。

## API 早見表

$N$ は長さです。`T` の既定は `long long` なので、`Imos<> imos(n);` のように省略できます。

| 操作 | 内容 | 時間 |
| --- | --- | --- |
| `Imos<T>(n)` | 長さ $n$、すべて `T{}` の列を作ります。既定は `n = 0`。$n\ge0$。 | $O(N)$ |
| `size()` | 長さ $N$ を返します。 | $O(1)$ |
| `add(l, r, x)` | $[l,r)$ のすべての位置に `x` を加えます。$0\le l\le r\le N$。空区間は何もしません。 | $O(1)$ |
| `add_clipped(l, r, x)` | $[l,r)$ を $[0,N)$ に切り詰めてから加えます。`l`、`r` は `long long`。盤面と共通部分がなければ何もしません。$l\le r$。 | $O(1)$ |
| `add_periodic(l, r, x)` | 長さ $N$ の円環とみなし、位置 $i\in[l,r)$ ごとに `i` を $N$ で割った余り（負でも $0\le\cdot<N$）の要素へ `x` を加えます。`l`、`r` は `long long`。何周してもよく、$l\le r$。空区間は何もしません。 | $O(1)$ |
| `add_arithmetic(l, r, first, step)` | 位置 $i\in[l,r)$ に `first + step * (i - l)` を加えます。$0\le l\le r\le N$。 | 非空区間の初回と、`clear()` 後の非空区間の初回は傾きの配列の初期化で $O(N)$。以後は $O(1)$ |
| `build()` | すべての加算を反映した値を `std::vector<T>`（長さ $N$）で返します。内部の差分は変えません。 | $O(N)$ |
| `clear()` | 加算をすべて取り消します。長さはそのまま。 | $O(N)$ |

`build()` のあとで `add` を続け、もう一度 `build()` を呼ぶと、すべての加算を含む最新の値が得られます。呼ぶたびに全位置を計算するので、加算と照会が交互に続く用途には向きません。

## 制約・注意

- **範囲**: `add` と `add_arithmetic` の区間は列の内側（$0\le l\le r\le N$）に収めます。`add_clipped` と `add_periodic` は $l\le r$ だけが前提です。`add_periodic` は、空でない区間では $N>0$ が必要です。違反は `assert` で検出しますが、`NDEBUG` 下では検査せず、動作は保証されません。
- **空区間**: `l == r` の `add`、`add_clipped`、`add_periodic`、`add_arithmetic` は何もしません。$N=0$ のとき `build()` は空の配列を返します。
- **`add_periodic` の周回**: 区間の長さを $N$ で割った商の分は、全位置に商 $\times$ `x` を一度に加えます。残りは境界をまたいでも高々 2 区間なので、区間がどれだけ長くても $O(1)$ です。区間の長さが `long long` に収まらない場合（たとえば `LLONG_MIN` から `LLONG_MAX`）も扱えます。
- **`add_arithmetic`**: 初めて呼ぶときに傾きの記録用の配列を確保するので、以降は差分用と合わせて約 2 倍の領域になります。`add_arithmetic` を一度も使わなければ、傾きの配列は確保されません。空区間の呼び出しでは確保しません。`clear()` は傾きの記録を空にしますが、確保済みの容量は保持します。次に非空の `add_arithmetic` を呼ぶと、傾きの配列を $O(N)$ で初期化し直します。
- **型とオーバーフロー**: `T` が組み込みの整数型（`__int128` を含む）のときは、内部で符号なし整数として加減算するので、途中の差分や積があふれても法 $2^{\text{ビット数}}$ で保たれます。最終的な各位置の値が `T` に収まるなら、正しい値が返ります（`add_arithmetic(3, 4, LLONG_MIN, LLONG_MAX)` のあと `build()[3]` は `LLONG_MIN`）。最終値が `T` に収まらないときの結果は保証しません。値や件数が大きければ `long long` などを指定してください。整数以外の `T`（`double` や modint など）は `T` のまま計算し、`+=`、`-=`、乗算、`int` と符号なし整数からの変換が必要です。`double` では丸め誤差が累積します。
- **`add_clipped` の座標**: `l`、`r` に `long long` を渡せるので、盤面の外へ大きく伸びる区間もそのまま渡せます。

## 計算量

- 構築、`build()`、`clear()` は $O(N)$、`add` 系は $O(1)$ です。ただし `add_arithmetic` は、非空区間の初回と `clear()` 後の非空区間の初回だけ傾きの配列の初期化に $O(N)$ かかります。
- 領域は $O(N)$（`add_arithmetic` を使うと約 2 倍）で、`build()` の戻り値が別に $N$ 個分の `T` を使います。

## 仕組み

長さ $N+1$ の差分配列 $d$ を持ちます。`add(l, r, x)` は $d_l \mathrel{+}= x$、$d_r \mathrel{-}= x$ だけを行い、値 $a_i$ は $d_0+\dots+d_i$ の累積和として復元します。`add_arithmetic` は、傾きの差分 $s$ も持ちます。$[l,r)$ に `first + step * (i - l)` を足すには、$d_l \mathrel{+}= \text{first}-l\cdot\text{step}$、$s_l \mathrel{+}= \text{step}$ とし、$r$ で逆符号を加えます。値は $a_i=\sum_{k\le i}d_k+i\sum_{k\le i}s_k$ です。`add_periodic` は、完全な周回を全位置へ一括で足し、残りを末尾と先頭の高々 2 区間に分けて足します。

## Verify

- ABC014 C: `add(a, b + 1, 1)` と `build()`（`tests/verify/contest_array/abc014_c.test.cpp`）
- 回帰テスト: `tests/contest_array.cpp`（素朴な配列との比較。負の座標を含む `add_periodic` と `add_clipped`、`add_arithmetic`、`clear`、`add_arithmetic(3, 4, LLONG_MIN, LLONG_MAX)` の境界）
