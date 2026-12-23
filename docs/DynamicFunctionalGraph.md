---
title: Dynamic Functional Graph
documentation_of: //Graph/DynamicFunctionalGraph.hpp
---

## 概要

各頂点の行き先が高々 1 つのグラフ（$i\to P_i$。$P_i=-1$ は終端）を、辺の付け替えをしながら調べます。付け替えと次の問い合わせは、償却対数時間でできます（列挙は出力長が加わります。詳しくは「計算量」）。

- $k$ 回移動した先: `to(v,k)`（$k$ は `uint64_t` の全域）
- $u$ から $v$ に着くまでの最小回数: `dist(u,v)`、同じ成分か: `same_component(u,v)`
- 閉路の長さ・入口・入口までの距離: `cycle_size`, `cycle_entry`, `dist_to_cycle`
- 2 つの駒を同時に動かしたとき最初に出会う時刻: `first_meeting(u,v)`
- 辺の付け替え: `set_next(v,u)`。付け替えのたびに表を作り直す必要はありません。
- 頂点の列挙: `get_orbit(v)`, `get_path(v,steps)`

頂点に値を載せる版 `DynamicFunctionalGraph<S, op, e>` では、通った頂点の値のモノイド積と、積に対する二分探索も使えます（`set_value`, `jump`, `prod`, `max_right`, `first_false`, `min_steps`）。積と探索の詳しい使い方は [DynamicDoubling](https://mkr33m.github.io/mkreem_library/Algorithm/DynamicDoubling.hpp.html) のページにまとめています。

`DynamicDoubling` は、このクラスを継承した派生クラスで、機能や計算量は同じです（別名の `using` ではありません）。`#include "Algorithm/DynamicDoubling.hpp"` するとこのヘッダーも読み込まれます。移動や積を中心に使うなら `DynamicDoubling`、到達・合流・閉路といったグラフの問い合わせを中心に使うなら `DynamicFunctionalGraph` と、好きな名前で呼んでください。

静的なグラフ向けの類似クラスとの使い分けです。

| 状況 | 使うもの |
| --- | --- |
| 辺を付け替える、または行き先に終端 $-1$ がある | `DynamicFunctionalGraph`（`DynamicDoubling`） |
| 辺は変えず、終端もなく、移動とサイクルの情報だけ | [FunctionalGraph](https://mkr33m.github.io/mkreem_library/Graph/FunctionalGraph.hpp.html) |
| 辺は変えず、終端もなく、値の積も必要（逆元なし） | [FunctionalGraphMonoid](https://mkr33m.github.io/mkreem_library/Graph/FunctionalGraphMonoid.hpp.html) |
| 辺は変えず、終端もなく、値の積も必要（逆元あり） | [FunctionalGraphGroup](https://mkr33m.github.io/mkreem_library/Graph/FunctionalGraphGroup.hpp.html) |
| 辺は変えず、$k$ が小さい、または終端がある | [Doubling](https://mkr33m.github.io/mkreem_library/Algorithm/Doubling.hpp.html) |

## 使用例

### グラフの問い合わせと付け替え

```cpp
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <vector>
#include "Graph/DynamicFunctionalGraph.hpp"

int main() {
    // 5 -> 3 -> 0 -> 1 -> 2 -> 1 -> ...（閉路は 1, 2）、4 は行き先なし
    DynamicFunctionalGraph<> g(std::vector<int>{1, 2, 1, 0, -1, 3});

    std::cout << g.jump(5, UINT64_MAX) << '\n';
    std::cout << g.cycle_size(5) << ' ' << g.cycle_entry(5) << ' ' << g.dist_to_cycle(5) << '\n';
    std::cout << g.dist(5, 2) << ' ' << g.dist(2, 0) << '\n';
    std::cout << g.first_meeting(0, 2) << ' ' << g.first_meeting(1, 2) << '\n';
    std::cout << g.same_component(5, 4) << ' ' << g.cycle_size(4) << ' ' << g.to(4, 100) << '\n';

    g.set_next(2, -1);   // 閉路を切る。5 -> 3 -> 0 -> 1 -> 2 -> 終端
    std::cout << g.cycle_size(5) << ' ' << g.to(5, 4) << ' ' << g.to(5, 5) << '\n';

    g.set_next(4, 5);    // 4 -> 5 を追加。4 -> 5 -> 3 -> 0 -> 1 -> 2 -> 終端
    std::cout << g.dist(4, 2) << ' ' << g.orbit_size(4) << '\n';

    g.set_next(2, 4);    // 6 頂点の閉路 0 -> 1 -> 2 -> 4 -> 5 -> 3 -> 0
    std::cout << g.cycle_size(0) << ' ' << g.jump(0, UINT64_MAX) << '\n';
    auto orbit = g.get_orbit(3);
    for (std::size_t i = 0; i < orbit.size(); ++i) std::cout << (i ? " " : "") << orbit[i];
    std::cout << '\n';
}
```

出力は次のとおりです。

```
1
2 1 3
4 -1
1 -1
0 0 -1
0 2 -1
5 6
6 4
3 0 1 2 4 5
```

- 1 行目: 5 から $2^{64}-1$ 回動く。3 回で閉路の入口 1 に着き、残りの $2^{64}-4$ は偶数なので 1 に戻ります。
- 3 行目: 0 は閉路の外の頂点なので、2 から着きません。
- 4 行目: 0 と 2 は 1 回後に同時に 1 に着きます。1 と 2 は互いの行き先なので、毎回入れ替わるだけで出会いません。
- 5 行目: 4 は別の成分で、閉路がありません。`to(4,100)` は終端に着くので $-1$ です。
- 6 行目: 閉路を切ったので閉路の長さは 0 になり、5 から 5 回動くと終端に着きます。
- 8 行目: 閉路は 6 頂点です。$(2^{64}-1)\bmod 6=3$ なので、0 から 3 回進んだ 4 に着きます。
- 9 行目: 3 から閉路を 1 周した頂点列です。

### 値の積（値付き版）

```cpp
#include <iostream>
#include <vector>
#include "Graph/DynamicFunctionalGraph.hpp"

long long add(long long a, long long b) { return a + b; }
long long zero() { return 0; }

int main() {
    // 0 -> 1 -> 2 -> 1 -> ...
    DynamicFunctionalGraph<long long, add, zero> w(
        std::vector<int>{1, 2, 1}, std::vector<long long>{10, 20, 30});

    auto [v, sum] = w.jump(0, 5);              // 通った頂点 0, 1, 2, 1, 2 の値の和
    std::cout << v << ' ' << sum << '\n';

    w.set_value(2, 5);
    auto [v2, sum2] = w.jump(0, 5);
    std::cout << v2 << ' ' << sum2 << '\n';
    // 和が 50 以下に収まる最大の回数（積の列は 10, 30, 35, 55, ...）
    std::cout << w.max_right(0, [](long long x) { return x <= 50; }, 100) << '\n';

    w.set_next(1, -1);                          // 0 -> 1 -> 終端
    auto [v3, sum3] = w.jump(0, 10);
    std::cout << v3 << ' ' << sum3 << '\n';
}
```

```
1 110
1 60
3
-1 30
```

最後の行では、終端 $-1$ に着いた後は値が増えず、存在した頂点 0, 1 の値の和 30 だけが返ります。

## 構築

```cpp
template<class S = void, auto op = nullptr, auto e = nullptr>
class DynamicFunctionalGraph;

// S = void（積なし版）: DynamicFunctionalGraph<>
DynamicFunctionalGraph();
explicit DynamicFunctionalGraph(const std::vector<int>& P);
void build(const std::vector<int>& P);

// S != void（値付き版）: DynamicFunctionalGraph<S, op, e>
DynamicFunctionalGraph();
DynamicFunctionalGraph(const std::vector<int>& P, const std::vector<S>& V);
void build(const std::vector<int>& P, const std::vector<S>& V);
```

- $P_i$ は $-1$（終端）または $0\le P_i<N$ です。外れると `std::invalid_argument` です。空のグラフも作れます。
- 値付き版は `V.size() == N` が必要です（不一致は `std::invalid_argument`）。積なし版に `V` を渡す、値付き版に `V` を渡さない、は静的アサートでコンパイルエラーになります。
- `op` は結合的な二項演算で、`e()` は単位元を返します。関数として渡します（非型テンプレート引数）。交換法則は不要で、`S` は既定構築できなくても構いません。
- `op`、`e`、`S` のコピーと代入は定数時間で、例外を投げないものとします。満たさない場合の動作は保証しません。
- `build` は検証に失敗したとき、元のグラフを変えません。成功すると全体を作り直します。
- 構築は時間・空間とも $O(N)$ です。頂点数が `int` に収まらないときも `std::invalid_argument` です。

## 操作

### 構築・更新

| 操作 | 内容 | 時間 |
| --- | --- | --- |
| `size()` | 頂点数 | $O(1)$ |
| `next_vertex(v)` | 現在の行き先（$v=-1$ なら $-1$） | $O(1)$ |
| `set_next(v,u)` | $v$ の行き先を $u$ に付け替える（$u=-1$ で終端にする。自己ループも可） | 償却 $O(\log(N+1))$ |
| `set_value(v,x)` | $v$ の値を $x$ にする（値付き版） | 償却 $O(\log(N+1))$ |

### 移動と列挙

| 操作 | 内容 | 時間 |
| --- | --- | --- |
| `to(v,k)` | $k$ 回移動した先（終端に着けば $-1$） | 償却 $O(\log(N+1))$ |
| `jump(v,k)` | 積なし版は `to` と同じ。値付き版は `pair(移動先, 積)` | 積なし: 同上。値付き: 償却 $O(\log(N+1)+\log(k+1))$ |
| `get_path(v,steps)` | $v$ から最大 `steps` 回移動する間の頂点列（始点と終点を含み、$-1$ は含めない） | 出力長 |
| `get_orbit(v)` | $v$ から同じ頂点が再び現れる直前まで（終端があればその前まで）の頂点列 | 償却 $O(\log(N+1))$ ＋出力長 |

### グラフの問い合わせ

| 操作 | 内容 | 時間 |
| --- | --- | --- |
| `same_component(u,v)` | 同じ成分か | 償却 $O(\log(N+1))$ |
| `dist(u,v)` | $u$ から $v$ に着くまでの最小回数。着かなければ $-1$ | 同上 |
| `reachable(u,v)` | `dist(u,v) != -1` | 同上 |
| `cycle_size(v)` | $v$ の成分の閉路の長さ。閉路がなければ 0 | 同上 |
| `cycle_entry(v)` | $v$ から最初に着く閉路上の頂点（閉路上なら $v$ 自身）。閉路がなければ $-1$ | 同上 |
| `is_on_cycle(v)` | $v$ が閉路上か | 同上 |
| `dist_to_cycle(v)` | 閉路に着くまでの回数（閉路上は 0）。閉路がなければ $-1$ | 同上 |
| `orbit_size(v)` | $v$ から出発して現れる相異なる頂点の数（$-1$ は数えない） | 同上 |
| `first_meeting(u,v)` | 2 つの駒を同時に動かして初めて同じ頂点になる回数。なければ $-1$ | 同上 |

### 積と探索（値付き版）

| 操作 | 内容 | 時間 |
| --- | --- | --- |
| `prod(v,k)` | 通った最初の $k$ 頂点（$v$ を含み移動先を含まない）の積 | 償却 $O(\log(N+1)+\log(k+1))$ |
| `prod(v,l,r)` | 訪問順の半開区間 $[l,r)$ の積 | 償却 $O(\log(N+1)+\log(r-l+1))$ |
| `max_right(v,pred,limit)` | `pred(prod(v,k))` が真である最大の $k\le$ `limit` | 償却 $O(\log(N+1)+\log(\mathrm{limit}+1))$ |
| `max_right_jump(v,pred,limit)` | `tuple(k, 移動先, 積)` | 同上 |
| `first_false(v,pred,limit)` | `pred` が初めて偽になる $k$。`limit` まで真なら `nullopt` | 同上 |
| `min_steps(v,pred,limit)` | `pred` が初めて真になる $k$。`limit` までなければ `nullopt` | 同上 |

述語の条件や戻り値の詳細は [DynamicDoubling](https://mkr33m.github.io/mkreem_library/Algorithm/DynamicDoubling.hpp.html) のページを見てください。

### 仕様の補足

- **頂点の範囲**: 更新元（`set_next` の $v$、`set_value` の $v$）とグラフの問い合わせ（`same_component` から `first_meeting` まで、`get_orbit`）には、実在する頂点 $0..N-1$ だけを渡せます。`set_next` の行き先 $u$、移動・積・探索・`get_path` の始点、`next_vertex` の引数は $-1$ も使えます。範囲外は `std::out_of_range` です。
- **回数の型**: 回数と `limit` は `uint64_t` に収まる非負の整数です（最大 $2^{64}-1$）。符号付きで負の値を渡すと `std::invalid_argument` です。
- **終端 $-1$**: 吸収状態で、`to(-1,k)` は $-1$ です。`jump(-1,k)` は、積なし版では $-1$、値付き版では `(-1, e())` です。`get_path` と `get_orbit` の出力に $-1$ は含まれません。`first_meeting` は、2 つの駒がともに終端に着いても出会いとは数えません。積は存在した頂点の分だけで、終端に着いた後は単位元を掛けたのと同じです。
- **成分**: 閉路を持つ成分と、終端を 1 つ持つ木の成分があります。別々の終端木は別の成分です（`same_component` は偽、`dist` と `first_meeting` は $-1$）。終端木では `cycle_size` が 0、`cycle_entry` と `dist_to_cycle` が $-1$、`is_on_cycle` が偽です。`orbit_size` は終端までに通る頂点の数です。
- **`dist(u,v)`**: $u$ から $v$ に着くのに必要な最小の移動回数で、`dist(u,u)` は 0 です。$v$ が閉路上なら、同じ成分にある限り必ず着きます。$v$ が閉路の外にあれば、$u$ が $v$ に流れ込む側にあるときだけ着きます。
- **`first_meeting(u,v)`**: `to(u,t) == to(v,t)`（かつ $-1$ でない）となる最小の $t\ge0$ です。`first_meeting(u,u)` は 0 です。同じ頂点を別の時刻に通るだけでは出会いません。
- **`get_path(v,steps)`** は、閉路に入る道で大きな `steps` を渡すと、`steps+1` 頂点を返そうとして出力が巨大になります。閉路を 1 周だけ知りたいなら `get_orbit` を使ってください。終端に着く道なら、終端で打ち切られます。
- **閉路の頂点列**: `get_orbit(cycle_entry(v))` は、閉路を $v$ の入口から 1 周した列です（閉路がある成分のとき）。
- **静的な `FunctionalGraph` との違い**: `cycle_id`, `cycle_pos`, `get_cycle`, `get_cycles`, `component_id`, `component_size` はありません。
- **`Doubling` との違い**: 段数の表を持たないので、`reserve`, `max_k`, `to_all`, `jump_all`, `prod_all` はなく、構築時に回数の上限を指定する必要もありません。回数は非負で `uint64_t` に収まる整数（最大 $2^{64}-1$）で、任意精度の整数や無制限の回数ではありません。
- 引数の検査で例外になった `set_next` と `set_value` は、グラフを変更しません。

## 計算量

- 構築は時間・空間とも $O(N)$ です（値付き版は `op` を $O(N)$ 回呼びます）。保持する領域は 1 頂点あたり定数個（値付き版は値 2 個を含む）です。
- 表の各操作の時間は、連続した操作列全体に対する**償却**時間です。1 回の操作が表の値より長くかかることはありえますが、操作列全体では 1 回あたり表のとおりです。`const` の問い合わせも同じ償却の対象です。
- 値付き版の `jump`, `prod`, 探索では、周回の部分だけが、閉路の長さを $c$ として $O(\log(1+k/c))$ 回の `op` です（探索では $k$ は `limit`）。これとは別に、値付きの木の操作に償却 $O(\log(N+1))$ 回の `op` が掛かります。終端に着く木では周回の分は要りません。
- `get_path` は出力長に比例します。

## 仕組み

### 閉路から 1 辺を外した森

各頂点は本当の行き先 `next[v]` を持ちます。そのうえで、閉路ごとにちょうど 1 辺 $r\to b$ を「外した辺」として木の辺から除きます。すると各成分は、辺が常に根に向く根付き木になります。

- 閉路がない成分: 根は $-1$ を行き先に持つ頂点です。
- 閉路がある成分: 根 $r$ の行き先 $b$（外した辺の行き先）は同じ木の中にあり、$b$ から根までの道がちょうど閉路です。

```
5 -> 3 -> 0 -> 1 -> 2 -> 1 -> ...        4 -> 終端
```

上の例で $1\to2$ を外した辺とすると、根 1 の木の辺は $5\to3$, $3\to0$, $0\to1$, $2\to1$ です。外した辺の行き先は $b=2$ で、$b$ から根 1 への道 $2\to1$ に外した辺 $1\to2$ を足したものが閉路です（どの辺を外すかは実装依存で、答えには影響しません）。

辺の向きは常に根へ向いたままなので、根を付け替える操作（evert）が要りません。木の辺の付け替えは、子を親から切り離す cut と、根を別の頂点の子にする link だけです。

### 根からの道を splay 木で持つ

各頂点から根までの道を、根付き Link-Cut Tree（splay 木で道を管理する木）で持ちます。`expose(v)` は、根から $v$ までの道を 1 本の splay 木にまとめて $v$ を根にします。このとき次のことが分かります。

- $v$ の左部分木が、$v$ より根に近い頂点です。
- 木の中の深さ $\mathrm{dep}(v)$（根は 0）は、splay 木の頂点数 $-1$ です。
- 根は、道の先頭の頂点です。

どの問い合わせも、数回の `expose` と、根方向への $k$ 番目の頂点の選択から作れます。

### 移動

$v$ から根までは $\mathrm{dep}(v)+1$ 頂点なので、次のように分けます。

1. $k\le\mathrm{dep}(v)$ なら、$v$ の $k$ 番目の祖先です。
2. そうでなければ、$\mathrm{dep}(v)+1$ 回で外した辺を通って $b$ に着きます。閉路がなければ $-1$ です。
3. 残りの $k'=k-\mathrm{dep}(v)-1$ 回は、$b$ から閉路を回ります。閉路の長さを $c=\mathrm{dep}(b)+1$ として、$b$ の $(k'\bmod c)$ 番目の祖先です。

$k$ が $2^{64}$ に近くても、使うのは剰余だけです。

### 閉路・到達・成分

- **成分**: 2 頂点の根が同じなら同じ成分です。
- **閉路**: $b$ を根の行き先として、`cycle_size` は $\mathrm{dep}(b)+1$ です。`cycle_entry(v)` は $v$ と $b$ の最近共通祖先（LCA）です。$v$ から根へ登って最初に会う閉路上の頂点がこれだからです。入口を $x$ とすると、`dist_to_cycle` は $\mathrm{dep}(v)-\mathrm{dep}(x)$、`orbit_size` はそれに $c$ を足した値です（閉路がなければ $\mathrm{dep}(v)+1$）。
- **到達** `dist(u,v)`: 同じ成分で次のどちらかなら着きます。$v$ が $u$ の祖先（$u$ 自身を含む）なら $\mathrm{dep}(u)-\mathrm{dep}(v)$ 回です。$v$ が閉路上（$b$ の祖先）なら、根まで $\mathrm{dep}(u)$ 回、外した辺で $b$ へ 1 回、閉路を $\mathrm{dep}(b)-\mathrm{dep}(v)$ 回で、合計 $\mathrm{dep}(u)+1+\mathrm{dep}(b)-\mathrm{dep}(v)$ 回です。前者を先に調べるので最小の回数が返ります。

### 合流

2 つの駒は同じ時刻に同じ速さで動くので、深さの差は閉路に入るまで変わりません。同じ成分の $u$, $v$ について、次のとおりです。

- 深さが等しい: 木の中で最近共通祖先に同時に着くので、答えは $\mathrm{dep}(u)-\mathrm{dep}(\mathrm{LCA})$ です。終端木でもこれで求まります。
- 深さが違う: 木の中では絶対に出会えないので、閉路が必要です。閉路上の位置は時刻 $t$ に対して「深さ $-t$ を $c$ で割った余り」で決まるので、$\mathrm{dep}(u)-\mathrm{dep}(v)$ が $c$ の倍数でなければ出会えません。倍数なら、2 つの駒がともに閉路に入った時刻で出会います。$u$, $v$ が閉路の入口に着くまでの回数（`dist_to_cycle` と同じ）を $t_u$, $t_v$ とすると、答えは $\max(t_u,t_v)$ です。閉路がなければ $-1$ です。

### 更新 `set_next(v,u)`

1. $v$ が根でなければ、$v$ を親から切り離します。$v$ の左部分木（根側の頂点）が、独立した木になります。
2. 切った辺が閉路上だったなら（外した辺の行き先 $b$ が $v$ の側にあるなら）、外してあった辺 $r\to b$ が木の辺に変わり、2 つの木がつながって $v$ を根とする 1 つの木に戻ります。
3. $v$ の行き先を $u$ にします。$u$ が別の木にあれば、$v$ を $u$ の子として link します。$u$ が $v$ と同じ木にあるか $u=v$ なら、新しい閉路ができるので、この辺は外した辺として持ちます。$u=-1$ なら $v$ は終端木の根です。

閉路の切断・生成を含めて、cut と link はそれぞれ定数回なので、全体で償却 $O(\log(N+1))$ です。

### 初期状態

入次数 0 の頂点から順に取り除いて（Kahn 法）閉路を見つけ、閉路ごとに 1 辺を外します。さらに重い子をたどる重い道に分け、各道を釣り合った木にして始めます。一直線の鎖でも初期状態は浅く、再帰も深くなりません。$O(N)$ 時間です。

### 積と探索

splay 木の各頂点に部分木の積を持たせます。通る向き（深いほうから根へ）の順で結合するので、非可換でも順序が保たれます。積付きの `jump` は「根までの積、閉路 1 周の積の繰り返し二乗、余りの部分積」を連ねて求めます。`max_right` などの探索は、根までの部分では splay 木を降りて、閉路の周回部分では 1 周の積の 2 冪表を使って二分探索します。詳細は [DynamicDoubling](https://mkr33m.github.io/mkreem_library/Algorithm/DynamicDoubling.hpp.html) のページに書いています。

## 注意

- **`const` の問い合わせも木を組み替えます**。グラフの内容は変わりませんが、内部の優先経路を変えるため、複数のスレッドから同時に呼ぶとデータ競合になります。外部で同期してください。
- **再入は禁止です**。`op`、`e`、探索の述語から、同じオブジェクトのメンバー関数を呼んではいけません。述語の中で更新や問い合わせを呼んだことを検出した場合は `std::logic_error` を投げますが、`op` の中などはすべてを検出できるわけではありません。
- コピーしたグラフは元のグラフと独立です（$O(N)$）。
- 述語は副作用がなく、`pred(e())` が真で、回数を増やすと真から偽へ高々 1 回だけ変わるものにします。`min_steps` だけは例外で、`pred(e())` が真なら 0 を返し、そうでなければ偽から真へ高々 1 回変わるものにします。単調でないと結果は保証しません。
- **値のオーバーフロー**: $k$ が大きいと積に現れる値の個数も巨大になります。`long long` の和などでは、値次第で符号付きオーバーフロー（未定義動作）が起こりえます。`unsigned` 型の加算は数学上の和ではなく $2^w$ を法とした剰余なので、剰余でよい問題にだけ使ってください。mod 付きの値の型を使えば、オーバーフローそのものを避けられます。
- 非可換な演算では、積は常に訪問順の `op(左, 右)` です。`e()` は左右どちらから掛けても値が変わらない単位元にしてください。
- `get_orbit` の長さは最大 $N$ です。大きな成分では出力もそれだけ大きくなります。

## 検証

- [`tests/verify/doubling/abc225_d.test.cpp`](https://mkr33m.github.io/mkreem_library/tests/verify/doubling/abc225_d.test.cpp.html): [AtCoder ABC225 D](https://atcoder.jp/contests/abc225/tasks/abc225_d)。列車の連結と切り離しを、「次」と「前」の 2 つの積なし版で持ち、先頭を `jump` で求めて `get_orbit` で出力します。
- [`tests/verify/doubling/abc357_e.test.cpp`](https://mkr33m.github.io/mkreem_library/tests/verify/doubling/abc357_e.test.cpp.html): [AtCoder ABC357 E](https://atcoder.jp/contests/abc357/tasks/abc357_e)。全頂点を終端で初期化して辺を張り、`orbit_size` の合計を求めます。
- [`tests/verify/doubling/point_set_range_composite.test.cpp`](https://mkr33m.github.io/mkreem_library/tests/verify/doubling/point_set_range_composite.test.cpp.html): [Library Checker Point Set Range Composite](https://judge.yosupo.jp/problem/point_set_range_composite)。一直線の鎖で、アフィン変換の合成（非可換）を `set_value` と `prod` で処理します。`DynamicDoubling` 経由です。
