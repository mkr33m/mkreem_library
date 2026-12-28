---
title: MinCostFlow
documentation_of: //Graph/MinCostFlow.hpp
---

## 概要

最小費用流を求めます。有向グラフの各辺に容量 `cap` と 1 単位あたりの費用（単価）`cost` があり、始点 $s$ から終点 $t$ へ流したときの総費用（辺ごとの「流量 × 単価」の総和）を最小にします。AtCoder Library の `mcf_graph` と同じ `add_edge`、`flow`、`slope`、`get_edge`、`edges` を持ち、単価が負の辺も扱えます。

- 流量 $F$ ちょうどの最小費用は `flow(s, t, F)` です。$F$ に届かなかったときは、戻り値の流量が $F$ より小さくなります。
- 流せるだけ流す（最小費用最大流）なら `flow(s, t)` です。
- 流量ごとの最小費用（凸な折れ線）は `slope(s, t)` です。流量を決めずに費用だけ最小にしたいときにも使います。
- 各辺の流量は `get_edge(i).flow` か `edges()` で読みます。

辺の流量に下限がある、頂点ごとに供給量・需要量が決まっている、費用が負の閉路がある、という問題は [MinCostBFlow](https://mkr33m.github.io/mkreem_library/Graph/MinCostBFlow.hpp.html) を使います。詳しくは「MinCostBFlow との使い分け」を見てください。

`Cap` と `Cost` は、どちらも 64 bit 以下の符号付き整数型です（既定は `long long`）。

## 使用例

最初の例は、流量・費用の増分、`slope`、`reset`、上限に届かない場合です。

```cpp
#include <cassert>
#include <utility>
#include <vector>
#include "Graph/MinCostFlow.hpp"

int main() {
    using P = std::pair<long long, long long>;

    // 頂点 0 から 3 へ流す。add_edge(from, to, cap, cost)
    MinCostFlow<> g(4);
    g.add_edge(0, 1, 2, 1);  // 辺 0
    g.add_edge(0, 2, 1, 2);  // 辺 1
    g.add_edge(1, 2, 1, 1);  // 辺 2
    g.add_edge(1, 3, 1, 3);  // 辺 3
    g.add_edge(2, 3, 2, 1);  // 辺 4

    // 1 単位あたりの費用は 3, 3, 4 の順に増える。
    // 単価が同じ最初の 2 単位は 1 本の線分にまとまる
    auto curve = g.slope(0, 3);
    assert((curve == std::vector<P>{ {0, 0}, {2, 6}, {3, 10} }));

    g.reset();  // 流量を 0 に戻す

    // 2 単位だけ流す。戻り値は (流せた量, 費用)
    auto r1 = g.flow(0, 3, 2);
    assert(r1 == P(2, 6));
    assert(g.get_edge(3).flow == 0 && g.get_edge(4).flow == 2);

    // 続きを流す。戻り値は今回の増分だけ
    auto r2 = g.flow(0, 3);
    assert(r2 == P(1, 4));
    assert(g.get_edge(3).flow == 1);

    // もう流せない
    auto r3 = g.flow(0, 3);
    assert(r3 == P(0, 0));

    // 上限 5 に届かず、最大流量の 3 で止まる
    g.reset();
    auto r4 = g.flow(0, 3, 5);
    assert(r4 == P(3, 10));
}
```

次の例は、負の単価と、すでに流した分の取り消しです。左の頂点 0, 1 と右の頂点 2, 3 を 1 対 1 に結ぶ割り当てです。

```cpp
#include <cassert>
#include <utility>
#include "Graph/MinCostFlow.hpp"

int main() {
    using P = std::pair<long long, long long>;

    // 左 {0, 1}、右 {2, 3}、始点 4、終点 5
    MinCostFlow<> g(6);
    g.add_edge(0, 2, 1, -1);   // 辺 0
    g.add_edge(0, 3, 1, 3);    // 辺 1
    g.add_edge(1, 2, 1, 4);    // 辺 2
    g.add_edge(1, 3, 1, 100);  // 辺 3
    for (int i = 0; i < 2; ++i) {
        g.add_edge(4, i, 1, 0);      // 辺 4, 6
        g.add_edge(i + 2, 5, 1, 0);  // 辺 5, 7
    }

    // 1 本目は 0 → 2（費用 -1）
    auto r1 = g.flow(4, 5, 1);
    assert(r1 == P(1, -1) && g.get_edge(0).flow == 1);

    // 2 本目で 0 → 2 を取り消し、0 → 3 と 1 → 2 に組み替える。増分は 7 - (-1) = 8
    auto r2 = g.flow(4, 5);
    assert(r2 == P(1, 8));
    assert(g.get_edge(0).flow == 0 && g.get_edge(1).flow == 1 && g.get_edge(2).flow == 1);

    // 全体の費用は辺ごとの流量から求め直せる
    long long total = 0;
    for (const auto& e : g.edges()) total += e.flow * e.cost;
    assert(total == 7);
}
```

どちらも `assert` で結果を確かめる形にしています。

## 操作早見表

$n$ は頂点数、$m$ は辺数です。

| 操作 | 返り値 | 内容 |
| --- | --- | --- |
| `MinCostFlow<Cap, Cost> g(n)` | | 頂点 $0, \dots, n-1$。引数なしだと頂点 $0$ 個。頂点は後から増やせない |
| `size()` | `int` | 頂点数 |
| `edge_count()` | `int` | 追加した辺の数 |
| `reserve(m)` | | 辺を $m$ 本まで追加するときの再確保を避ける。省略してよい |
| `add_edge(from, to, cap, cost)` | `int` | 辺を追加し、その番号を返す。$\mathrm{cap} \ge 0$、`cost` は負でもよい |
| `get_edge(i)` | `Edge` | 辺 `i` のコピー |
| `edges()` | `std::vector<Edge>` | 全辺のコピー。追加順 |
| `flow(s, t)` | `std::pair<Cap, Cost>` | 流せるだけ流す。（今回増えた流量, 今回増えた費用） |
| `flow(s, t, limit)` | `std::pair<Cap, Cost>` | 今回増える流量が `limit` になるまで流す |
| `slope(s, t)`, `slope(s, t, limit)` | `std::vector<std::pair<Cap, Cost>>` | 今回増える流量と費用の折れ線の頂点列。`flow` と同じだけ流し、辺にも流量が残る |
| `reset()` | | 全辺の流量を $0$ に戻す。辺は残る |

`Edge`（別名 `edge`）は `from`、`to`、`cap`、`flow`、`cost` を持つ構造体です。`cap` は追加時の容量で、残りの容量は `cap - flow` です。

## 仕様と注意

### 辺の順序と流量

- `add_edge` の返り値は $0$ から追加順の番号です。`get_edge(i)`、`edges()[i]` はその辺に対応します。逆向きの辺は含まれず、`edges()` の長さは `edge_count()` です。
- `edges()` は毎回 $O(m)$ のコピーを返します。ループの中で呼ばず、先に 1 回受け取るか `get_edge` を使います。
- 辺の削除や容量の変更はできません。やり直したいときは `reset()` か、作り直します。
- 最適解が複数あるとき、各辺の流量が ACL と一致するとは限りません。単価が非負のグラフでは、`flow` の戻り値と `slope` の折れ線は ACL と一致します。

### flow と slope の増分

- `flow` と `slope` は、すでに流した分を保ったまま続きを流します。戻り値は今回の増分だけです。最初から数え直したいときは先に `reset()` を呼びます。
- `slope` も `flow` と同じだけ流し、辺に流量を残します。辺ごとの流量が不要なら、呼んだあとに `reset()` します。
- 全体の費用は、各辺の `flow * cost` の和です。増分を足し上げても同じです。
- `slope` の戻り値は先頭が必ず $(0, 0)$ で、続く各点が $(x, y)$ のとき「今回あと $x$ 単位流す最小費用が $y$」です。隣り合う点の間は直線で、傾き（単価）は先頭から真に増えます。
- 単価が同じ区間は 1 本の線分にまとめます。点が増えるのは単価が変わるところだけです。単価 $0$ の区間も同じです。
- 最後の点は `flow` の戻り値と一致します。1 単位も流せないときは $(0, 0)$ だけの列です。
- 流量が整数なので、折れ点以外の流量 $x$ の最小費用は、両隣の点を直線でつなげば求まります。
- 流量を決めずに総費用を最小にしたいときは、`reset()` 直後の `slope` の点のうち費用が最小のものを選びます（凸なので折れ点で最小です）。その流量 $x$ のときの辺ごとの流量は、もう一度 `reset()` して `flow(s, t, x)` で得られます。

### 上限に届かないとき

`t` に届かない、容量が足りないなどで `limit` まで流せなくても、例外は出ません。流せた分だけ辺に流量が残り、戻り値の流量が `limit` より小さくなります。「$F$ 流せなければ不可能」という問題は、`sent == F` を確かめます。

```cpp
auto [sent, cost] = g.flow(0, n - 1, F);
long long answer = sent == F ? cost : -1;
```

`limit == 0` か辺が 1 本もないときは、何も流さず `flow` は $(0, 0)$ を返し、`slope` は $(0, 0)$ だけの列を返します。

`flow(s, t)`、`slope(s, t)` のように `limit` を省略すると、上限は `std::numeric_limits<Cap>::max()` です。上限に届かないとき、一度で最大流量まで流すには、追加で流せる総流量が `Cap` に収まる型を選びます。収まらなくても例外は出ず、流量が `Cap` の最大値に達したところで止まります。

### 負の単価と負閉路

- 単価が負や $0$ の辺があってもかまいません。$0$ の単価の閉路も許されます。
- 容量が残っている辺（逆向きの辺を含む）だけの残余グラフの全体に、費用が負の閉路があってはいけません。始点から到達できない場所の閉路も対象です。見つかると `std::invalid_argument` を投げます。容量 $0$ の辺は無視されます。
- `add_edge` は負閉路を検査しません。負閉路ができる辺を足しても、その場では例外になりません。検査は、次に `limit` が正で辺が 1 本以上ある `flow` / `slope` を呼んだときに行い、以後も呼び出しごとに行います。
- 流す前の残余グラフに負閉路がなければ、このクラスが流した後の残余グラフにも負閉路はできません。ただし、流したあとで辺を足すと、足した辺を含む残余グラフで検査され、負閉路ができれば `std::invalid_argument` です。
- 負閉路があるグラフは `MinCostFlow` では解けません。[MinCostBFlow](https://mkr33m.github.io/mkreem_library/Graph/MinCostBFlow.hpp.html) を使います。

### 例外とオブジェクトの状態

- 負閉路による `std::invalid_argument` と、桁あふれによる `std::overflow_error` のどちらも、辺の流量は呼び出し前のままです。そのあとも同じオブジェクトを使えます。
- 総費用の計算は、「流量 × 単価」の積も途中の和も符号付き 128 bit で行います。収まらなければ `std::overflow_error` です。
- 返す費用は `Cost` で表せる必要があります。`flow` は今回の合計だけ、`slope` は列に入る全部の点の費用が対象です。`slope` の途中の点が範囲外なら、合計が収まっていても `std::overflow_error` です。

### 前提（`assert` で検査）

- `n >= 0`、$0 \le \mathrm{from}, \mathrm{to} < n$、$\mathrm{cap} \ge 0$。
- `flow` と `slope` では $0 \le s, t < n$、$s \ne t$、$\mathrm{limit} \ge 0$。辺数は `INT_MAX / 2` 以下です。
- `NDEBUG` を付けると検査されず、違反した入力は未定義動作です。
- `__int128` と `__builtin_*_overflow` を使うため、GCC / Clang が前提です。

## 計算量

頂点数を $n$、辺数を $m$、その呼び出しで流す流量を $F$ とします。

- `add_edge`: 償却 $O(1)$。`get_edge`: $O(1)$。`edges`: $O(m)$。`reset`: 全辺を見るので $O(m)$ が上限です。割り当て用に辺を内部で圧縮する場合（後述）も、辺番号と流量の見え方、これらの計算量は変わりません。
- 通常の経路では、`flow`、`slope` の 1 回の呼び出しは内部のグラフを作り直すところから始まります（ポテンシャルは呼び出しをまたいで残りません）。作り直しは $O(n+m)$ です。圧縮した辺を元の辺列に戻す必要があるときも $O(m)$ で、この作り直しに含まれます。割り当てを自動で使う場合（後述）は、この残余グラフを作りません。
- 残余グラフに負の単価の辺があるときだけ、最初にポテンシャルを初期化します。容量が残っている辺だけの残余グラフが DAG なら $O(n+m)$、一般には $O(n(n+m))$ です。流した後の残余グラフには、単価が正で流量も正の辺の逆辺（単価が負）があるので、分けて呼ぶとそのたびに初期化が走りえます。
- 送流は最悪でも $O((F+1)(n+m)\log(n+m+2))$ です。最短路の探索は 1 回が $O((n+m)\log(n+m+2))$ で、増加路が見つからず終わる最後の 1 回を含めて高々 $F+1$ 回です（増加路 1 本に 1 単位以上流れるため）。これは上界で、同じ単価の増加路をまとめて流すので、実際の探索回数はこれより少なくなりえます。
- 頂点数が多く辺が疎なグラフ（目安は $n \ge 512$、$2n < m \le 24n$）で、`limit` が 2 以上のときは、始点と終点の両側から Dijkstra 法を進めて探索を減らします。上の上界と結果は変わりません。
- 補助空間は $O(n+m)$ です（`slope` の戻り値を除く）。

流す量が分かっているなら、`flow` を細かく分けず 1 回の呼び出しにまとめるか、`slope` を使います。分けるとそのたびに、作り直しと初期化がかかります。

単価の絶対値が大きい辺（目安は $(2^{63}-1)/(8n)$ を超えるもの）があると、内部の距離計算が 128 bit 整数になります。結果は変わりません。

左右の頂点を 1 対 1 に結ぶ割り当てで、費用が密な行列で与えられるときは、このクラスに辺を $nm$ 本張るより [Assignment](https://mkr33m.github.io/mkreem_library/Graph/Assignment.hpp.html) の `min_cost_assignment` のほうが向いています。

### 割り当ての自動利用

`flow`（`slope` は対象外）は、次の条件をすべて確認できたときに、内部で `Assignment.hpp` の `min_cost_assignment` を使います。上の計算量の上界は変わりません。

- まだ何も流していない（全辺の流量が $0$）。
- 始点から左の各頂点へ、右の各頂点から終点へ、容量 $1$・費用 $0$ の辺がちょうど 1 本ずつある。始点と終点を直接結ぶ辺や、始点に入る辺、終点から出る辺はない。
- 左右の間に、左の全頂点と右の全頂点の組それぞれに辺がある（多重辺は可。費用が最小のものを使う）。容量 $0$ の辺は無視する。
- 始点・終点につながる辺を除く、正の容量の辺はすべて左から右への向きである。
- 小さい側の頂点数を $k$ とすると、$k \ge 4$ かつ `limit` $\ge k$。さらに `limit` は 4 以上で、辺数が頂点数の 2 倍以上かつ左右間の辺が全組を満たす規模である。

向き、容量、全組の存在などを確認できなければ、通常の経路で解きます。結果の流量と費用は通常の経路と同じで、辺ごとの流量は最適解の 1 つです。`limit` $< k$ の部分送流と `slope` は、常に通常の経路です。

辺の追加順は問いません。並びによって、次の 3 通りの経路が自動で選ばれます。どの経路でも結果の流量と費用は同じで、条件を満たさなければ次の経路に切り替わります。

**1. `add_edge` の時点で行列に圧縮する経路。** 左右の間の辺が、次の条件で連続して追加されている間は、辺を 1 本ずつ保持せず、`int` の費用行列として保持します。左の頂点数を $L$、右の頂点数を $R$ とします。

- 左右の間の辺は、辺番号 $0$ か、始点・終点を除く頂点数 $L + R$ の直後の番号から始まり、途切れずに並ぶ。
- 左の頂点 $u_0, u_0 + 1, \dots$ と右の頂点 $v_0, v_0 + 1, \dots$ が、それぞれ連番で、重ならない。$L \le R$。
- 行 $i$（左 $u_0 + i$）ごとに、列 $j = 0, 1, \dots, R - 1$（右 $v_0 + j$）の順に、容量 $1$ の辺を 1 本ずつ追加する行優先。費用はすべて `int` に収まる。
- 頂点数が小さいときは圧縮しません。

並びが崩れた時点で圧縮は止まり、以降の辺は通常どおり保持します。圧縮した辺も辺番号、`get_edge`、`edges()` の中身は通常の辺と同じで、`get_edge` は $O(1)$、`add_edge` は償却 $O(1)$ のままです。

`flow` では、始点・終点につながる辺と左右の対応を含めた全体の形を確認し、まだ何も流しておらず、行列が全組そろっているときだけ、行列を `min_cost_assignment` に直接渡します。この場合、辺ごとの表を作りません。次の場合は、必要に応じて元の辺列に戻してから、2・3 の経路か通常の経路で解きます。復元後の辺番号と流量は、圧縮しなかった場合と同じです。

- `slope`、`limit` が $L$ 未満の部分送流、すでに流したあとの `flow`
- 全組がそろう前に並びが崩れた、あとから辺を足した、端点辺が合わない、など全体の形が条件を外れる場合

`reset` は圧縮した辺の流量も $0$ に戻し、そのあとの `flow` でも再び圧縮を使えます。

**2. 行優先の辺を `int` の行列に写す経路。** 圧縮していなくても、`flow` の時点で次の条件をすべて満たせば、費用を `int` の行列に写して解きます。

- 始点・終点につながる辺が、辺番号の先頭と末尾にまとまっている。先頭と末尾のどちらか一方だけでもよい。左右の間の辺は、その間に連続して並ぶ。
- 始点・終点以外のすべての頂点が、左右どちらかの端点辺で覆われている。
- 左の頂点数が右の頂点数以下である。
- 左の頂点は始点側の端点辺、右の頂点は終点側の端点辺の出現順に、それぞれ行番号 $i$・列番号 $j$ を振る。左右の間の辺が、行 $i$ ごとに列 $j = 0, 1, \dots$ を 1 本ずつ並べた行優先で、多重辺や容量 $0$ の辺がない（容量は $1$ でなくてもよい）。
- 左右の間の辺の費用が、すべて `int` に収まる。

辺番号は `first + i * R + j` の計算で復元するので、全組の辺番号の表を作りません。ここで `first` は左右間の辺の先頭の番号で、全辺数ではありません。

**3. 一般の経路。** 上の条件を満たさない場合（順序が違う、多重辺や容量 $0$ の辺がある、費用が `int` に収まらない、左が右より多い、など）は、全組の最安辺の表を作って解きます。費用が大きくても対応します。

## MinCostBFlow との使い分け

| 問題の条件 | 使うもの |
| --- | --- |
| 始点 $s$ から終点 $t$ へ、流量 $F$ ちょうど、または流せるだけ流す | `MinCostFlow`。届かなければ戻り値の流量が $F$ より小さい |
| 流量ごとの最小費用、流量を決めずに費用だけ最小にする | `MinCostFlow` の `slope` |
| 流量を少しずつ増やす、途中で辺を足して続きを流す | `MinCostFlow`（`MinCostBFlow` は `solve` のたびに解き直す） |
| 単価が負の辺があるが、容量が残る辺だけの閉路に負のものはない（例: DAG） | `MinCostFlow` |
| 辺に流量の下限がある | `MinCostBFlow` |
| 頂点ごとに供給量・需要量が決まっていて、始点・終点が 1 つずつではない | `MinCostBFlow`。下限がなければ、超始点・超終点を足して `MinCostFlow` でも書ける |
| 負閉路があり、閉路を回して得をする解も許す | `MinCostBFlow`（`MinCostFlow` は `std::invalid_argument`） |
| 各頂点のポテンシャル（双対解）が欲しい | `MinCostBFlow` の `potential(v)` |
| 総費用が `Cost` に収まらないかもしれない | `MinCostBFlow`（`cost()` は `__int128`。ポテンシャルが `Cost` に収まる必要があるなど、条件は MinCostBFlow のページを見てください） |

`MinCostBFlow` は、供給を正、需要を負として、各辺の流量を下限から上限の間で決めます。`solve()` が `false` を返すと実行不可能です。`MinCostFlow` の時間は、上界が流量 $F$ に比例します。`MinCostBFlow` はネットワーク単体法で、入る候補を選んで更新した反復数（木を変えず上下限だけ反転する場合を含む）を $P$ として $O((P+1)(n+m))$ ですが、最悪は指数時間です。

次の例は、独立した負閉路（$2 \to 3 \to 2$、費用 $-4 + 3 = -1$）があるグラフです。`MinCostFlow` は例外を投げ、`MinCostBFlow` は閉路を回す解を返します。

```cpp
#include <cassert>
#include <stdexcept>
#include "Graph/MinCostBFlow.hpp"
#include "Graph/MinCostFlow.hpp"

int main() {
    MinCostFlow<> f(4);
    f.add_edge(0, 1, 1, 5);
    f.add_edge(2, 3, 1, -4);
    f.add_edge(3, 2, 1, 3);
    bool threw = false;
    try {
        (void)f.flow(0, 1);
    } catch (const std::invalid_argument&) {
        threw = true;  // 残余グラフに負閉路がある
    }
    assert(threw);

    // 0 から 1 へ流量 1。辺は add_edge(from, to, 下限, 上限, 単価)
    MinCostBFlow<> b(4);
    b.add_supply(0, 1);
    b.add_demand(1, 1);
    b.add_edge(0, 1, 0, 1, 5);
    b.add_edge(2, 3, 0, 1, -4);
    b.add_edge(3, 2, 0, 1, 3);
    bool ok = b.solve();
    assert(ok && b.cost() == 4);  // 5 + (-4) + 3
}
```

## アルゴリズム

最短路反復法（逐次最短路法）です。残余グラフで、ポテンシャルを使った被約費用の最短路を Dijkstra 法で求め、その増加路に流せるだけ流す、という操作を繰り返します。総費用は流量の凸関数なので、増加路の単価は増える一方で、`slope` の折れ線はそのまま得られます。単価が前回と同じ間は、被約費用 $0$ の辺だけを使う探索でまとめて流します。

負の単価の辺があるときの初期ポテンシャルは、仮想の始点から全頂点へ費用 $0$ の辺を張ったときの最短距離です。DAG の部分を先に位相順で処理し、残りを Bellman–Ford 法で求めます。最短路の更新に使った辺が $n$ 本に達したら負閉路とみなして `std::invalid_argument` を投げます。

未送流の完全な割り当て（前述）では、この反復を使わず、費用行列を [Assignment](https://mkr33m.github.io/mkreem_library/Graph/Assignment.hpp.html) の `min_cost_assignment` で解きます。解く対象は、左右の辺の費用だけの行列です。辺の流量は、得られた割り当てから決めます。圧縮した辺は、割り当て先の列だけを持ち、流量を `get_edge` のたびに求めます。

## Verify

- [`tests/verify/min_cost_flow/assignment.test.cpp`](https://mkr33m.github.io/mkreem_library/tests/verify/min_cost_flow/assignment.test.cpp.html): [Library Checker Assignment problem](https://judge.yosupo.jp/problem/assignment)。`MinCostFlow<int, long long>` に、左右 $n$ 頂点の間の $n^2$ 本を先に追加するので、辺 `i * n + j` が左 $i$ と右 $j$ を結びます。`flow(s, t, n)` の費用が答えで（この並びは `add_edge` の時点で行列に圧縮され、内部で `min_cost_assignment` が使われます）、割り当ては各辺の `get_edge(...).flow` から復元します。
- [`tests/verify/min_cost_flow/GRL_6_B.test.cpp`](https://mkr33m.github.io/mkreem_library/tests/verify/min_cost_flow/GRL_6_B.test.cpp.html): [AOJ GRL_6_B](https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=GRL_6_B)。`flow(0, n - 1, f)` の流量が `f` に等しければ費用を、そうでなければ $-1$ を出力します。

回帰テスト `tests/min_cost_flow_regression.cpp` は、小さなグラフでの全探索（負の単価を含む）、非負の単価のグラフでの ACL の `mcf_graph` との比較、負閉路や桁あふれの例外と流量が変わらないこと、長い一本道を確かめます。

回帰テスト `tests/assignment_regression.cpp` は、割り当ての自動利用も確かめます。圧縮した辺の `get_edge`、`edges()`、辺番号、`reset`、部分送流と追加送流、途中で並びが崩れる入力、費用が `int` を外れる辺、桁あふれ時に流量が変わらないことを、一般の `slope` と照合します。
