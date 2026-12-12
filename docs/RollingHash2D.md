---
title: RollingHash2D
documentation_of: //String/RollingHash2D.hpp
---

長方形の切り出し、比較、上下・左右の連結、回転・反転を含むパターン検索ができます。元の向きだけで使い始められます。セルを更新する場合は `DynamicRollingHash2D` を選びます。

## 使用例

```cpp
#include "String/RollingHash2D.hpp"
#include <cassert>

int main() {
    RollingHash2D image({"abab", "cdcd"}), pattern({"ab", "cd"});
    auto matches = image.find_all(pattern);    // (0,0), (0,2)
    assert(matches.size() == 2);
    GridRect left{0, 2, 0, 2}, right{0, 2, 2, 4};
    assert(image.equal(left, right));
    assert(image.concat_horizontal(image.value(left), image.value(right)) == image.value());
    RollingHash2D rotated({"bd", "ac"});
    assert(image.get_rotated(left) == rotated.all_hash());
    assert(image.find_all_transformed(rotated).size() == 3);
}
```

## 操作早見表

`GridRect{top,bottom,left,right}` は $[top,bottom)$ 行と $[left,right)$ 列を表します。以下の `r`、`s` は元のグリッドでの長方形です。

| 操作 | 戻り値・効果 |
| --- | --- |
| `RollingHash2D(rows,ctx)`、`RollingHash2D(h,w,cell,ctx)` | 長方形の行列、または `cell(i,j)` から構築。`ctx` は省略可能 |
| `height()`、`width()`、`all_hash()` | 行数、列数、全体のハッシュ |
| `get(r)`、`get(top,bottom,left,right)` | 長方形の位置によらないハッシュ |
| `value()`、`value(r)` | 全体、区間の `hash`、`height`、`width`、`row_base`、`column_base` 付きの値 |
| `equal(r,s)`、`equal(b,r,s)` | 同じ表、または自分と `b` で、寸法・基数・ハッシュが一致するか |
| `concat_horizontal(a,b)`、`concat_vertical(a,b)` | `value` の結果を左右、上下の順に連結。高さ、幅をそれぞれ揃える |
| `connect_horizontal(x,y,w)`、`connect_vertical(x,y,h)` | 生の値を連結。右の幅、下の高さを指定 |
| `prepare(t)`、`prepare_all()` | 指定した向き、全 8 方向の表をあらかじめ構築 |
| `get(r,t)`、`value(r,t)` | 指定した向きのハッシュ、寸法・基数付きの値 |
| `get_rotated(r,k=1)` | 反時計回りに 90 度を $k$ 回適用。負なら時計回り |
| `get_flipped_horizontal(r)`、`get_flipped_vertical(r)` | 左右反転、上下反転した値 |
| `find_all(p)` | `p` の元の向きが一致する左上座標の列 |
| `find_all_transformed(p,reflections=true)` | `p` の回転と反転を許した左上座標の列。偽なら回転のみ |

## 型と制約

- `RollingHash2D` の入力は `std::vector<std::string>` です。従来どおり `cell(i,j)` の値を `unsigned char` に変換し、1 を加えます。`SequenceRollingHash2D<T,K>` は整数の二次元配列を受け取り、64 bit の値をバイトに切り詰めません。既定は 1 本です。
- `MultiRollingHash2D<K>` は文字列の多重ハッシュです。2 本と 3 本には `DoubleRollingHash2D` と `TripleRollingHash2D` を用意しています。既定の基数を共有するほか、`RollingHash2DContext<K>::from_seed(seed)` で再現できます。固定するには異なる行・列用の `RollingHashContext<K>` をこの順で渡します。
- `t` は `HashTransform` の `Identity`、`Rotate90`、`Rotate180`、`Rotate270`、`FlipHorizontal`、`FlipVertical`、`Transpose`、`AntiTranspose` のいずれかです。転置と反対角線に関する反転も扱えます。
- 行数・列数は非負の `int`、長方形は範囲内とします。空長方形の生の値は $0$ です。検索は空パターンでも寸法が収まる配置を列挙し、同じ左上座標を 1 度だけ行優先で返します。衝突が許されない場合は一致候補を実データと照合します。

## 計算量

行と列の別々の基数で二次元累積ハッシュを構築します。変換は初回に元の表から各セルの符号を復元し、対応する表を追加します。入力への参照を保持せず、コールバックを呼ぶのは構築時の各セル 1 回だけです。

本数を固定した場合、各向きの初期構築は時間・空間 $O((H+1)(W+1))$、準備済みの長方形の取得・比較は $O(1)$ です。連結は該当する累乗があれば $O(1)$、表外の指数 $e$ なら $O(\log(e+2))$ です。通常の検索時間は配置候補数に比例し、変換込みの検索はパターンの表の準備後 $O((H+1)(W+1))$ です。保持する向きが $d$ 個なら累積表の値は $8Kd(H+1)(W+1)$ バイトです。
