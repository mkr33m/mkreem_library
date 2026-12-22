---
title: Imos2D
documentation_of: //DataStructure/Imos2D.hpp
---

二次元いもす法です。「長方形への加算を多数行い、そのあとで各マスの値を知りたい」場合に使います。`add` は $O(1)$ で差分に記録するだけで、各マスの値は `build()`・`for_each_cell`・`to_prefix` でまとめて復元します。重なりの度数の分布は `for_each_cell`、「ちょうど 1 つの長方形に覆われたマス」のような条件を満たすマスの個数を長方形ごとに数えるには `to_prefix<U>(map)` を使います。C++17 が必要です。`Imos2D.hpp` を include すれば [PrefixSum2D](https://mkr33m.github.io/mkreem_library/DataStructure/PrefixSum2D.hpp.html) と [GridRect](https://mkr33m.github.io/mkreem_library/Others/GridRect.hpp.html) も使えます。

## 目的別の選び方

| やりたいこと | 使うもの |
| --- | --- |
| 加算を重ねたあとの各マスの値を二次元配列で受け取る | `build()` |
| 同じ値を行優先の一次元配列で受け取る | `build_flat()`。`imos` を使い終えているなら `std::move(imos).build_flat()` |
| 各マスを 1 回ずつ見て集計する（重なりの度数の分布など） | `for_each_cell` |
| 加算後の盤面の長方形和を多数求める | `to_prefix<U>()` |
| 「ちょうど 1 つの長方形に覆われた」などの条件を満たすマスの個数を長方形ごとに求める | `to_prefix<U>(map)`（`map` で条件を $0$ か $1$ に変換する） |
| 盤面からはみ出す長方形、1 マスだけの加算 | `add_clipped`、`add_point` |
| 値が固定の盤面で長方形和を多数 | [PrefixSum2D](https://mkr33m.github.io/mkreem_library/DataStructure/PrefixSum2D.hpp.html) |
| 加算と照会が交互に混ざる | どちらも不向き。`build()` などは呼ぶたびに全マスを計算し、`PrefixSum2D` は更新できない |

## 使用例

### 重なりの度数と、取り除いたときの空きマス

4 行 5 列の盤面に長方形を 3 つ置き、各マスを覆う長方形の数を調べます。引数は行の範囲、列の範囲の順で、`GridRect{top, bottom, left, right}` は $0$ 始まりの半開区間です。`for_each_cell` で「ちょうど $k$ 個の長方形に覆われたマスの数」を数え、`to_prefix<int>(map)` で「ちょうど 1 つに覆われたマス」だけを $1$ とする累積和を直接作ります。長方形を 1 つ取り除いたあと、どの長方形にも覆われないマスの数は、「元から覆われていないマスの数」と「その長方形の中でちょうど 1 つに覆われていたマスの数」の和です。

```cpp
#include <iostream>
#include <vector>

#include "DataStructure/Imos2D.hpp"

int main() {
    // GridRect{top, bottom, left, right}: 0 始まりの半開区間 [top, bottom) × [left, right)
    const std::vector<GridRect> rects = {
        GridRect{0, 3, 0, 3},  // 行 0..2、列 0..2
        GridRect{1, 4, 2, 4},  // 行 1..3、列 2..3
        GridRect{2, 3, 2, 3},  // マス (2, 2) だけ
    };
    Imos2D<int> imos(4, 5);                         // 4 行 5 列、全マス 0
    for (const auto& rect : rects) imos.add(rect);  // 値を省くと +1

    // 各マスの値（覆っている長方形の数）
    //   1 1 1 0 0
    //   1 1 2 1 0
    //   1 1 3 1 0
    //   0 0 1 1 0

    // 重なりの度数: area[k] = ちょうど k 個に覆われたマスの数（k は 0..n）
    const int n = static_cast<int>(rects.size());
    std::vector<int> area(n + 1);
    imos.for_each_cell([&](int, int, int covered) { ++area[covered]; });
    for (int k = 0; k <= n; ++k) std::cout << "area[" << k << "] = " << area[k] << '\n';

    // 長方形を 1 つ取り除いたあとの、どれにも覆われないマスの数
    int uncovered = 0;
    const auto once = imos.to_prefix<int>([&](int covered) {
        if (covered == 0) ++uncovered;  // 行優先で各マスにちょうど 1 回呼ばれる
        return covered == 1;            // ちょうど 1 つに覆われたマスを 1 とする
    });
    for (const auto& rect : rects) std::cout << uncovered + once.sum(rect) << '\n';
}
```

入力は上の 3 つの長方形で、出力は次のとおりです。最後の 3 行は、`rects[0]`、`rects[1]`、`rects[2]` をそれぞれ取り除いたあとの、どれにも覆われないマスの数です。

```text
area[0] = 7
area[1] = 11
area[2] = 1
area[3] = 1
14
11
7
```

実際の問題での使い方は、`tests/verify/grid/typical90_ab.test.cpp`（`lx ly rx ry` を読んで `add(ly, ry, lx, rx)`、`for_each_cell` で度数を集計）と、`tests/verify/grid/abc434_d.test.cpp`（`u d l r` を読んで `GridRect::from_1based(u, l, d, r)`、`to_prefix<int>(map)`）にあります。入力の並びと引数の並びが違う点に注意してください。

### 加算の書き方と値の取り出し

```cpp
Imos2D<int> imos(2, 3);          // 2 行 3 列
imos.add(0, 2, 0, 3);            // 値を省くと +1（全マスに +1）
imos.add_point(1, 2, 10);        // マス (1, 2) だけに +10
imos.add_clipped(-5, 1, 2, 99);  // 盤面外を切り捨てて、行 0・列 2 に +1

auto grid = imos.build();
// grid = { {1, 1, 2},
//          {1, 1, 11} }
imos.add(1, 2, 0, 1, -1);        // build() は imos を変えない。足してから呼び直せば反映される
auto flat = imos.build_flat();   // 行優先。マス (i, j) は添字 i * 3 + j
// flat = {1, 1, 2, 0, 1, 11}

imos.clear();                    // 加算をすべて取り消す。2 行 3 列のまま
imos.add_point(0, 0, 7);
auto moved = std::move(imos).build_flat();  // {7, 0, 0, 0, 0, 0}。imos の領域を再利用して返す
// この後の imos は 0 行 0 列（height() == 0、width() == 0、build() は空）
```

## API

長方形は `top, bottom, left, right` の順、つまり行の範囲、列の範囲の順に渡します。いずれも $0$ 始まりの半開区間 $[top,bottom)\times[left,right)$ で、`GridRect{top, bottom, left, right}` も同じ並びです。対角の 2 点で指定する `GridRect::from_corners` と `GridRect::from_1based` だけは `(top, left, bottom, right)`、つまり左上の行・列、右下の行・列の順です。`from_corners` の右下は含まず、`from_1based` は $1$ 始まりで右下のマスも含みます。たとえば行 $0..1$、列 $1..2$ は `GridRect{0, 2, 1, 3}`、`GridRect::from_corners(0, 1, 2, 3)`、`GridRect::from_1based(1, 2, 2, 3)` のどれでも表せます。`lx ly rx ry` の順に与えられる問題（$x$ が列、$y$ が行）では、`add(ly, ry, lx, rx)` のように行を先に渡します。右端・下端を含む閉区間で与えられる場合は、`ry + 1`、`rx + 1` を渡します。

| 操作 | 内容 |
| --- | --- |
| `Imos2D<T>(h, w)` | 全マスが `T{}` の $H$ 行 $W$ 列で開始。$H,W\ge0$。`T` を省略すると `long long`。 |
| `add(top, bottom, left, right, value)` / `add(GridRect, value)` | 半開長方形の全マスに `value` を加算する。`value` を省くと `T{1}`。 |
| `add_point(i, j, value)` | マス $(i,j)$ だけに加算する。`value` を省くと `T{1}`。 |
| `add_clipped(top, bottom, left, right, value)` / `add_clipped(GridRect, value)` | 長方形を盤面 $[0,H)\times[0,W)$ に切り詰めてから加算する。はみ出しても盤面外でもよく、盤面と共通部分がなければ何もしない。座標を並べる版は `long long` を受け取る。`value` を省くと `T{1}`。 |
| `clear()` | 加算をすべて取り消す。寸法はそのまま。 |
| `build()` | 全マスの値を `std::vector<std::vector<T>>`（$H$ 行 $W$ 列）で返す。`imos` は変えない。 |
| `build_flat()` | 全マスの値を行優先の `std::vector<T>`（長さ $HW$、マス $(i,j)$ は添字 $iW+j$）で返す。`imos` は変えない。 |
| `std::move(imos).build_flat()` | 同じ結果を、`imos` 内部の配列を再利用して返す。呼んだ後の `imos` は $0\times0$ になる。 |
| `for_each_cell(f)` | 行優先で各マスにつき 1 回、`f(i, j, value)` を呼ぶ。`value` は `T`。 |
| `to_prefix<U>()` | 加算後の盤面の累積和 `PrefixSum2D<U>` を返す。`U` の既定は `T`。 |
| `to_prefix<U>(map)` | 各マスの値 `v` を `map(v)` に置き換えた盤面の `PrefixSum2D<U>` を返す。`map` は行優先で各マスにつき 1 回呼ばれる。 |
| `height()` / `width()` | 寸法。 |

`to_prefix` が返す `PrefixSum2D` の使い方は [PrefixSum2D](https://mkr33m.github.io/mkreem_library/DataStructure/PrefixSum2D.hpp.html) を参照してください。

## 注意点

- 範囲: `add` の長方形は盤面内（$0\le top\le bottom\le H$、$0\le left\le right\le W$）に収めます。空長方形（`top == bottom` または `left == right`）は何もしませんが、端点が盤面内で `top <= bottom`、`left <= right` である必要があります。`add_point` のマスも盤面内です。`add_clipped` は範囲外の部分を切り捨てますが、`top <= bottom` と `left <= right` は前提です。違反は `assert` で検出されますが、`NDEBUG` 下では検査されず、動作は保証されません。
- 型: `T` は `+` と `-` ができ、`T{}` が加法の単位元になる型にします。値を省く呼び出しは `T{1}` を使います。差分の記録と各マスの復元は `T`、`to_prefix<U>` の累積は `U` で行います。各マスの値（`map` を使うときはその戻り値）を `U` に変換して足し込むので、`U` は `T` より広い型にできます。
- オーバーフロー: 符号付き整数ではオーバーフローが未定義動作です。最終的な各マスの値が収まっていても、差分の要素や、隣り合う行どうしの値の差（復元で行方向に累積する途中の値）が溢れることがあります。加算値の大きさと件数に応じて `long long` などを指定してください。各マスは `int` に収まるが長方形和は収まらないときは、`Imos2D<int>` のまま `to_prefix<long long>()` として累積和だけを広げられます。`unsigned` 型の減算は $2^{N}$ を法とする演算なので、途中の差分が負でも大きな値として保持され、最終的な各マスの値が $0$ 以上でその型に収まれば正しい値に戻ります。負の値を表したい、大小を比べたいときは符号付き型を使います。
- 再計算: `build()`、`build_flat()`（`std::move` を使わない呼び方）、`for_each_cell`、`to_prefix` は内部の差分を変えません。続けて `add` を呼んでから再び呼べば、すべての加算を含む最新の結果になります。呼ぶたびに全マスを計算するので、加算と照会が交互に混ざる用途には向きません。`to_prefix` が返す累積和は呼んだ時点の盤面の写しで、あとの `add` は反映されません。
- 走査順: `for_each_cell` と `to_prefix(map)` は、行優先（$i$ の昇順、その中で $j$ の昇順）に各マスでちょうど 1 回だけコールバックを呼びます。そのため `map` の中でカウンタを進めても二重に数えません。コールバックの中でその `Imos2D` を変更しないでください。
- `build_flat` の 2 つの呼び方: `imos.build_flat()` は長さ $HW$ の配列を新しく確保して返し、`imos` は変わりません。`std::move(imos).build_flat()` は結果を差分配列の領域に書き込んで返すので、結果用の配列を新しく確保しません。その代わり `imos` の加算内容は失われ、$0\times0$ になります（`height()` と `width()` は $0$、`build()` は空）。続けて使うなら新しい `Imos2D` を代入してください。
- 空盤面: $H=0$ のとき `build()` は空配列、$W=0$ のときは空の行が $H$ 個の配列を返します。`build_flat()` は空で、`for_each_cell` は何も呼びません。`to_prefix` は同じ寸法の `PrefixSum2D` を返し、`total()` は `U{}` です。元の幅は `width()` で取得してください。
- 環境: `Imos2D.hpp` が取り込む `PrefixSum2D.hpp` は `__int128` を使います。`Imos2D` だけを使う場合でも、`__int128` が使える環境（64 ビットの GCC・Clang など）が必要です。

## 計算量

構築は時間・空間 $O((H+1)(W+1))$ です。

| 操作 | 時間 | 結果を除く追加領域 |
| --- | --- | --- |
| `add`、`add_point`、`add_clipped` | $O(1)$ | $O(1)$ |
| `clear` | $O((H+1)(W+1))$ | $O(1)$ |
| `build()` | $O(1+H+HW)$ | $O(1)$ |
| `build_flat()`（`std::move` 版も） | $O(1+HW)$ | $O(1)$ |
| `for_each_cell` | $O(1+HW)$ | $O(1+W)$ |
| `to_prefix` | $O((H+1)(W+1))$ | $O(1+W)$ |

`for_each_cell` のコールバックと `to_prefix` の `map` は各マスで 1 回呼ばれ、その実行時間が時間に加わります。結果の大きさは、`build()` が $H$ 個の行と $HW$ 個の `T`、`build_flat()` の通常版が $HW$ 個の `T`、`to_prefix` が $(H+1)(W+1)$ 個の `U` です。`std::move` 版は結果の配列を新しく確保しません。

## 仕組み

$(H+1)\times(W+1)$ の差分配列を持ちます。`add(top, bottom, left, right, v)` は、差分の `(top, left)` と `(bottom, right)` に $+v$、`(top, right)` と `(bottom, left)` に $-v$ を加えるだけです。マス $(i,j)$ の値は、差分の $0\le i'\le i$、$0\le j'\le j$ の範囲の和です。復元では各行の差分を左から累積し、前の行のマスの値に足して、全マスを行優先に 1 回ずつ求めます。
