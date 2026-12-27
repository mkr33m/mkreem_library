---
title: TreeImos
documentation_of: //Graph/TreeImos.hpp
---

## 概要

木の上の経路に値を足す操作を先にすべて受け取り、最後に各頂点と各辺の合計を一括で求めます。「経路 $u$–$v$ 上の頂点（または辺）すべてに $x$ を足す」を $Q$ 回行ったあとの値を、前処理後に $O(N+Q)$ 時間で得られます。`add_path` で経路を追加し、`vertex_values` または `edge_values` で結果を取り出します。

| 状況 | 使うもの |
| --- | --- |
| 経路への加算をすべて先に集め、最後に頂点・辺ごとの合計だけが欲しい | `TreeImos` |
| 更新と照会を頻繁に交互に行う | [HeavyLightLazy](https://mkr33m.github.io/mkreem_library/Graph/HeavyLightLazy.hpp.html) |
| 1 つの経路について LCA だけが欲しい | [StaticLCA](https://mkr33m.github.io/mkreem_library/Graph/LCA.hpp.html) |
| 1 つの経路について LCA に加えて距離も欲しい | [LCA](https://mkr33m.github.io/mkreem_library/Graph/LCA.hpp.html) クラス |

途中の時点の値も、取得系の操作で各 $O(N)$ 時間で全件取り出せ、その後に経路を追加できます。ただし 1 回の取得が $O(N)$ なので、更新と照会を頻繁に交互に行う問題には `HeavyLightLazy` が適します。

木は [Tree](https://mkr33m.github.io/mkreem_library/Graph/Tree.hpp.html) を `build()` または `read` 系で構築して渡します。内部で `StaticLCA` を使うので、`add_path` は $O(1)$ 時間です。親から子への有向木でも、経路は向きを無視して数えます。

## 使用例

次の木に経路を足します。根は $3$ で、辺 ID は追加順に $0$（頂点 1–2）、$1$（3–4）、$2$（0–1）、$3$（1–3）です。頂点 $3$ の子は $4$ と $1$、頂点 $1$ の子は $2$ と $0$ です。

```cpp
#include <iostream>
#include <vector>
#include "Graph/TreeImos.hpp"

void print(const char* name, const std::vector<long long>& a) {
    std::cout << name << ":";
    for (long long x : a) std::cout << ' ' << x;
    std::cout << '\n';
}

int main() {
    Tree<> tree(5, 3);    // 根は 3
    tree.add_edge(1, 2);  // 辺 ID 0
    tree.add_edge(3, 4);  // 辺 ID 1
    tree.add_edge(0, 1);  // 辺 ID 2
    tree.add_edge(1, 3);  // 辺 ID 3
    tree.build();

    TreeImos<> imos(tree);    // T = long long, W = int
    imos.add_path(2, 4);      // 2-1-3-4 に +1
    imos.add_path(0, 2, -2);  // 0-1-2 に -2
    imos.add_path(3, 3, 5);   // 頂点 3 だけに +5

    auto [vertices, edges] = imos.build();
    print("vertices", vertices);  // vertices: -2 -1 -1 6 1
    print("edges", edges);        // edges: -1 1 -2 1

    imos.clear();                       // 加算を消す。木の前処理は残る。
    imos.add_walk({0, 2, 2, 1, 4});     // 0->2, 2->2, 2->1, 1->4 の 4 経路
    print("vertices", imos.vertex_values());  // vertices: 1 3 3 1 1
    print("edges", imos.edge_values());        // edges: 2 1 1 1
}
```

1 回目の結果は、頂点 $0,\dots,4$ が $-2,-1,-1,6,1$、辺 ID $0,\dots,3$ が $-1,1,-2,1$ です。たとえば頂点 $1$ は $+1$ と $-2$ の 2 本の経路に含まれて $-1$、辺 ID 0（$1$–$2$）も同じ 2 本に含まれて $-1$ です。

`add_walk` では頂点 $2$ が 3 経路（$0\to2$、$2\to2$、$2\to1$）に現れるので $3$ になります。中継点は、前後の経路で 1 回ずつ数えます。辺 ID 0（1–2）は $0\to2$ と $2\to1$ の 2 経路が通るので $2$ です。

## 操作早見表

$N$ は頂点数です。頂点番号は $[0,N)$、`x` の既定値は `T(1)` です。

| 操作 | 内容 |
| --- | --- |
| `TreeImos<T, W> imos(tree)` | 構築済みの `Tree<W>` を借りて作る。 |
| `size()` | 頂点数 $N$。 |
| `add_path(u, v, x)` | `u`–`v` の経路の頂点と辺に `x` を足す。両端を含み、`u == v` なら頂点だけ。 |
| `add_path_with_lca(u, v, w, x)` | `add_path` と同じ。`w` に `u`, `v` の LCA を渡して LCA の計算を省く。 |
| `add_walk(vs, x)` | `vs` の連続する各 2 点に `add_path(vs[i], vs[i+1], x)`。長さ 0, 1 は何もしない。 |
| `vertex_values()` | 頂点ごとの合計を、長さ $N$ の `std::vector<T>` で返す。 |
| `edge_values()` | 辺 ID（追加順）ごとの合計を、長さ $N-1$ で返す。 |
| `edge_values_by_child()` | 親辺の合計を子の頂点番号で引く、長さ $N$ の列。根は $0$。 |
| `build()` | `{vertex_values(), edge_values()}` の `std::pair` を、1 回の集計で返す。 |
| `clear()` | 加算をすべて消す。木の前処理は残す。 |

取得系の 4 つは `const` で、内部の差分を変えません。呼んだあとにも `add_path` を続けられ、再び取得すれば新しい合計になります。頂点と辺の両方が要るときは、`vertex_values` と `edge_values` を別々に呼ぶより `build` のほうが速くなります。

## 仕様

```cpp
template<class T = long long, class W = int>
class TreeImos;

explicit TreeImos(const Tree<W>& tree);
TreeImos(const Tree<W>&&) = delete;

int size() const;
void clear();
void add_path(int u, int v, T x = T(1));
void add_path_with_lca(int u, int v, int w, T x = T(1));
void add_walk(const std::vector<int>& vs, T x = T(1));
std::vector<T> vertex_values() const;
std::vector<T> edge_values() const;
std::vector<T> edge_values_by_child() const;
std::pair<std::vector<T>, std::vector<T>> build() const;
```

`T` は経路に足す値の型、`W` は木の辺の重みの型で、互いに独立です。重みは使いません。`TreeImos imos(tree);` と書くと `T` は `long long` になり、`W` は木から推論されます。

### 前提と制約

- **木**: `tree` は `build()` または `read` で構築した、非空の根付き木です。全頂点が根から到達でき、辺数は $N-1$ です（辺数は `assert` で検出）。構築前の木は `StaticLCA` の構築で `assert` に当たります。有向木は、根から外向きの辺を持つ（親から子へ）ものに限ります。
- **借用**: 木をコピーせず参照します。`TreeImos` が生きている間は木を破棄・更新・ムーブしないでください。一時オブジェクトの木は、削除されたコンストラクタによりコンパイルエラーになります。
- **根**: 経路の LCA は、木の構築時の根に対して決まります。`add_path_with_lca` の `w` には、その根での `u`, `v` の真の LCA を渡します。違う頂点を渡しても範囲外でなければ検出されず、結果が壊れます。
- **加算の型**: `T{}` が零元で、`+=` と `-=` を使える加法可換群が必要です。`bool` は `static_assert` で拒否します。`T(1)` は既定の `x` を使う呼び出しにだけ必要です。
- **オーバーフロー**: 整数型では、内部の演算（`ends_`・`tops_` と集計中の和・差分）を符号なし整数で行い、途中で `T` の範囲を超えても折り返して打ち消し合います。そのため、頂点・辺の最終結果が `T` に収まれば正しい値になります。結果が `T` に収まらない問題では使えません。`__int128` は対応する符号なし型を使います。集計中の一時配列は `std::vector<T>` で、`accumulate_edges` と `include_tops` が計算結果を一時配列に書き戻すたびに、符号なしから `T` への変換が行われます。C++17 では範囲外の値の符号付き整数への変換は処理系定義なので、GCC/Clang の下位ビットをそのまま取る変換を前提にしています。
- **頂点番号**: 範囲外は `assert` で検出します。`add_walk` は、2 点以上のときだけ全要素を検査します。

### 結果の並び

- `vertex_values()[v]`: 頂点 `v` を含む経路に足した値の合計。
- `edge_values()[i]`: 辺 ID `i` を通る経路に足した値の合計。辺 ID は `add_edge` を呼んだ順、または `read` で読んだ順です。
- `edge_values_by_child()[v]`: `v` とその親を結ぶ辺の合計。辺 ID ではなく子の頂点番号で引き、根には辺がないので $0$ です。

### add_walk の中継点

`add_walk({a, b, c})` は `add_path(a, b)` と `add_path(b, c)` と等価です。したがって `b` は 2 本の経路に含まれ、頂点の合計では `x` が 2 回足されます。「通った頂点を 1 回ずつ数える」用途では、中継点の分を別に引いてください。辺は、同じ辺を通った経路の本数ぶん数えます。

## 計算量

$M=\lceil(N-1)/64\rceil$ とします。構築では、まず `StaticLCA` が木の形に応じた前処理を行います（詳細は [StaticLCA](https://mkr33m.github.io/mkreem_library/Graph/LCA.hpp.html) の「前処理と補助領域」）。

| 木の形 | `StaticLCA` の前処理の時間 | `StaticLCA` の補助領域 |
| --- | --- | --- |
| 根が端点のパス | $O(1)$ | $O(1)$ |
| 高さ 2 以下（根が端のパスを除く） | $O(N)$ | $O(1)$ |
| 一般形 | $O(N+M\log(M+1))$ | $O(N+M\log(M+1))$ |

これとは別に、どの形でも `TreeImos` 自身の配列（`ends_`, `tops_`）の確保と、根・親番号の判定に $O(N)$ 時間・$O(N)$ 領域が必要です。したがって構築は、根が端のパスや高さ 2 以下でも $O(N)$ 時間・領域で、一般形では $O(N+M\log(M+1))$ 時間・領域です。

| 操作 | 時間 |
| --- | --- |
| `add_path`, `add_path_with_lca` | $O(1)$ |
| `add_walk(vs)` | $O(\lvert vs\rvert)$ |
| `vertex_values`, `edge_values`, `edge_values_by_child`, `build` | $O(N)$ 時間、結果に $O(N)$ の領域 |
| `clear` | $O(N)$ |

経路を $Q$ 本（`add_walk` は経路 1 本ずつに数える）足して 1 回集計すると、構築後は $O(N+Q)$ 時間です。

## 仕組み

一般の木での考え方です。頂点 $v$ の部分木について、2 つの量を考えます。

- $A_v$: 部分木にある端点に足した値の合計（`ends_` の部分木和）。
- $B_v$: LCA が部分木にある経路に足した値の合計（`tops_` の部分木和）。

各経路は端点 2 つにそれぞれ $x$ を足し、LCA に $x$ を足します。部分木に両端がある経路は $A_v$ に $2x$、$B_v$ に $x$ を足すので、$A_v-2B_v$ では $0$ になります。片端だけが部分木にある経路は、LCA が $v$ の真の祖先なので $A_v$ に $x$ を足し、$B_v$ には足しません。これがちょうど $v$ の親辺を通る経路です。したがって、親辺の合計は $A_v-2B_v$ です。

頂点 $v$ を通る経路は、親辺を通るものと、LCA が $v$ のものに分かれます。前者は上の値で、後者は LCA を $v$ として足した値の合計、つまり `tops_[v]`（部分木和でない元の値）です。よって頂点の合計は、親辺の合計に `tops_[v]` を足したものになります。根は親辺がないので、$0$ に `tops_[root]` を足します。

実装は、差分 `ends_[v] - 2 * tops_[v]` を、DFS 順の逆に子から親へ足し込んで部分木和にします。親番号が常に子番号より小さい木では、頂点番号の降順で足し込みます。根が中心の星形（根が全頂点に隣接する木）は、足し込みを省いて根の隣接リストだけを読みます。最後に、親辺の値を辺 ID の位置へ並べ替えると `edge_values` になります。

LCA は `StaticLCA` が求めます。根が中心の星形では、同一点なら自分自身、そうでなければ根です。

### 番号順の鎖の特例

星形を除き、根から $0,1,\dots,N-1$ の順に並ぶ鎖（`numbered_path_`）では、経路の端点のうち浅い方（番号が小さい方）が LCA と一致します。そこで $A_v-2B_v$ の中で浅い端点と LCA を相殺し、深い端点にだけ `ends_`、浅い端点に `tops_` を足します。経路の追加は 2 か所の加算で済みます。集計は、深い方から $\mathrm{ends}_i-\mathrm{tops}_i$ を累積するだけで親辺の合計が得られます。`add_walk` などもこの特例を使います。公開 API は変わりません。

## Verify

- AtCoder ABC222 E（`tests/verify/tree_imos/abc222_e.test.cpp`）: `add_walk` で訪問列の各辺の通過回数を数え、`edge_values` で取り出します。
- AtCoder ABC368 D（`tests/verify/tree_imos/abc368_d.test.cpp`）: 指定した頂点を順に結ぶ経路を `add_path` で足し、`vertex_values` が正の頂点を数えます。
- 回帰テスト: `tests/tree_imos.cpp`（具体例、頂点数 1, 2, 3, 6, 13, 64, 65, 66, 130, 257 の無作為な木での素朴な 1 辺ずつの加算との照合、`signed char`・`int`・`long long`・`unsigned long long`・`__int128` の極値、自作の加法群、頂点数 150000 のパス）。
