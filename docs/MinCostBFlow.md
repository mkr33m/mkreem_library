---
title: MinCostBFlow
documentation_of: //Graph/MinCostBFlow.hpp
---

## 概要

各頂点に供給量・需要量があり、各辺に流量の下限・上限と単位流量あたりの費用がある流れのうち、総費用が最小のものを求めます（最小費用 b-flow）。頂点 $v$ の供給量を $b_v$（供給は正、需要は負）、辺 $e$ の流量を $f_e$、下限・上限・費用を $\ell_e, u_e, c_e$ として、次の条件のもとで $\sum_e c_e f_e$ を最小にします。

- すべての辺で $\ell_e \le f_e \le u_e$。
- すべての頂点 $v$ で、$v$ から出る辺の流量の合計から $v$ に入る辺の流量の合計を引いた値が $b_v$。

使い方は、`add_supply` / `add_demand` で供給・需要を、`add_edge(from, to, lower, upper, cost)` で辺を登録し、`solve()` を呼ぶだけです。`true` なら `cost()`（総費用）、`potential(v)`、各辺の `flow` が使えます。`false` なら条件を満たす流れがありません。費用は負でもよく、負閉路があっても解けます。下限・上限がどの辺にもあるので、費用が下に際限なく減ることはありません。

### MinCostFlow との使い分け

始点から終点へ流す問題は [MinCostFlow](https://mkr33m.github.io/mkreem_library/Graph/MinCostFlow.hpp.html) が向いています。次の場合はこのページの `MinCostBFlow` を使ってください。

| 問題の特徴 | 使うもの |
| --- | --- |
| 始点 $s$ と終点 $t$ だけがあり、辺は $[0, \mathrm{cap}]$。流せるだけ、または流量の上限まで流したい。流量ごとの最小費用（`slope`）も欲しい。負閉路はない。割当問題もこれ | `MinCostFlow` |
| 供給・需要のある頂点が複数ある | `MinCostBFlow` |
| 辺に下限がある（必ず流さなければならない量がある） | `MinCostBFlow` |
| 負の費用の閉路があり、流して費用を下げたい | `MinCostBFlow`（`MinCostFlow` は残余グラフに負閉路があると `std::invalid_argument`） |
| 決められた量をちょうど流せるかどうかを判定したい | `MinCostBFlow`（流せなければ `solve()` が `false`）。`MinCostFlow` は流せた分だけを返す |

始点に $F$ の供給、終点に $F$ の需要を置けば、$s$-$t$ 流も `MinCostBFlow` で表せます。ただし、負閉路も下限もなく、流量と費用の関係が欲しい、あるいは流せるだけ流したいだけなら `MinCostFlow` を選んでください。

割当問題（行と列を 1 対 1 に結ぶ）で費用行列が密なときは、[Assignment](https://mkr33m.github.io/mkreem_library/Graph/Assignment.hpp.html) の `min_cost_assignment` が向いています。疎な辺集合や容量制約がある割当は `MinCostFlow` で、供給・需要や下限も必要なら `MinCostBFlow` で表せます。

## 使用例

```cpp
#include <cassert>
#include <iostream>
#include "Graph/MinCostBFlow.hpp"
#include "Others/INT128.hpp"  // cost() は __int128 なので、出力にこれを使う

int main() {
    // 頂点 0 から 3 流し出し、頂点 2 で 3 受け取る。辺は (from, to, 下限, 上限, 費用)
    MinCostBFlow<> g(3);
    g.add_supply(0, 3);
    g.add_demand(2, 3);
    g.add_edge(0, 1, 0, 2, 1);  // 辺 0
    g.add_edge(0, 2, 0, 5, 4);  // 辺 1
    g.add_edge(1, 2, 1, 3, 1);  // 辺 2: 1 以上は必ず流す
    if (!g.solve()) {
        std::cout << "infeasible\n";
        return 0;
    }
    std::cout << g.cost() << '\n';  // 8
    for (const auto& e : g.edges()) std::cout << e.flow << '\n';  // 2, 1, 2（辺 0, 1, 2 の順）

    // potential による最適性の確認。被約費用 c + p(from) - p(to) の符号を見る
    for (const auto& e : g.edges()) {
        long long reduced = e.cost + g.potential(e.from) - g.potential(e.to);
        assert(e.flow == e.upper || reduced >= 0);  // 上限に達していなければ 0 以上
        assert(e.flow == e.lower || reduced <= 0);  // 下限に達していなければ 0 以下
    }

    // 実行不可能: 辺の上限が 3 なので 5 は流せない
    MinCostBFlow<> h(2);
    h.add_supply(0, 5);
    h.add_demand(1, 5);
    h.add_edge(0, 1, 0, 3, 1);
    std::cout << (h.solve() ? "feasible" : "infeasible") << '\n';  // infeasible

    // 辺を足して解き直す（毎回最初から解く）。安い辺に 3、高い辺に 2 流れる
    h.add_edge(0, 1, 0, 2, 5);
    if (h.solve()) std::cout << h.cost() << '\n';  // 13

    // 負閉路 0 -> 1 -> 0 は 1 周で費用 -2。供給がなくても、流して費用を下げる
    MinCostBFlow<> c(2);
    c.add_edge(0, 1, 0, 4, -3);
    c.add_edge(1, 0, 0, 2, 1);
    if (c.solve()) std::cout << c.cost() << '\n';  // -4（上限の小さい辺に合わせ、各辺に 2 ずつ流れる）
}
```

出力は次のようになります。

```
8
2
1
2
infeasible
13
-4
```

## 操作表

`Cap`, `Cost` の既定は `long long` です。`Edge` は `{from, to, lower, upper, flow, cost}`（型は `int, int, Cap, Cap, Cap, Cost`）で、`MinCostBFlow<Cap, Cost>::edge` も同じ型です。

| 操作 | 返り値 | 内容 |
| --- | --- | --- |
| `MinCostBFlow<Cap, Cost> g(n)` | | 頂点数 $n$（既定は $0$）。頂点は $0$ 以上 $n$ 未満 |
| `size()` | `int` | 頂点数 |
| `edge_count()` | `int` | 辺数 |
| `reserve(m)` | | 辺の領域を $m$ 本分確保する |
| `add_supply(v, amount)` | | 頂点 $v$ の供給量を `amount` 増やす |
| `add_demand(v, amount)` | | 頂点 $v$ の需要量を `amount` 増やす（`add_supply(v, -amount)` と同じ） |
| `add_edge(from, to, lower, upper, cost)` | `int` | 辺を追加し、その番号を返す。番号は追加順に $0, 1, \dots$。$\text{lower} \le \text{upper}$。追加直後の `flow` は `lower` |
| `get_edge(i)` | `Edge` | 辺 $i$ のコピー |
| `edges()` | `std::vector<Edge>` | 全辺のコピー（追加順） |
| `solve()` | `bool` | 毎回最初から解く。条件を満たす流れがあれば `true` |
| `cost()` | `__int128` | 総費用 $\sum_e c_e f_e$。`solve()` が `true` のときのみ有効 |
| `potential(v)` | `Cost` | 頂点 $v$ のポテンシャル。`solve()` が `true` のときのみ有効 |

## 仕様と注意

### 供給・需要の向きと `solve`

- 辺 $u \to v$ の流量は $u$ から $v$ への向きに数えます。条件は、各頂点で（出る流量の合計）$-$（入る流量の合計）$=$（`add_supply` の合計）$-$（`add_demand` の合計）です。
- `add_supply` と `add_demand` は同じ頂点に何度呼んでもよく、差が合算されます。供給の合計と需要の合計が違うと `solve()` は `false` です。
- `solve()` は呼ぶたびに、その時点の供給・需要・辺から最初から解き直します。前回の解は引き継ぎません。辺や供給を足してから再び呼べます。辺の削除や変更はできません。
- `true` のとき、`cost()`、`potential(v)`、`get_edge(i).flow` や `edges()` の `flow` が今回の最適解を表します。`false` や例外のときは、これらを使わないでください。
- 最適解は一般に 1 通りではありません。どの最適解が返るかは仕様ではなく、`potential` の値も一意ではありません。総費用だけが常に一定です。
- 下限と上限が等しい辺は流量が固定です。自己ループ（`from == to`）は供給・需要に影響せず、費用が負なら上限、そうでなければ下限の流量になります。費用は総費用に含まれます。
- 供給点・需要点とつながらない負閉路にも流して、費用を下げます。
- `cost()` は `__int128` で、`std::cout` に直接は渡せません。[INT128](https://mkr33m.github.io/mkreem_library/Others/INT128.hpp.html) を include すると `operator<<` で出力できます。値が `long long` に収まると分かっているなら、`(long long)g.cost()` でも構いません。

### `potential` と被約費用

辺 $e = (u \to v)$ の被約費用を $\bar c_e = c_e + p(u) - p(v)$ とします（$p$ は `potential`）。`solve()` が `true` のとき、すべての辺で次が成り立ちます。

- $f_e < u_e$ ならば $\bar c_e \ge 0$。
- $f_e > \ell_e$ ならば $\bar c_e \le 0$。

つまり $\bar c_e > 0$ の辺は下限、$\bar c_e < 0$ の辺は上限の流量で、$\bar c_e = 0$ の辺だけが途中の値をとれます。この条件を満たす $p$ と流れの組は、流れが最適であることの証明になります。上の使用例の 2 つ目のループがその確認です。Library Checker の `min_cost_b_flow` の検証コードは、総費用、`potential`、各辺の流量をそのまま出力しています。

### 実行不可能な例

次はいずれも `solve()` が `false` を返します。

- 供給の合計と需要の合計が違う。たとえば `add_supply(0, 2)` だけで需要がない。
- 辺の上限や向きの都合で運びきれない。使用例の `h` は、上限 3 の辺に 5 を流そうとしています。
- 下限を満たす流れが閉じない。供給・需要がなく、下限 1 以上の辺 $0 \to 1$ が 1 本だけあるとき、頂点 1 に入った流れの行き先がありません。

### 値の範囲と例外

- `Cap`, `Cost` は符号付きで 64bit 以下の整数型です（`static_assert`）。2 つは別の型でも構いません。内部では 128bit 整数に切り替えて計算するので、`upper - lower` が `Cap` を超えてもかまいません（例: `Cap = long long` で下限 `LLONG_MIN`、上限 `LLONG_MAX`）。
- 頂点番号の範囲、$\ell_e \le u_e$、$n + m \le$ `INT_MAX / 2`（$m$ は辺数）は `assert` で検査します（`NDEBUG` では検査せず、違反は未定義動作です）。
- 総費用は辺の順に $f_e c_e$ を足して求めます。足していく途中の和が符号付き 128bit に収まる必要があり、外れると `std::overflow_error` です。最終的な総費用だけが収まっていても、途中で外れれば例外になります。
- ポテンシャルは `Cost` に収まる必要があり、外れると `std::overflow_error` です。十分条件は、辺の費用の絶対値の最大を $C$ として $(n-1)C \le$ `std::numeric_limits<Cost>::max()` です。満たさなくても成功することはありますが、保証はありません。
- 例外が出たときの `cost()`、`potential(v)`、各辺の `flow` は使えません。

## 計算量

ネットワーク単体法で解きます。入る候補の辺を選んで更新した反復の回数を $P$ として、時間は $O((P+1)(n+m))$ です。$P$ には、基底木を変えず辺の上下限だけを反転する反復（実装中の `cut == -1`）も含むので、基底を交換した回数とは限りません。基底木の更新は Euler Tour の双方向リストで部分木を付け替え、残余容量 0 で離脱する辺が確定する場合は、木上の探索を途中で打ち切ります。$P$ は最悪で指数的に増え、多項式では抑えられません。補助空間は $O(n+m)$ です。`solve()` は毎回最初から解くので、呼ぶたびにこの時間がかかります。`add_edge` は償却 $O(1)$、`add_supply`、`add_demand`、`get_edge`、`cost`、`potential` は $O(1)$、`edges()` は $O(m)$ です。

## 検証

- [`tests/verify/min_cost_flow/min_cost_b_flow.test.cpp`](https://mkr33m.github.io/mkreem_library/tests/verify/min_cost_flow/min_cost_b_flow.test.cpp.html): Library Checker [min_cost_b_flow](https://judge.yosupo.jp/problem/min_cost_b_flow)。供給と辺の登録、`solve`、総費用・ポテンシャル・各辺の流量の出力までを、この API だけで書いています。
- `tests/min_cost_flow_regression.cpp`: 小さな入力で全辺の流量を全列挙した最適値との一致と、被約費用の符号条件を確認します。`MinCostFlow` と共通のテストです。
