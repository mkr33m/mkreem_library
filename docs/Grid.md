---
title: Grid
documentation_of: //String/Grid.hpp
---

盤面（二次元配列）を扱う型です。入出力、近傍列挙、回転・反転・循環シフト、切り出し、検索、回転・反転を同一視した比較をまとめています。変換の前後で同じマスを追跡する座標写像も持ちます。迷路のような盤面では、辺を作らずに最短距離・最短経路・最短経路数、連結成分（面積・周長・外接長方形）、塗りつぶしを求められます。

## 目的別の選び方

| やりたいこと | 使う API |
| --- | --- |
| 盤面を読む・出力する | `Grid<char>(h, w)` と `read()`、`print()` / `write()` |
| 上下左右・8 方向の隣接マス | `neighbors4` / `neighbors8`、任意の方向は `neighbors(i, j, dirs)` |
| 1 マス 1 手の最短距離・経路（多始点も可） | `bfs(start, 壁の値か通行可能条件)` |
| 最短経路の本数を数える | `count_shortest_paths(start, 壁の値か通行可能条件)` |
| 移動の費用が 0 か 1 | `bfs01(start, cost)`（`cost(from, to)` が負なら移動不可） |
| 移動の費用が非負の一般の値 | `dijkstra(start, cost)`（同上） |
| 連結成分の個数・面積・周長・外接長方形 | `components(壁の値か通行可能条件, diagonal)` |
| 同じ値でつながる領域を塗り替える | `flood_fill(start, value, diagonal)` |
| 回転・反転・シフトして使う | `rotate*` / `transpose` / `flip_*` / `shift`（元を変更）、`rotated` 等（コピーを返す） |
| 変換した後に元のマスの位置を知りたい | `original_to_current` / `current_to_original` |
| 変換を大量に重ねてから配列が必要 | [LazyGrid](https://mkr33m.github.io/mkreem_library/String/LazyGrid.hpp.html)（変換が $O(1)$） |
| 部分長方形を切り出す・余白を付ける | `subgrid` / `pad` |
| 図形の外接長方形・余白除去 | `bounding_box` / `trim` / `trimmed` |
| 回転・反転で同じ形か判定、正規形 | `is_rotation_equal` / `is_symmetry_equal` / `canonical` |
| 長方形領域の和・加算 | [PrefixSum2D](https://mkr33m.github.io/mkreem_library/DataStructure/PrefixSum2D.hpp.html) / [Imos2D](https://mkr33m.github.io/mkreem_library/DataStructure/Imos2D.hpp.html) |

## 使用例

```cpp
#include "String/Grid.hpp"

Grid<char> g({"abc", "def"});       // 2 行 3 列
g.rotate90();                       // 反時計回り。行は "cf", "be", "ad" の 3 行 2 列
char cell = g.get(0, 1);            // 'f'
auto [i, j] = g.original_to_current(0, 0);  // 元の 'a' は (2, 0)
for (auto [ni, nj] : g.neighbors4(i, j)) {  // (1, 0), (2, 1) の順
    g(ni, nj) = '#';
}
g.print();
// cf
// #e
// a#
```

## 構築・要素アクセス・入出力

C++17 以降で使えます。座標は $0$ 始まりの行・列 $(i,j)$ で、$i$ が行、$j$ が列です。寸法は非負の `int` に収めます。`Grid<T>(h, w, value)` は全要素を `value` で初期化し、値を省略すると `T{}` です。寸法を指定すると $0\times W$ と $H\times0$ も保持できます。`Grid<T>()` や空の行リストは $0\times0$ を作ります。

`std::vector<std::vector<T>>` からの構築では全行の幅が等しいことが前提です。`std::vector<std::string>` または文字列リテラルのリストから構築すると最長行の幅に揃え、短い行の右側を空白で補います。第 2 引数で補完文字を指定できます（例: `Grid<char>({"abc", "d"}, '.')` は `"abc"`, `"d.."`）。

| 操作 | 内容 |
| --- | --- |
| `height()` / `width()` | 行数・列数を `int` で返す。`get_H()` / `get_W()` は従来どおり `std::size_t` を返す。 |
| `size()` / `empty()` | 総マス数、マスが存在しないかどうか。 |
| `in_bounds(i, j)` | 座標が範囲内か判定。負数や大きな座標にも対応。 |
| `g(i, j)` / `get(i, j)` / `set(i, j, x)` | 参照によるアクセス、値の取得、値の更新。`Grid<bool>` の可変アクセスは `std::vector<bool>` のプロキシを使う。 |
| `get_data()` / `row(i)` | 現在の二次元配列・行の読み取り専用参照。 |
| `column(j)` | 列をベクトルにコピー。 |
| `id(i, j)` / `position(id)` | 行優先の一次元番号 $iW+j$ への変換と逆変換。 |
| `fill(x)` | 全要素を更新。 |
| `read(in)` | 構築済みの寸法に従い書式付き入力。既定は標準入力で、`cin` を渡した場合も含め [Input](https://mkr33m.github.io/mkreem_library/Others/Input.hpp.html) の設定（`INPUT_FASTIO` など）に従う。他のストリームは従来どおり。`char` は空白を読み飛ばすので連続した文字列も読み込める。読み取りが失敗したマス以降は以前の値を保持する。 |
| `print(space)` / `write(out, space)` | 標準出力・指定ストリームに行ごとに出力。標準出力（`cout`）への出力は `Input` の設定に従い、他のストリームは従来どおり。`space` の既定は `false` で、`true` にすると要素間に空白を入れる。 |
| `to_strings()` | セル値を `char` に変換して文字列の配列にコピー。 |

`in_bounds` は任意の `long long` を受け取り、範囲外なら `false` を返すだけで前提はありません。`g(i, j)` / `get` / `set`、`id(i, j)`、`row(i)`、`column(j)` は範囲内の添字が前提で、`position(id)` は $id<HW$ が前提です。違反は `assert` で検出されますが、`NDEBUG` 下では検査されず、動作は保証されません。寸法や要素の参照、境界判定、一次元番号との相互変換は $O(1)$ 時間です。列のコピーは $O(H)$、構築・全体の入出力・`fill` は要素操作が定数時間なら $O(1+H+HW)$ です。

## 方向と近傍

`neighbors4(i,j)` は上・下・左・右、`neighbors8(i,j)` はさらに左上・右上・左下・右下を含み、この順序で範囲内の座標だけを返します。`(i,j)` 自体は範囲内でなければなりません。`dirs4` と `dirs8` は行・列の差分を保持する定数配列です。`neighbors(i,j,dirs)` は差分の並び順と重複を保ちます。`std::array<Grid<T>::Coord, N>` を渡す場合と 4・8 近傍では固定長の結果を返し、ヒープを確保しません。その他の範囲と初期化子リストでは `std::vector` を返します。時間は方向の個数に比例します。

```cpp
Grid<int> g(3, 3);
auto near = g.neighbors4(0, 0);  // (1, 0), (0, 1)
```

`Grid<T>::move(i,j,dir)` は差分を加えた座標を `long long` のペアで返します。範囲外の結果もありえ、入力の座標に範囲の前提はありません。`wrap(i,j)` は任意の `long long` を各軸の剰余で正規化し、長さが $0$ の軸には $0$ を返します。こちらも添字の前提はありません。範囲内かどうかは `in_bounds` で調べます。`Grid<T>::manhattan_distance(a,b)` と `Grid<T>::chebyshev_distance(a,b)` は距離を `long long` で返します。

## 最短路・連結成分・塗りつぶし

マスを頂点、`dirs` の差分で動ける先を辺とみなして探索します。辺は作らず、盤面を行優先で直接たどります。始点は `Coord`（`std::pair<int, int>`）または `std::vector<Coord>` で渡し、複数の始点を渡すと、どれかの始点からの最短距離になります。始点の重複は構いません。

```cpp
#include <iostream>
#include <vector>
#include "String/Grid.hpp"

int main() {
    using G = Grid<char>;
    G g({"....", ".##.", "...."});

    // '#' を壁として、(0, 0) から 1 マス 1 手で探索する
    auto d = g.bfs({0, 0}, '#');
    std::cout << d(2, 3) << '\n';            // 5
    std::cout << d.reachable(1, 1) << '\n';  // 0（壁のマスには届かない）
    auto path = d.path_to({2, 3});           // 最短経路の一つ。先頭 (0, 0)、末尾 (2, 3)
    std::cout << path.size() << '\n';        // 6（始点と終点を含むマス数）

    // 多始点: 近い方の始点からの距離
    std::vector<G::Coord> starts = { {0, 0}, {2, 3} };
    auto nearest = g.bfs(starts, '#');
    std::cout << nearest(0, 2) << '\n';      // 2

    // 最短経路の本数
    auto ways = g.count_shortest_paths({0, 0}, '#');
    std::cout << ways.count(2, 3) << '\n';   // 2

    // 0-1 BFS: '#' のマスへ入るときだけ費用 1
    auto walls = g.bfs01({0, 0}, [&](G::Coord, G::Coord to) {
        return g(to.first, to.second) == '#' ? 1 : 0;
    });
    std::cout << walls(1, 1) << '\n';        // 1

    // Dijkstra: 移動先のマスの値が費用
    std::vector<std::vector<int>> rows = { {1, 5, 1}, {1, 9, 1}, {1, 1, 1} };
    Grid<int> w(rows);
    auto cost = w.dijkstra({0, 0}, [&](Grid<int>::Coord, Grid<int>::Coord to) {
        return w(to.first, to.second);
    });
    std::cout << cost(2, 2) << '\n';         // 4

    // 連結成分: '.' のマスを上下左右でまとめる
    G f({"..#.", "..#.", "###."});
    auto comp = f.components('#');
    std::cout << comp.size() << '\n';                                         // 2
    std::cout << comp(1, 1) << ' ' << comp(2, 3) << ' ' << comp(0, 2) << '\n';  // 0 1 -1
    std::cout << comp.info[0].area << ' ' << comp.info[0].perimeter << '\n';  // 4 8

    // 同じ値でつながる領域を塗り替える
    std::cout << f.flood_fill({0, 0}, 'o') << '\n';  // 4
    f.print();
    // oo#.
    // oo#.
    // ###.
}
```

| 操作 | 内容 | 戻り値 |
| --- | --- | --- |
| `bfs(starts, pass, dirs, trace)` | 1 手の費用が 1 の最短距離。 | `GridPaths<int>` |
| `count_shortest_paths<Count>(starts, pass, dirs, trace)` | `bfs` に加え、最短経路の本数を `Count`（既定 `long long`）で数える。 | `GridPaths<int, Count>` |
| `bfs01(starts, cost, dirs, trace)` | 1 手の費用が $0$ または $1$。 | `GridPaths<int>` |
| `dijkstra<Cost>(starts, cost, dirs, trace)` | 1 手の費用が非負。`Cost` の既定は `long long`。 | `GridPaths<Cost>` |
| `components(pass, diagonal)` | 通行可能なマスを連結成分に分ける。`diagonal` が `true` なら 8 近傍でつなぐ。既定は `false`。 | `GridComponents` |
| `flood_fill(start, value, diagonal)` | 始点と同じ値でつながるマスをすべて `value` にする。盤面を書き換える。 | 書き換えたマス数（`int`） |

`dirs` の既定は `dirs4` です。`dirs8` や、`Coord` を並べた任意の範囲（ナイトの動きなど）も渡せます。盤面の外へ出る移動は無視します。`trace` の既定は `true` で、`false` にすると経路復元用の `prev` を作らず、`path_to` は常に空になります。

### 通行条件 `pass`

`bfs`、`count_shortest_paths`、`components` の `pass` には、次の 3 通りを渡せます。上から順に、その形で呼べるかどうかを調べて判定します。

| 渡すもの | 意味 |
| --- | --- |
| `bool f(int i, int j)` として呼べるもの | 座標 $(i,j)$ が通行可能なら真を返す。 |
| `bool f(const T&)` として呼べるもの | そのマスの値が通行可能なら真を返す。 |
| 上のどちらでもない値（例: `'#'`） | その値と `==` が成り立つマスが壁で、それ以外が通行可能。 |

`bfs` と `count_shortest_paths` は、始点と移動先のマスの通行可否を調べます。通行不可の始点は無視され、そのマスの距離は未到達のままです。`components` は全マスについて調べます。

### 費用 `cost`

`bfs01` と `dijkstra` の `cost(from, to)` は、`from` から `to`（どちらも `Coord`）へ 1 手で動く費用を返します。**負の値は移動不可**を表すので、壁や通行止めの判定もここに書きます。`bfs01` は、移動不可の負値と `inf` 以上の上限除外を済ませたあと、実際に緩和を試みる移動の費用が $0$ か $1$ であることを前提とします。それ以外の値を返さないでください。`dijkstra` は $0$ 以上の値を受け付けます。`Cost` は符号付きの型でなければなりません。`cost` が浮動小数を返すときは、`dijkstra<double>` や `dijkstra<long double>` のように `Cost` も浮動小数で指定します（既定の `long long` ではコンパイルエラー）。`Cost` で表せる上限（`GridPaths::inf`）以上の重みは無視され、その移動はなかったものになります。累積した距離が `inf` に達する移動も無視され、未到達になります。始点は `cost` を呼ばずに常に距離 $0$ とし、始点のマス自体の通行可否は調べません。`cost` を呼ぶのは各有向辺につき高々 1 回で、呼ばれない辺もあるので、副作用を持たせないでください。

### 結果の型

`GridPaths<Cost, Count>` のメンバです。`(i, j)` の距離は `dist[i * w + j]` です。

| メンバ | 内容 |
| --- | --- |
| `h`、`w` | 盤面の高さ・幅。 |
| `dist` | 行優先の距離。未到達は `inf`。 |
| `prev` | 一つ前のマスの番号 `i * w + j`。始点と未到達は `-1`。`trace` が `false` なら空。 |
| `ways` | 最短経路の本数。`count_shortest_paths` のときだけ使い、未到達は $0$。他の探索では空。 |
| `inf` | 未到達を表す値。`std::numeric_limits<Cost>::max()`。 |
| `(i, j)` / `reachable(i, j)` | 距離を返す・到達可能かを返す。 |
| `count(i, j)` | 最短経路の本数。`count_shortest_paths` の結果にだけ使える。 |
| `path_to(goal)` | 始点から `goal` までのマスを順に並べた `std::vector<Coord>`（両端を含む）。最短経路の一つで、未到達または `trace` が `false` なら空。 |

`GridComponents` のメンバです。

| メンバ | 内容 |
| --- | --- |
| `label` | 行優先の成分番号。通行不可のマスは `-1`。`(i, j)` でも参照できる。 |
| `info[c]` | 成分 `c` の `area`（マス数）、`perimeter`（`long long`）、`box`（外接長方形の [`GridRect`](https://mkr33m.github.io/mkreem_library/Others/GridRect.hpp.html)）。 |
| `size()` | 成分の個数。 |

成分番号は、行優先で最初に見つかったマスの順に $0,1,\dots$ と付きます。周長は、各マスの上下左右の辺のうち、盤面の外または通行不可のマスに接するものの数です。`diagonal` を `true` にしても周長は上下左右の辺だけで数え、成分内の穴に面する辺も含みます。中央だけが壁の $3\times3$ では、面積が $8$、周長が $16$（外側 $12$、内側 $4$）です。

### 計算量と前提

$N=HW$、$D$ を `dirs` の個数、$S$ を重複を含む始点の個数とします。`bfs`、`count_shortest_paths`、`bfs01` は $O(S+N(1+D))$ 時間、`dijkstra` は $O(S+N(1+D)\log(N(1+D)+2))$ 時間です。`components` と `flood_fill` は $O(N)$ 時間です。追加空間は結果の `dist`（と `prev`、`ways`）に加え、キューやヒープが最悪 $O(N(1+D))$ です。`dirs` が固定の 4・8 方向なら $O(N)$ になります。`flood_fill` は盤面が空だと使えません。始点は盤面内でなければならず、違反は `assert` で検出されます（`NDEBUG` 下では未検査）。始点が空（`std::vector<Coord>{}`）なら全マス未到達、盤面が空なら結果も空です。マス数が `INT_MAX` を超えると `std::length_error` を送出します。

`count_shortest_paths` は、`Count` が `long long` などの有界な整数型のとき、どのマスの本数でも溢れた時点で `std::overflow_error` を送出します。目的のマスと無関係なマスでも起こります。個数を法つきで数えたいときは、`Count{}`、`Count(1)`、`+=` が使える整数以外の型を指定します。このときは溢れの検査がありません。始点が複数のときの本数は、そのマスへ最短距離で届く各始点からの最短経路の本数の合計です。

辺ごとに条件が違う、ワープがある、といった盤面の隣接では表せない移動は、[Graph](https://mkr33m.github.io/mkreem_library/Graph/Graph.hpp.html) で辺を作って探索します。

## 変換と座標追跡

下表の「移動先」は、変換前の寸法を $H\times W$ としたときの、変換前の添字 $(i,j)$ のマスが移る位置です。

| 操作 | 変換前の添字 $(i,j)$ の移動先 |
| --- | --- |
| `rotate90()` / `rotate_ccw()` | $(W-1-j,i)$（反時計回り） |
| `rotate180()` | $(H-1-i,W-1-j)$ |
| `rotate270()` / `rotate_cw()` | $(j,H-1-i)$（時計回り） |
| `transpose()` | $(j,i)$ |
| `left_right_flip()` / `flip_horizontal()` | $(i,W-1-j)$ |
| `upside_down()` / `flip_vertical()` | $(H-1-i,j)$ |
| `shift(di,dj)` / `parallel_shift(di,dj)` | $((i+di)\bmod H,(j+dj)\bmod W)$。正方向は下・右。 |

`rotate(k)` は反時計回りに $90k$ 度回します。`k` の既定値は $1$ で、負数は時計回りです。`shift` の引数は `long long`、従来の `parallel_shift` は `int` です。空グリッドのシフトは状態を維持します。

```cpp
Grid<char> g({"abc", "def"});
g.rotated().to_strings();       // {"cf", "be", "ad"}
g.rotated(-1).to_strings();     // {"da", "eb", "fc"}
g.flipped_horizontal().to_strings();  // {"cba", "fed"}
g.shifted(-1, 1).to_strings();  // {"fde", "cab"}
```

上下反転と行方向だけのシフトは $O(1+H)$ 時間です。左右反転、列シフト、180 度回転、および正方形での転置と 90 度単位の回転は $O(1+H+HW)$ 時間、追加空間 $O(1)$ です。長方形で縦横を交換する場合は時間・追加空間ともに $O(1+H+W+HW)$ です。変換後に要素や行を参照する場合は改めて取得してください。

`original_to_current(i,j)` と `current_to_original(i,j)` は、構築直後と現在の有効な座標を $O(1)$ で相互変換します。`original_to_current` の引数は構築直後の盤面、`current_to_original` の引数は現在の盤面の範囲内でなければならず、違反は `assert` で検出されます（`NDEBUG` 下では検査されず、動作は保証されません）。`offset_i()` と `offset_j()` は、シフトが加えた変位を現在の軸で表した従来の値です。元の左上の移動先には `original_to_current(0,0)` を使います。`rotated`、`transposed`、`flipped_horizontal`、`flipped_vertical`、`shifted` は座標追跡を引き継ぐコピーを返します。

## 切り出し・検索・対称性

| 操作 | 内容 |
| --- | --- |
| `subgrid(top,bottom,left,right)` | 半開区間 $[top,bottom)\times[left,right)$ を切り出す。`GridRect` でも指定できる。範囲は盤面内に収める。空の範囲も可。 |
| `pad(top,bottom,left,right,value)` | 各辺に指定した厚さの余白を付けたグリッドを返す。厚さは非負。値の既定は `T{}`。 |
| `bounding_box(x)` | 値 `x` の全出現を囲む最小の `GridRect` を返す。存在しない場合は `std::nullopt`。 |
| `trim(background)` / `trimmed(background)` | 背景値以外の全マスを囲む範囲に縮める。`trim` は自身を更新し、`trimmed` は新しいグリッドを返す。すべて背景値なら $0\times0$。 |
| `find(x)` / `find_all(x)` | 行優先の最初の座標を `std::optional` で、全座標を `std::vector` で返す。 |
| `count(x)` / `replace(from,to)` | 出現数を数える・全出現を置換する。 |
| `rotations()` / `symmetries()` | 反時計回りの 0・90・180・270 度の順。`symmetries` は左右反転したものの同じ 4 回転を続けて返す。 |
| `unique_symmetries()` | `symmetries()` の出現順を保って重複を取り除く。 |
| `is_rotation_equal(other)` / `is_symmetry_equal(other)` | 回転、または回転と反転を許して一致するか判定。 |
| `canonical()` | 8 対称変換の中で、高さ・幅・行優先の内容の順に比較して最小のグリッドを返す。順序比較可能な要素型が必要。 |

```cpp
Grid<char> shape({"......", "..###.", "...#..", "....#."});
GridRect box = *shape.bounding_box('#');  // top=1, bottom=4, left=2, right=5
Grid<char> core = shape.trimmed('.');     // "###", ".#.", "..#"
```

`subgrid`、`pad`、`trim`、`trimmed` の結果では左上を新たな原点とし、座標追跡とオフセットを初期化します。`==` は寸法と要素の一致を判定します。`<` は `canonical` と同じ順序を使います。図形の平行移動を許した比較には両方を `trim` してから対称性を比較します。切り出しと余白追加は出力の行数とマス数、検索・形状判定は入力の行数とマス数に比例します。対称性の操作は最大 8 通りを調べ、時間は $O(1+H+W+HW)$ です。

## Verify と回帰テスト

- 多始点の `bfs`: AtCoder ABC383 C（`tests/verify/array_tools/abc383_c.test.cpp`）
- `trim` と `is_rotation_equal`: AtCoder ABC218 C（`tests/verify/grid/abc218_c.test.cpp`）
- 探索・連結成分・塗りつぶし: `tests/grid_search.cpp`（全点対の最短距離、経路の費用、経路数、成分の面積・周長・外接長方形を独立した計算と比較）
