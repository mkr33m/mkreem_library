---
title: macros
documentation_of: //Others/macros.hpp
---

## 概要

ループ、境界探索、最大・最小値の更新などを短く書けます。よく使う `rep`、`lwb`、`upb`、`chmin`、`chmax` の挙動を次の例で確認できます。

## 使用例

```cpp
#include <algorithm>
#include "Others/macros.hpp"

std::vector<int> a{2, 4, 4, 7};
int first = lwb(a, 4);  // 1。最初の 4 以上。
int right = upb(a, 4);  // 3。最初の 4 より大きい値。
int best = -1;
rep(i, 0, right) {
    chmax(best, a[i]);
}
// best == 4。
```

## 型・定数・マクロ

```cpp
using ll = long long;
using lll = __int128_t;
using ld = long double;
template <typename T>
using maxpq = std::priority_queue<T>;
template <typename T>
using minpq = std::priority_queue<T, std::vector<T>, std::greater<T>>;
```

`maxpq` は最大値、`minpq` は最小値を先頭に置く優先度付きキューです。

`lwb`、`upb`、`UNIQUE` は `std::sort` や `std::lower_bound` を使うため、`<algorithm>` を先にインクルードしてください。`minpq` の `std::greater` には `<functional>`、`IMAX` 等には `<climits>` が必要になる場合があります（`<bits/stdc++.h>` なら不要）。`inr`、`einr`、`tbit`、`bit` は引数を括弧で囲まないため、`&`、`|`、`?:` など、比較やシフトより優先順位の低い演算子を含む式は括弧を付けて渡してください。

| マクロ | 展開の意味 |
| --- | --- |
| `newl`, `REF` | 改行文字、`const auto&`。 |
| `INF`, `LLINF` | それぞれ $1000390039$、$1000000039000000039$ の番兵定数。 |
| `IMAX`, `IMIN`, `LLMAX`, `LLMIN` | `INT_MAX`, `INT_MIN`, `LONG_LONG_MAX`, `LONG_LONG_MIN` への別名。使用環境で参照先を定義するヘッダーが必要です。 |
| `BIT(i)`, `tbit(n, k)`, `bit(n, k)` | `1LL << i`、下位から $k$ 番目のビットの $0/1$、同じビットを残したマスク値。添字は $0$ 始まりで、左シフトの添字は通常 $0$ から $62$ までを使用します。 |
| `pcnt(x)`, `llpcnt(x)` | GNU 組み込み関数で `unsigned int`、`unsigned long long` に変換した値の立っているビットを数えます。 |
| `PI` | `acosl(-1)` で $\pi$ を求めます。 |
| `inr(l, x, r)`, `einr(l, x, r)` | それぞれ $l\le x<r$、$l\le x\le r$ の比較です。 |
| `rep(i, a, b)`, `erep(i, a, b)`, `rrep(i, a, b)` | `int` のループで、昇順 $[a,b)$、昇順 $[a,b]$、降順で $a$ から $b$ まで。`repl`, `erepl`, `rrepl` は `long long` 版。 |
| `all(x)`, `rall(x)` | 通常または逆順の始端・終端イテレータの二引数。 |
| `for_subset(sub, bit)` | 非負の `ll` ビットマスク `bit` の部分マスクを、`bit` 自身から $0$ まで降順に列挙します。立っているビットが $k$ 個なら $2^k$ 回です。 |
| `UNIQUE(v)` | `v` をソートして隣接する重複を消去します。$N$ 要素で時間 $O(N\log(N+1))$。 |

`VC(name, type, ...)`, `VVC(name, type, a, ...)`, `VVVC(name, type, a, b, ...)`, `VVVVC(name, type, a, b, c, ...)`, `VVVVVC(name, type, a, b, c, d, ...)`, `VVVVVVC(name, type, a, b, c, d, e, ...)` は $1$ から $6$ 次元のベクトルを宣言します。`...` は最内側の `vector` のコンストラクタ引数、他のサイズ引数は外側から順です。`vector` を非修飾名で使うため、利用スコープに `std::vector` を導入してください。各次元は非負で、中間値とループ更新が型の範囲に収まる必要があります。マクロの引数は複数回評価され得るため、副作用のない式を使います。

## 配列と値の操作

```cpp
template <typename T>
int lwb(const std::vector<T>& vec, const T& x);
template <typename T>
int upb(const std::vector<T>& vec, const T& x);
template <typename T>
T max(const std::vector<T>& vec);
template <typename T>
T min(const std::vector<T>& vec);
template <typename T1, typename T2>
bool chmax(T1 &a, const T2& b);
template <typename T1, typename T2>
bool chmin(T1 &a, const T2& b);
```

- `lwb`, `upb` は昇順配列で最初の $x$ 以上、最初の $x$ より大きい値の添字を返します。存在しなければ配列長です。添字は `int` に収めます。時間 $O(\log(N+1))$。
- `max`, `min` は非空ベクトルの最大値、最小値を返します。時間 $O(N)$。
- `chmax`, `chmin` は `b` が `a` より厳密に大きい、小さい場合にそれぞれ `a` を更新して真を返し、それ以外は偽を返します。比較と代入が $O(1)$ なら時間 $O(1)$ です。

## 角度と座標

```cpp
template <typename T>
T rad(const T& x);
ld calc_arg(ld x, ld y, ld dx = 1, ld dy = 0, bool cw = false);
__int128 cross(__int128 x1, __int128 y1, __int128 x2, __int128 y2);
bool is_clockwise(__int128 x1, __int128 y1, __int128 x2, __int128 y2);
bool is_counter_clockwise(__int128 x1, __int128 y1, __int128 x2, __int128 y2);
bool is_collinear(__int128 x1, __int128 y1, __int128 x2, __int128 y2);
ld rad_to_deg(ld rad);
ld deg_to_rad(ld deg);
bool out_of_grid(const int& i, const int& j, const int& h, const int& w);
```

- `rad` と `deg_to_rad` は度からラジアン、`rad_to_deg` はラジアンから度に変換します。`rad` で精度を保つには浮動小数点型を使います。
- `calc_arg` は非零の $(dx,dy)$ から非零の $(x,y)$ までの角を $[0,2\pi)$ のラジアンで返します。通常は反時計回り、`cw` が真なら時計回りです。
- `cross` は $x_1y_2-y_1x_2$ を返し、`is_clockwise`, `is_counter_clockwise`, `is_collinear` はその値がそれぞれ負、正、ゼロかを返します。積と差は `__int128` に収めます。
- `di4`, `dj4` は右、上、左、下の行・列の差分配列です。`di8`, `dj8` は右から反時計回りの八近傍の行・列の差分です。`out_of_grid` は $(i,j)$ が $[0,h)\times[0,w)$ の外かを返します。

この節の関数はすべて $O(1)$ 時間・追加空間です。
