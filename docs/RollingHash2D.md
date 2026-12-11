---
title: RollingHash2D
documentation_of: //String/RollingHash2D.hpp
---

バイトで構成したグリッドの部分長方形をハッシュ化します。`RollingHash` の法 $2^{61}-1$ の乗算を使い、行と列に別々の基数を適用します。

```cpp
#include "String/RollingHash2D.hpp"

RollingHash2D image({"abab", "cdcd"});
RollingHash2D pattern({"ab", "cd"});
auto matches = image.find_all(pattern);  // (0, 0), (0, 2)
```

長方形の `std::vector<std::string>`、または `RollingHash2D(h,w,byte_at)` から構築します。`byte_at(i,j)` の値は `unsigned char` に変換します。同一プロセスのインスタンスで共通のランダム基数を使います。

`get(top,bottom,left,right)` または `get(GridRect)` は位置に依存しないハッシュを返します。比較する領域の寸法は揃えてください。空長方形の値は $0$ です。`find_all(pattern)` はパターンを置ける左上座標を行優先で走査し、ハッシュが一致した座標を返します。空のパターンも指定された寸法が収まる配置を列挙します。ハッシュ衝突の可能性があるので、厳密な一致が必要なら候補について実データを比較します。

構築は時間・空間 $O((H+1)(W+1))$、ハッシュ取得は $O(1)$、検索は配置候補の個数に比例します。
