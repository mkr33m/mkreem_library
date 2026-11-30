## やりたいことから探す

各ページの冒頭に、戻り値が分かる使用例があります。例の `#include` はソースの先頭に置きます。`main` を省略した例では、呼び出し部分を `main` などに書きます。

| やりたいこと | 使うライブラリ |
| --- | --- |
| 条件を満たす最大・最小の値を探す | [整数・実数の二分探索](Algorithm/bisect.hpp.html) |
| 増加部分列や同じ操作を繰り返した結果を求める | [最長増加部分列](Algorithm/LIS.cpp.html) / [ダブリング](Algorithm/Doubling.hpp.html) |
| 配列の区間を集計する | [一点更新と区間積](DataStructure/Segtree.hpp.html) / [等差数列で上書き](DataStructure/LazySegtree_arith.hpp.html) / [等差数列を加算](DataStructure/LazySegtree_arith_add.hpp.html) / [オフライン区間クエリ](Algorithm/Mo.hpp.html) |
| 連結成分や要素の集合を管理する | [Union-Find](DataStructure/UnionFind.hpp.html) / [頂点間の差を管理](DataStructure/Potentialized_UnionFind.hpp.html) / [区間集合と mex](DataStructure/RangeSet.hpp.html) / [上位・下位 K 個の和](DataStructure/TopkSumStructure.hpp.html) |
| グラフや木の距離・経路を求める | [最短路](Graph/Graph.hpp.html) / [木の直径](Graph/Tree.hpp.html) / [共通祖先・木上の距離](Graph/LCA.hpp.html) |
| 木のパス・部分木・全頂点で集計する | [根からのパス](Graph/EulerTour_Group.hpp.html) / [部分木](Graph/EulerTour_Monoid.hpp.html) / [全方位木 DP](DataStructure/RerootingDP.hpp.html) |
| 組合せ・素因数・約数を求める | [二項係数](Math/Binom.hpp.html) / [法付き二項係数](Math/BinomMod_ll.hpp.html) / [素因数分解](Math/prime_factorize_vector.hpp.html) / [約数列挙](Math/enum_divisors.hpp.html) |
| 文字列の一致・回文・接尾辞を調べる | [部分文字列・回文](String/RollingHash.hpp.html) / [複数パターン検索](String/AhoCorasick.hpp.html) / [接尾辞配列](String/suffix_array.hpp.html) / [隣接接尾辞の共通接頭辞長](String/lcp_array.hpp.html) |
| 座標やグリッドを変換する | [点・直線の幾何計算](Geometry/geometry.hpp.html) / [偏角順ソート](Geometry/ArgSort.hpp.html) / [グリッドの回転・反転](String/Grid.hpp.html) |
