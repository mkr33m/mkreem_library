---
title: OfflineDynamicConnectivity
documentation_of: //Graph/OfflineDynamicConnectivity.hpp
---

## 概要

無向（多重）グラフに、辺の追加・削除と頂点の値の加算を繰り返しながら、途中の連結判定、成分のサイズ、成分の数、成分の値の和を答えます。全ての操作を先に登録しておき、`solve()` で全問い合わせの答えをまとめて求めるオフライン処理です。頂点は $0$ 始まりです。C++17 以降で使えます。

使い方は、操作と問い合わせを入力の順に呼ぶだけです。問い合わせの関数は、登録した順に $0, 1, 2, \dots$ の番号を返し、`solve()` の戻り値の同じ添字にその答えが入ります。

| やりたいこと | 使うもの |
| --- | --- |
| 辺の削除もある。問い合わせの答えは最後にまとめて求めてよい | `OfflineDynamicConnectivity`（このページ） |
| 辺は足すだけ | [UnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/UnionFind.hpp.html) |
| 併合を新しい順に取り消す。辺の出入りが DFS の順になっている | [RollbackUnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/RollbackUnionFind.hpp.html) |

## 使用例

```cpp
#include <iostream>
#include <vector>
#include "Graph/OfflineDynamicConnectivity.hpp"

int main() {
    std::vector<long long> a = {5, 1, 2, 10};  // 頂点 0..3 の初期値
    OfflineDynamicConnectivity dc(a);

    dc.add_edge(0, 1);
    dc.query(0, 2);               // 答え 0: 0 と 2 は非連結
    dc.query_sum(0);              // 答え 6: 成分 {0, 1} の 5 + 1
    dc.add_edge(1, 2);
    dc.add_edge(1, 2);            // 多重辺。2 本目
    dc.query(0, 2);               // 答え 1: 連結
    dc.remove_edge(2, 1);         // 向きは問わず 1 本だけ消える。1 本残る
    dc.query_size(2);             // 答え 3: 成分 {0, 1, 2}
    dc.remove_edge(1, 2);         // 最後の 1 本。以降は 1 と 2 が切れる
    dc.add_value(2, 100);         // 以降、頂点 2 の値は 102
    dc.query_sum(2);              // 答え 102: 成分 {2}
    dc.query_component_count();   // 答え 3: {0, 1}、{2}、{3}

    std::vector<long long> ans = dc.solve();
    // ans == {0, 6, 1, 3, 102, 3}。問い合わせを登録した順
    std::cout << ans[1] << ' ' << ans[4] << '\n';  // 6 102
}
```

値を使わない場合は、頂点数だけを渡します。`for_each_query` を使うと、各問い合わせの時点の Union-Find を直接調べられます。

```cpp
#include <iostream>
#include "Graph/OfflineDynamicConnectivity.hpp"

int main() {
    OfflineDynamicConnectivity g(4);
    g.add_edge(0, 1);
    g.query_component_count();    // 成分 {0, 1}、{2}、{3}
    g.add_edge(2, 3);
    g.query_component_count();    // {0, 1}、{2, 3}
    g.remove_edge(0, 1);
    g.query_component_count();    // {0}、{1}、{2, 3}
    // g.solve() == {3, 2, 3}

    g.for_each_query([&](int i, const RollbackUnionFind& uf) {
        std::cout << i << ' ' << uf.size(0) << ' ' << uf.same(2, 3) << '\n';
    });
    // 0 2 0
    // 1 2 1
    // 2 1 1
}
```

## 操作早見表

$N$ は頂点数、$Q$ は登録した問い合わせの数、$K$ は辺の存在区間の数と `add_value` の回数の和です（詳しくは「計算量」）。

| 操作 | 内容 | 時間 |
| --- | --- | --- |
| `OfflineDynamicConnectivity(n)` | 頂点 $n$ 個、値は全て $0$。`n` の既定は $0$ | $O(1)$ |
| `OfflineDynamicConnectivity(values)` | 頂点 `values.size()` 個、`values` を初期値にする | $O(N)$ |
| `vertex_count()` / `query_count()` | 頂点数 / これまでに登録した問い合わせの数 | $O(1)$ |
| `add_edge(u, v)` | `u` と `v` を結ぶ辺を 1 本加える | 期待 $O(1)$ |
| `remove_edge(u, v)` | `u` と `v` を結ぶ辺を 1 本消す。なければ何もせず `false` | 期待 $O(1)$ |
| `add_value(v, delta)` | 頂点 `v` の値に `delta` を加える | 償却 $O(1)$ |
| `query(u, v)` | `u` と `v` が連結なら $1$、そうでなければ $0$ | 償却 $O(1)$ |
| `query_size(v)` | `v` を含む成分の頂点数 | 償却 $O(1)$ |
| `query_component_count()` | 成分の数 | 償却 $O(1)$ |
| `query_sum(v)` | `v` を含む成分の、頂点の値の和 | 償却 $O(1)$ |
| `solve()` | 全問い合わせの答えを、登録順に並べて返す | $O(N+Q\log (N+2)+K\log (Q+1)\log (N+2))$ |
| `for_each_query(visit)` | 各問い合わせの時点の `RollbackUnionFind` を `visit` に渡す | `solve()` と同じ。`visit` の実行時間は別に加わる |

## 仕様

```cpp
template <class Sum = long long>
class OfflineDynamicConnectivity {
public:
    explicit OfflineDynamicConnectivity(int n = 0);
    explicit OfflineDynamicConnectivity(std::vector<Sum> values);
    int vertex_count() const;
    int query_count() const;

    void add_edge(int u, int v);
    bool remove_edge(int u, int v);
    void add_value(int v, Sum delta);

    int query(int u, int v);
    int query_size(int v);
    int query_component_count();
    int query_sum(int v);

    std::vector<Sum> solve() const;
    template <class Visit>
    void for_each_query(Visit&& visit) const;
};
```

`Sum` は答えの型で、頂点の値の型でもあります。既定は `long long` です。`OfflineDynamicConnectivity dc(n)` と書くと `Sum` は `long long` になり、`std::vector<T>` を渡すと `T` になります。`OfflineDynamicConnectivity<int> dc(n)` のように明示もできます。

### 時刻の考え方

時刻は、問い合わせを登録するたびに $1$ 進みます。辺の追加・削除と値の加算は、呼んだ時点で登録済みの問い合わせの後ろから有効になります。つまり、操作は、それより後に登録した問い合わせにだけ影響します。二つの問い合わせの間にした操作は、全て終えた状態が次の問い合わせに反映されます。問い合わせを挟まずに追加して消した辺は、何にも影響しません。

### 辺

- `add_edge(u, v)` は無向辺を 1 本足します。`u` と `v` の順は区別しません。同じ辺を複数回足すと多重辺になり、本数を数えます。`u == v` の自己ループも受け付けますが、連結性には影響しません。
- `remove_edge(u, v)` は、同じ辺を 1 本だけ消して `true` を返します。その時点で辺がなければ何もせず `false` を返します。多重辺は 1 本ずつ消え、1 本でも残っていれば `u` と `v` は辺でつながったままです。`u` と `v` の順は問いません。
- 消さずに残した辺は、最後の問い合わせまで存在し続けます。

### 頂点の値

- 初期値は、`OfflineDynamicConnectivity(values)` で渡した `values` です。`OfflineDynamicConnectivity(n)` では全て $0$ です。
- `add_value(v, delta)` は、以降の問い合わせで頂点 `v` の値が `delta` だけ大きくなるようにします。加算は累積し、取り消しや代入はありません。値を置き換えたいときは、差を足します。
- 値は `query_sum` でだけ使われます。`query_sum` を一度も登録しなければ、値の処理はしません。

### 問い合わせ

`query`、`query_size`、`query_component_count`、`query_sum` は、問い合わせを登録して番号（$0$ から数えた登録順）を返します。登録時点のグラフに対する答えが、`solve()` の同じ添字に入ります。

| 関数 | 答え |
| --- | --- |
| `query(u, v)` | 連結なら $1$、そうでなければ $0$（`Sum` に変換した値） |
| `query_size(v)` | `v` を含む成分の頂点数 |
| `query_component_count()` | 頂点全体の成分数。頂点が $0$ 個なら $0$ |
| `query_sum(v)` | `v` を含む成分の、初期値と `add_value` の合計 |

### `solve` と `for_each_query`

- `solve()` は `const` で、何度でも呼べます。途中で呼んでも、その後の操作や、次の `solve()` の結果には影響しません。あとから足した操作は、それより前の問い合わせの答えを変えません。呼ぶたびに最初から計算し直し、登録済みの全問い合わせの答えを返します。問い合わせが一つもなければ空です。
- `for_each_query(visit)` は、問い合わせを登録した順に、`visit(番号, uf)` を呼びます。`uf` は、その問い合わせの時点の辺を全て足した `const RollbackUnionFind&` で、`same`、`size`、`root`、`component_count` などを呼べます。`visit` が返った後は使えません。頂点の値は反映されません。`query_sum` の答えが欲しいときは `solve()` を使います。

## 計算量と注意点

- 辺が存在する期間を、問い合わせの番号を並べた時間軸の区間とみなします。時間軸のセグメント木で、区間を $O(\log (Q+1))$ 個のノードに分けて辺を載せます。最後まで残る辺は、末尾の余白まで延ばして分割数を減らします。木を深さ優先で下りながら、そのノードの辺を [RollbackUnionFind](https://mkr33m.github.io/mkreem_library/DataStructure/RollbackUnionFind.hpp.html) に足し、葉で答え、戻るときに取り消します。
- $K$ は、辺の存在区間の数と `add_value` の回数の和です。多重辺は、本数が $0$ になるまでを 1 本の辺の区間とみなすので、$K$ は `add_edge` と `add_value` の呼び出し回数以下です。併合 1 回は、経路圧縮をしない Union-Find なので $O(\log (N+2))$ です。$N=0$ でも成分数の問い合わせは登録できるので、対数の中は $N+2$ にしています。1 回の `solve()` の時間は $O(N+Q\log (N+2)+K\log (Q+1)\log (N+2))$、空間は $O(1+N+Q+K\log (Q+2))$ です。`solve()` を呼ぶたびに同じだけかかります。`for_each_query` では、これに `visit` の実行時間を別に加えます。
- `Sum` は、デフォルト構築でき、`bool` と `int` から作れて、`+=` が使える型にします。成分の値の和を使うときは、頂点の値、途中の和、答えの全てが `Sum` に収まるようにしてください。桁あふれは検査しません。
- 頂点番号の範囲は `assert` で検査するだけです（`NDEBUG` では検査しません）。
- 頂点数が負、頂点数・問い合わせ数・加算の回数が `int` に収まらない、同じ辺の本数が `int` に収まらないときは `std::length_error` を送出します。
- 辺の追加と削除は、`std::unordered_map` を使うので期待時間です。

## Verify

- Library Checker [Dynamic Graph Vertex Add Component Sum](https://judge.yosupo.jp/problem/dynamic_graph_vertex_add_component_sum): `tests/verify/connectivity_geometry/dynamic_graph_vertex_add_component_sum.test.cpp`。初期値を `std::vector<long long>` で渡し、`add_edge`、`remove_edge`、`add_value`、`query_sum` を入力の順に呼んで、最後に `solve()` の答えを出力します。
- 単体テスト: `tests/connectivity_geometry.cpp`。乱数の操作列（多重辺、向きを逆にした `remove_edge`、頂点の値の加算、全種類の問い合わせ）を、問い合わせのたびに幅優先探索で成分を求める素朴な実装と比べます。途中の `solve()` と `solve()` の再実行、`query_sum` を使わない場合、`for_each_query` の呼び出し順と成分数、頂点数 $0$ の場合も確認します。
