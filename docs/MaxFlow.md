---
title: MaxFlow
documentation_of: //Graph/MaxFlow.hpp
---

## 概要

有向グラフの最大流を Dinic 法で求め、同じ構造から最小カットも取り出します。ACL の `atcoder::mf_graph` に相当するクラスです。容量の型 `Cap` は整数型（既定は `long long`）、頂点は $0$ 始まりで、自己ループと多重辺も追加できます。

| やりたいこと | 使うもの |
| --- | --- |
| 最大流量 | `flow(s, t)` |
| 流量に上限を付けて止める、続きを流す | `flow(s, t, limit)` を繰り返し呼ぶ |
| 各辺に流れた量 | `get_edge(i).flow`、`edges()` |
| 最小カットの始点側の頂点集合 | `min_cut(s)` |
| 最小カットを構成する辺の番号 | `cut_edges(s)` |
| 容量を変えて続きを流す、流量を消して求め直す | `change_edge`、`reset` |

`add_edge`、`get_edge`、`edges`、`change_edge`、`flow`、`min_cut` は `mf_graph` と同じ名前・同じ意味です。`size`、`edge_count`、`reserve`、`add_undirected_edge`、`reset`、`cut_edges` はこのクラスだけにあります。`add_edge` の容量は省略でき、省略すると $1$ です。

二部マッチングの大きさと組だけが目的なら、専用の [BipartiteMatching](BipartiteMatching.hpp.html) も使えます。容量が一般の網や、最小カットを使う問題には `MaxFlow` を使います。

## 使用例

`#include "Graph/MaxFlow.hpp"` で使えます。次の例は、4 頂点の網で、流量の上限と再開、辺ごとの流量、最小カットを確かめます。この網の最大流量は $4$ で、最小カットは、始点側が頂点 0 と 1 だけの 1 通りだけです。

```cpp
#include <cassert>
#include <vector>

#include "Graph/MaxFlow.hpp"

int main() {
    // 頂点 0..3、始点 0、終点 3。辺の番号は追加順に 0, 1, 2, 3
    MaxFlow<> g(4);
    g.add_edge(0, 1, 3);  // 辺 0
    g.add_edge(0, 2, 2);  // 辺 1
    g.add_edge(1, 3, 2);  // 辺 2
    g.add_edge(2, 3, 3);  // 辺 3

    // 上限を付けて止め、あとで続きを流す。返り値は呼び出しごとの増加量
    const long long first = g.flow(0, 3, 3);  // 3
    const bool reach = g.min_cut(0)[3];       // true。まだ増やせるので、これは最小カットではない
    const long long rest = g.flow(0, 3);      // 1（合計 4）
    const long long none = g.flow(0, 3);      // 0（これ以上は増やせない）
    assert(first == 3 && reach && rest == 1 && none == 0);

    // 辺ごとの流量。この網では、最大流の流れ方が 1 通りに決まる
    const auto e = g.get_edge(2);  // 1→3
    assert(e.from == 1 && e.to == 3 && e.cap == 2 && e.flow == 2);
    const auto es = g.edges();     // 追加順。es[i] は get_edge(i) と同じ
    assert(es.size() == 4 && es[0].cap == 3 && es[0].flow == 2);

    // 流し終えたあとの最小カット。始点側は {0, 1}、切れる辺は 0→2（辺 1）と 1→3（辺 2）
    const std::vector<bool> side = g.min_cut(0);
    const std::vector<int> cut = g.cut_edges(0);
    assert((side == std::vector<bool>{true, true, false, false}));
    assert((cut == std::vector<int>{1, 2}));  // 容量の和 2 + 2 = 4 は最大流量に等しい
}
```

容量の変更や辺の追加のあとは、同じ始点と終点なら続きを流せます。`reset` のあとは流量が $0$ に戻るので、ゼロから求め直します。

```cpp
#include <cassert>

#include "Graph/MaxFlow.hpp"

int main() {
    MaxFlow<> g(4);
    g.add_edge(0, 1, 3);  // 辺 0
    g.add_edge(0, 2, 2);  // 辺 1
    g.add_edge(1, 3, 2);  // 辺 2
    g.add_edge(2, 3, 3);  // 辺 3
    const long long a = g.flow(0, 3);  // 4

    // 辺 2 の容量を 2 から 4 に増やす。流量は今のままにして、保存則を崩さない
    g.change_edge(2, 4, g.get_edge(2).flow);
    const long long b = g.flow(0, 3);  // 1（辺 0 の残りの容量の分だけ増える）

    // 辺を足しても続きから流せる。容量を省略すると 1
    const int id = g.add_edge(0, 3);   // 辺 4
    const long long c = g.flow(0, 3);  // 1

    // reset は容量と辺の番号を残し、流量だけを 0 に戻す
    g.reset();
    const bool cleared = g.get_edge(4).cap == 1 && g.get_edge(4).flow == 0;
    const long long d = g.flow(0, 3);  // 6（最初から求め直した最大流量）
    assert(a == 4 && b == 1 && id == 4 && c == 1 && cleared && d == 6);
}
```

## API 早見表

$n$ は頂点数、$m$ は辺数です（`add_undirected_edge` は 2 本と数えます）。`size`、`edge_count`、`get_edge`、`edges` は `const` で、ほかは `const` ではありません。

| API | 返り値 | 内容 | 時間 |
| --- | --- | --- | --- |
| `MaxFlow<Cap>` | | 容量の型は `Cap`。省略すると `long long` | |
| `MaxFlow()`、`MaxFlow(n)` | | 頂点 $0, \dots, n-1$、辺なし。引数なしは $n = 0$。$n \ge 0$ | $O(n)$ |
| `size()` | `int` | 頂点数 $n$ | $O(1)$ |
| `edge_count()` | `int` | これまでに追加した辺の本数 | $O(1)$ |
| `reserve(m)` | | 辺が合計 $m$ 本になるまでの領域を先に確保する。辺が $m$ 本以上あれば何もしない。$m \ge 0$ | $O(m)$ |
| `add_edge(from, to, cap = 1)` | `int` | 辺 `from`→`to` を追加し、番号を返す。番号は追加順に $0, 1, 2, \dots$。$\mathrm{cap} \ge 0$ | 償却 $O(1)$ |
| `add_undirected_edge(u, v, cap = 1)` | `std::pair<int, int>` | `add_edge(u, v, cap)` と `add_edge(v, u, cap)` を続けて呼び、2 つの番号 `(id, id + 1)` を返す | 償却 $O(1)$ |
| `get_edge(i)` | `MaxFlow<Cap>::edge` | 辺 $i$ の `from`、`to`、`cap`（容量）、`flow`（現在の流量） | $O(1)$ |
| `edges()` | `std::vector<edge>` | 全辺。追加順 | $O(m)$ |
| `change_edge(i, new_cap, new_flow)` | | 辺 $i$ の容量と流量を上書きする。`0 <= new_flow <= new_cap` が必要。保存則は直さない | $O(1)$ |
| `reset()` | | 容量と番号はそのままで、全辺の流量を $0$ にする | $O(m)$ |
| `flow(s, t)` | `Cap` | `flow(s, t, 上限なし)` と同じ | 下の「計算量」 |
| `flow(s, t, limit)` | `Cap` | 今の流れの続きから、$s$ から $t$ へ最大 `limit` まで増やす。返り値は今回増やした量。$s \ne t$ | 下の「計算量」 |
| `min_cut(s)` | `std::vector<bool>` | 今の残余グラフで $s$ から辿れる頂点が `true`。長さ $n$ | $O(n+m)$ |
| `cut_edges(s)` | `std::vector<int>` | `min_cut(s)` の `true` の側から外へ出る、容量が正の辺の番号。追加順 | $O(n+m)$ |

`edge` は `int from, to;` と `Cap cap, flow;` を持つ構造体です。

既定値は次のとおりです。

| 項目 | 既定値 |
| --- | --- |
| `Cap` | `long long` |
| `MaxFlow()` の頂点数 | $0$ |
| `add_edge`、`add_undirected_edge` の `cap` | $1$ |
| `flow(s, t)` の上限 | `std::numeric_limits<Cap>::max()` |

範囲外の頂点・辺の番号や、$s = t$、負の容量を渡すと `assert` で止まります。`NDEBUG` を定義すると検査されず、動作は保証されません。頂点数と辺数は `int` に収まる必要があります。

## 仕様と注意

### 辺と番号

- 辺の番号は `add_edge` が返す値で、$0$ から追加順に振られます。`get_edge`、`change_edge`、`edges()` の添字、`cut_edges` が返す番号と共通で、`flow` や `reset` をはさんでも変わりません。
- 自己ループ、多重辺、容量 $0$ の辺も追加できます。多重辺はまとめられず、別々の番号を持ちます。自己ループは流れに影響しません。容量と、`change_edge` で設定した流量は `get_edge` で取得できます。容量 $0$ の辺は何も流さず、`cut_edges` にも出ません。
- `add_undirected_edge(u, v, cap)` は、`u`→`v` と `v`→`u` を、どちらも容量 `cap` の独立した 2 本の辺として追加します。流量も向きごとに別々で、`get_edge(id).flow` と `get_edge(id + 1).flow` に入ります。正味の流れが必要なら、その差を取ります。`cut_edges` に載るのは、始点側から外へ出る向きの 1 本だけです。
- 辺数が分かっているなら、追加の前に `reserve` を呼ぶと、追加の途中で内部の配列が再確保されません。確保した領域が効くのは、次に追加分を内部の配列にまとめるまでです。

### flow と続き

- $0 \le s, t < n$、$s \ne t$ です。$t$ に届かなければ $0$ を返します。
- 流量は辺に残るので、`flow` を続けて呼ぶと続きから増やします。返り値は今回増えた量で、全体の流量ではありません。途中で辺の追加や容量の増加をはさんでも、同じ $s$、$t$ なら返り値の合計が全体の流量です（初期の流量が $0$ の場合。`reset` のあとはゼロから求め直します）。
- `limit` を超えては流しません。`limit` $\le 0$ なら何もせず $0$ を返し、$O(1)$ で内部の配列も構築しません。`limit` は省略すると `Cap` の最大値で、最大流量が `Cap` に収まらないときは、1 回の返り値がその最大値で止まります。続けて呼べば残りが返ります。複数回の返り値を足すときは、桁あふれに注意してください。
- 始点と終点を変えるときは、先に `reset()` を呼びます。前回の流量が残ったまま増流を探すので、たとえば辺 `0→1`（容量 $1$）だけの網で `flow(0, 1)` のあとに `flow(1, 0)` を呼ぶと、流れを取り消す形で $1$ が返ります。$1 \to 0$ の最大流量は $0$ です。

### change_edge と保存則

`change_edge(i, new_cap, new_flow)` は、辺 $i$ の容量と流量をそのまま上書きします。辺の両端で流入量と流出量が釣り合うこと（保存則）は検査せず、ほかの辺も直しません。

- 流量を今の値のまま容量だけ変えるなら、保存則は崩れません。`g.change_edge(i, new_cap, g.get_edge(i).flow)` の形で、`new_cap` は今の流量以上にします。
- 容量を今の流量より小さくしたいときは、`reset()` してから容量を直し、`flow` を求め直すのが簡単です。
- 流量を変えるなら、同じ変化を $s$ から $t$ の経路上のほかの辺にも反映して、$s$ と $t$ 以外の頂点で保存則を保ちます。保存則が崩れた状態からの `flow`、`min_cut`、`cut_edges` の結果は、最大流や最小カットとして使えません。
- 保存則を満たす流れを `change_edge` で与えてから、増流を始めることもできます。

### min_cut と cut_edges

- `min_cut(s)` は、残りの容量が正の向きだけを辿って $s$ から届く頂点を `true` にした、長さ $n$ の配列です。最大流が複数あっても同じ集合になり、$s$ 側が最小の最小カットに当たります。
- `flow(s, t)` を上限なしで呼び終えて、`min_cut(s)[t]` が `false` なら、`true` の頂点と残りの頂点が $s$-$t$ の最小カットです。カットの容量は、それまでに流した総量に等しくなります（初期の流量が $0$ の場合）。
- `min_cut(s)[t]` が `true` のとき、これは最小カットではありません。`limit` で止めた直後や、容量の増加・辺の追加で増流の余地が生まれたときがそうです。保存則を満たす流れで $t$ に届かなければ、`limit` で止めた場合でも最小カットです。
- `cut_edges(s)` は、`min_cut(s)` で `from` が `true`、`to` が `false`、かつ容量が正の辺の番号を、追加順に返します。最小カットになっているときは、その容量の和が最大流量です。
- `flow` の前に呼ぶこともできます。そのときは、容量が正の辺を辿って届く頂点が返ります。

## 二部マッチングと最大独立集合

左 $l$ 頂点、右 $r$ 頂点の二部グラフは、始点 $s$ から左へ、左から右へ（入力の辺）、右から終点 $t$ へ辺を張った網で扱えます。左の頂点 $u$ を頂点 $u$、右の頂点 $v$ を頂点 $l + v$、$s = l + r$、$t = s + 1$ とします。

- 最大マッチングの大きさは `flow(s, t)` です。$s$ から左、右から $t$ の辺の容量は $1$ にします。入力の辺を先に入力順で追加しておけば、辺の番号 $i$ が入力の $i$ 番目の辺で、`get_edge(i).flow` が $1$ の辺が選ばれた組です。
- 最大独立集合の大きさは、$l + r$ から最大マッチングを引いた値です。集合そのものは、入力の辺の容量を `l + r + 1` のように十分大きくした網で `min_cut(s)` を求め、左の頂点のうち `true` のものと、右の頂点のうち `false` のものを集めます。最大流のあとの `min_cut(s)` なら、入力の辺の容量がすべて $1$ でも使えます。始点側に届いた左の頂点 $u$ から右の頂点 $v$ への入力の辺は、未使用なら残りの容量が正なので $v$ に進めます。使用済みなら、$u$ へは始点から直接ではなく $v$ からの逆辺で届いているので、$v$ も始点側です。どちらでも相手の右の頂点は始点側に入り、集めた頂点どうしに辺はありません。例では説明のため、容量を大きくしています。

```cpp
#include <cassert>
#include <utility>
#include <vector>

#include "Graph/MaxFlow.hpp"

int main() {
    // 左 2 頂点、右 2 頂点。辺は (左, 右) = (0, 0), (0, 1), (1, 0)
    const int l = 2, r = 2;
    const int s = l + r, t = s + 1;  // 左 u は頂点 u、右 v は頂点 l + v
    const std::vector<std::pair<int, int>> input = { {0, 0}, {0, 1}, {1, 0} };

    MaxFlow<int> g(t + 1);
    for (auto [u, v] : input) g.add_edge(u, l + v, l + r + 1);  // 辺 0, 1, 2 は入力の順
    for (int u = 0; u < l; ++u) g.add_edge(s, u);               // 容量は省略して 1
    for (int v = 0; v < r; ++v) g.add_edge(l + v, t);

    const int matching = g.flow(s, t);  // 最大マッチングの大きさ
    std::vector<std::pair<int, int>> matched;
    for (int i = 0; i < int(input.size()); ++i) {
        if (g.get_edge(i).flow) matched.push_back(input[i]);  // 流れた辺が選ばれた組
    }

    const auto side = g.min_cut(s);
    std::vector<int> independent;  // 最大独立集合。左は u、右は l + v の番号
    for (int v = 0; v < l + r; ++v) {
        if (side[v] == (v < l)) independent.push_back(v);  // 左は始点側、右は終点側
    }

    assert(matching == 2);
    assert((matched == std::vector<std::pair<int, int>>{ {0, 1}, {1, 0} }));
    assert((independent == std::vector<int>{2, 3}));  // 右の 2 頂点。大きさは l + r - 2
}
```

この例の最大マッチングは $(0, 1)$ と $(1, 0)$ の 1 通りです。始点からの辺 2 本がどちらも流量いっぱいになるので、始点側は $s$ だけです。そのため、右の 2 頂点が独立集合として返ります。最大独立集合は 1 通りとは限りませんが、`min_cut` が返す集合は最大流の選び方によらず決まります。

## 計算量

$n$ を頂点数、$m$ を辺数（`add_undirected_edge` は 2 本）とします。

| 操作 | 時間 |
| --- | --- |
| `MaxFlow(n)` | $O(n)$ |
| `add_edge`、`add_undirected_edge` | 償却 $O(1)$ |
| `get_edge`、`change_edge` | $O(1)$ |
| `edges`、`reset` | $O(m)$ |
| `min_cut`、`cut_edges` | $O(n+m)$ |
| 辺を追加したあとの最初の `flow`、`min_cut`、`cut_edges` | 上に加えて、内部の配列の構築 $O(n+m)$ |
| `flow` | 一般の容量で $O(n + n^2 m)$ |

領域は全体で $O(n+m)$ です。`flow` の見積もりは、Dinic 法の最悪の場合です。

- `flow` は呼ぶたびに、$n$ に比例する作業領域を確保します。大きな網で、小さな流量を何度も流すと、1 回ごとに $O(n)$ かかります。
- 辺を 1 本足すたびに `flow` を呼ぶと、そのたびに内部の配列を $O(n+m)$ で作り直します。続きを流すときも、辺はまとめて追加してから呼びます。
- $m \ge 1$ で、すべての辺の容量が $1$ で（平行辺と自己ループも 1 本ずつ $m$ に数えます）、流量を `flow` だけで作るときは、増流の段階が $O(\sqrt{m})$ 回で、1 段階が $O(n+m)$ です。全体は $O((n+m)\sqrt{m})$ になります。始点から左、左から右、右から終点がすべて容量 $1$ の、二部マッチングの網はこの場合に当たります。この評価は単位容量の場合の 1 回分で、容量が一般のときの見積もりと領域は上の表のままです。

## 仕組み

Dinic 法です。残余グラフで $s$ から $t$ への最短距離を幅優先で求め、最短路だけを辿る層グラフで流せるだけ流す（ブロッキングフロー）ことを、$t$ に届かなくなるか上限に達するまで繰り返します。深さ優先の部分は明示的なスタックで行うので、頂点数の多い一本道でも再帰の深さで落ちません。幅優先は $s$ 側と $t$ 側の両方から、未展開の頂点が少ない側を 1 層ずつ広げ、両側がぶつかったところで止めます。

`flow` は、最初の探索の前に初期フローを作る最適化を試みます。始点と終点の次数がどちらも $8$ 以上で、両端の隣接先がすべて異なり、端点自身を含まず、始点から出る向きと終点へ入る向きの残余容量がどれも $1$ のときだけ働きます。このとき長さ $3$ の経路（始点→左→右→終点）だけを対象に、二部マッチングを貪欲に作り、空いている右の頂点までの距離を使って再割当します。走査量と反復回数に上限があり、全体で $O(n+m)$ です。組になった経路だけを残余グラフに反映し、残りは通常の双方向 Dinic で求めるので、一般の辺があっても、途中で打ち切っても結果は厳密です。

各辺は順辺と逆辺の 2 本で持ち、順辺に残りの容量、逆辺に流量を置きます。`add_edge` は辺を一旦ためておくだけで、辺を足したあとの最初の `flow`、`min_cut`、`cut_edges` が、頂点ごとに辺が連続する配列にまとめます。このとき既存の流量と辺の番号は引き継ぎます。`get_edge`、`edges`、`change_edge`、`reset` は、まとめる前でもあとでも使えます。

## テスト

- `tests/regression/max_flow.cpp`: 頂点 $2$〜$8$ 個、辺 $0$〜$44$ 本のランダムな網（自己ループ、多重辺、容量 $0$ を含む）$2000$ 通りで、始点側の頂点集合を全列挙して求めた最大流量と比べます。上限つきの `flow` と続き、辺ごとの流量の保存則、`min_cut` が流量から復元した残余グラフの到達集合と一致すること、`cut_edges` の番号と容量の和を確認します。`change_edge` と辺の追加のあとの続きや、`reset` のあとに始点と終点を入れ替えた求め直しも確認します。容量が `long long` と `unsigned long long` の最大値の場合や、頂点 $3 \times 10^5$ の一本道も確認します。初期フローの最適化向けに、始点と終点に付く辺だけ単位容量で、中央に左右をまたがない辺や中継頂点を含む任意の辺がある網 $1000$ 通りも、上限つきの続きと `reset` 後の求め直しを含めて確認します。
- Verify: AOJ GRL_6_A（`tests/verify/max_flow/GRL_6_A.test.cpp`）。`MaxFlow<long long>` で、始点 $0$、終点 $n-1$ の最大流量を求めます。
- Verify: Library Checker `bipartitematching`（`tests/verify/max_flow/bipartitematching.test.cpp`）。`MaxFlow<int>` で最大マッチングを求め、`get_edge(i).flow` で組を復元します。
- Verify: Library Checker `bipartite_independent_set`（`tests/verify/max_flow/bipartite_independent_set.test.cpp`）。`MaxFlow<int>` の `min_cut` から最大独立集合を作ります。
