---
title: DynamicRollingHash2D
documentation_of: //String/DynamicRollingHash2D.hpp
---

セル 1 個を変更しながら、部分長方形を比較できます。更新がなく、回転・反転やパターン検索が必要なときは `RollingHash2D` を使います。

## 使用例

```cpp
#include "String/DynamicRollingHash2D.hpp"
#include <cassert>

int main() {
    DynamicRollingHash2D grid({"abax", "cdcd"});
    GridRect left{0, 2, 0, 2}, right{0, 2, 2, 4};
    assert(!grid.equal(left, right));
    grid.set(0, 3, 'b');                     // 先頭行は "abab"
    assert(grid.equal(left, right));
    RollingHash2D pattern({"ab", "cd"});
    assert(grid.value(right) == pattern.value());
    std::vector<std::vector<long long>> a{ {0, -1}, {0, 0} };
    BasicDynamicRollingHash2D<long long, 2> numbers(a);
    numbers.set(0, 1, 1LL << 50);
    assert(numbers.get(0, 1, 1, 2) != numbers.get(0, 1, 0, 1));
}
```

## 操作早見表

| 操作 | 戻り値・効果 |
| --- | --- |
| `DynamicRollingHash2D(rows,ctx)`、`DynamicRollingHash2D(h,w,cell,ctx)` | 長方形の行列または `cell(i,j)` から構築。`ctx` は省略可能 |
| `height()`、`width()` | 行数、列数 |
| `set(i,j,x)` | 位置 $(i,j)$ を `x` に変更 |
| `get(r)`、`get(top,bottom,left,right)` | 長方形のハッシュ |
| `all_hash()`、`value()`、`value(r)` | 生の全体値、全体または長方形の寸法・基数付きの値 |
| `equal(r,s)`、`equal(b,r,s)` | 同じグリッド内、または `b` との長方形の一致判定 |
| `concat_horizontal(a,b)`、`concat_vertical(a,b)` | `value` で得た等しい高さ、幅の長方形を左右、上下に連結。表は変化しない |

## 制約・計算量

座標は 0 始まり、`GridRect{top,bottom,left,right}` は $[top,bottom)$ 行と $[left,right)$ 列です。空長方形のハッシュは $0$ です。範囲外の更新はできません。ハッシュの一致には衝突の可能性があります。

`DoubleDynamicRollingHash2D` は文字列の二重ハッシュです。整数グリッドでは `BasicDynamicRollingHash2D<T,K>` を使います。静的版と同じ型・本数・`RollingHash2DContext<K>` を使えば直接比較できます。

各セルに行方向 $R^{H-1-i}$、列方向 $C^{W-1-j}$ の重みを掛けた値を 2 次元 Fenwick 木で保持します。区間和に対応する逆累乗を掛けて位置を揃えます。更新前の値も木から取得するため、元のグリッドのコピーは不要です。

構築の時間・空間は $O(K(H+1)(W+1))$、更新・長方形取得・一致判定は $O(K\log(H+2)\log(W+2))$ です。連結は準備済みの指数なら $O(K)$、表外の指数 $e$ なら $O(K\log(e+2))$ です。
