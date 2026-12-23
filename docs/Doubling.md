---
title: Doubling
documentation_of: //Algorithm/Doubling.hpp
---

## 概要

頂点 $0,\dots,N-1$ のそれぞれに「次の頂点」が決まっているとき、$k$ 回移動した先と、通った頂点の値のモノイド積を $O(\log k)$ で求めます。次の頂点が $-1$ なら終端です。

- 移動先だけが必要: `Doubling<>`
- 移動先に加えて、通った頂点の値の積（和・最小値・合成など）が必要: `Doubling<S, op, e>`
- 「積が条件を満たす最大の回数」の二分探索、全頂点への一括問い合わせ、経路の列挙も使えます。

関連ページの使い分けです。

| 状況 | 使うもの |
| --- | --- |
| 頂点が $0..N-1$ の配列で、同じグラフに何度も問い合わせる | `Doubling` |
| 置換で、逆向きにも進みたい | `BidirectionalDoubling` |
| 頂点数が巨大、または触れる頂点が少ない（整数の状態） | `LazyDoubling` |
| 状態が整数でない、または範囲が巨大 | `SparseDoubling` |
| 終端なしで $k$ が $2^{64}$ 近くになる、サイクルの情報が欲しい | `FunctionalGraph`, `FunctionalGraphMonoid`, `FunctionalGraphGroup` |
| 木の祖先・パス上の移動と積 | `TreeDoubling` |
| 次の頂点や値を途中で書き換える（`set_next`, `set_value`） | [DynamicDoubling](https://mkr33m.github.io/mkreem_library/Algorithm/DynamicDoubling.hpp.html)（本体は [DynamicFunctionalGraph](https://mkr33m.github.io/mkreem_library/Graph/DynamicFunctionalGraph.hpp.html)） |

`Doubling` は構築後に表を書き換えられません。更新と問い合わせが交互に来るときは、上の動的版を使います。動的版は、更新と移動先の問い合わせだけなら償却 $O(\log(N+1))$ です（積や探索は、これに $O(\log(k+1))$ が加わります）。ただし、静的な問い合わせだけなら `Doubling` の表引きの方が単純です。

## 使用例

```cpp
#include <iostream>
#include "Algorithm/Doubling.hpp"

constexpr auto add = [](long long x, long long y) { return x + y; };
constexpr auto zero = [] { return 0LL; };

int main() {
    std::vector<int> p{1, 2, 0};          // 0 -> 1 -> 2 -> 0
    Doubling<> db(p, 100000);             // 100000 回まで問い合わせ可能
    std::cout << db.to(0, 4) << "\n";     // 1
    db.reserve(UINT64_MAX);               // 上限を 64 bit 全域へ拡張（不足段のみ追加）
    std::cout << db.to(0, UINT64_MAX) << "\n";  // 0（UINT64_MAX は 3 の倍数）

    const Doubling<long long, add, zero> agg(p, {10, 20, 30}, 100);
    auto [v, sum] = agg.jump(0, 4);       // v = 1, sum = 10+20+30+10 = 70
    std::cout << v << " " << sum << "\n";
    auto k = agg.max_right(0, [](long long s) { return s <= 55; }, 100);       // 2
    auto f = agg.first_false(0, [](long long s) { return s <= 55; }, 100);     // 3
    auto m = agg.min_steps(0, [](long long s) { return s >= 60; }, 100);       // 3
    std::cout << k << " " << *f << " " << *m << "\n";
    auto [steps, dest, acc] =
        agg.max_right_jump(0, [](long long s) { return s <= 55; }, 100);       // 2, 2, 30
    std::cout << steps << " " << dest << " " << acc << "\n";

    // 終端がある場合
    const Doubling<long long, add, zero> t({1, -1}, {10, 20}, 8);
    auto [v2, s2] = t.jump(0, 5);         // v2 = -1, s2 = 30（存在する頂点 0, 1 の値だけ）
    auto path = t.get_path(0, 5);         // {0, 1}
    std::cout << v2 << " " << s2 << " " << path.size() << "\n";
}
```

出力は `1`、`0`、`1 70`、`2 3 3`、`2 2 30`、`-1 30 2` の順です（`g++ -std=c++20` でコンパイル・実行して確認済みです）。

## 構築

```cpp
template<class S = void, auto op = nullptr, auto e = nullptr>
struct Doubling;

// S = void
Doubling();
Doubling(const std::vector<int>& P, uint64_t max_k = (1ULL << 60) - 1);
void build(const std::vector<int>& P, uint64_t max_k = (1ULL << 60) - 1);

// S != void
Doubling();
Doubling(const std::vector<int>& P, const std::vector<S>& V,
         uint64_t max_k = (1ULL << 60) - 1);
void build(const std::vector<int>& P, const std::vector<S>& V,
           uint64_t max_k = (1ULL << 60) - 1);
void reserve(uint64_t k);
```

- $P_i$ は $-1$（終端）または $0\le P_i<N$。外れると `std::invalid_argument`。空グラフも可。
- モノイド版は `V.size() == N` が必要です（不一致は `std::invalid_argument`）。`op` は結合的で、`e()` が単位元です。交換法則は不要で、`S` は既定構築できなくても構いません。
- `max_k` は問い合わせる回数の上限です。`max_k` を $K$ とおくと、必要な段数は $\max(1,\lceil\log_2(K+1)\rceil)$ で、メモリは段数 $\times N$ です。`max_k = 0` でも 1 段（`next_vertex` 用）は持ちます。
- `reserve(k)` は上限を広げて不足段だけ追加します。縮めることはしません。`build` は上限も含めて作り直します。
- 64 bit 全域を使うなら `UINT64_MAX` を渡します（64 段）。

**オーバーフローに注意**: 段 $b$ には長さ $2^b$ の区間積が入り、構築時に全段を計算します。`max_k` を省略すると $2^{59}$ 個分の積まで作るため、`long long` の加算などでは、実際の問い合わせが小さくても符号付きオーバーフロー（未定義動作）が起こりえます。起こるかどうかは値次第で、必ず起こるわけではありません（値がすべて 0 なら起きません）。必要な回数を `max_k` に渡して段数を減らすか、mod 付きの型を使ってください。`unsigned` 型の加算は数学上の正確な和ではなく $2^w$ を法とした剰余（$w$ はビット幅）で、オーバーフローしても未定義動作にはなりません。剰余で答えてよい問題にだけ使えます。

公開メンバ `N`、`next[b][v]`（$2^b$ 回後の頂点）、`db[b][v]`（モノイド版。$v$ から $2^b$ 頂点分の積）は読み取り専用として扱ってください。

## 操作

| 操作 | 意味 | 時間 |
| --- | --- | --- |
| `size()`, `levels()`, `max_k()` | 頂点数、段数、現在の上限 | $O(1)$ |
| `next_vertex(v)` | 1 回移動した先 | $O(1)$ |
| `to(v,k)` | $k$ 回移動した先 | $O(1+\operatorname{popcount}(k))$ |
| `get_path(v,k)` | 始点・終点を含む頂点列（終端は含めず、そこで打ち切る） | 出力長 |
| `to_all(k)` | 全頂点の移動先 | $O(N(1+\operatorname{popcount}(k)))$ |
| `jump(v,k)` | 非モノイド版は `to` と同じ。モノイド版は `pair(移動先, 積)` | $O(1+\operatorname{popcount}(k))$ |
| `prod(v,k)` | 通った最初の $k$ 頂点（$v$ を含み移動先を含まない）の積 | 同上 |
| `prod(v,l,r)` | 訪問順の半開区間 $[l,r)$ の積 | $O(1+\log(r+1))$ |
| `jump_all(k)`, `prod_all(k)` | 全頂点の `jump`, `prod`（モノイド版） | $O(N(1+\operatorname{popcount}(k)))$ |
| `max_right(v,pred,limit)` | `pred(prod(v,k))` が真である最大の $k\le$ limit | $O(1+\log(\mathrm{limit}+1))$ |
| `first_false(v,pred,limit)` | 初めて偽になる $k$。なければ `nullopt` | 同上 |
| `max_right_jump(v,pred,limit)` | `tuple(k, 移動先, 積)` | 同上 |
| `min_steps(v,pred,limit)` | `pred` が初めて真になる $k$。なければ `nullopt` | 同上 |
| `reserve(k)` | 上限の拡張 | 追加段ごとに $O(N)$ |

- 非モノイド版の `jump_all` は `to_all` の別名です。`prod`, `max_right` 系はモノイド版のみです。
- 積は訪問順に `op(左, 右)` で結合します。非可換でも順序は保たれます。0 回の積は `e()` です。
- 回数は `uint64_t` で受け取ります。符号付き整数を渡すと、負なら `std::invalid_argument` です。
- 回数が `max_k()` を超える、または頂点が $-1$ 未満・$N$ 以上なら `std::out_of_range` です。`prod(v,l,r)` は $l>r$ で `std::invalid_argument`、$r>$ `max_k()` で `std::out_of_range` です。
- 始点 $-1$ は範囲外ではなく、有効な吸収状態です。空グラフ（$N=0$）にも $-1$ なら問い合わせられ、移動先は $-1$、積は `e()`、`get_path` は空です。ただし回数が `max_k()` を超えれば `std::out_of_range` です。

### 終端

$-1$ に着いたら動きません。移動先は $-1$ のままで、積は存在した頂点の分だけです（終端以降は単位元を掛けたのと同じ）。`get_path` の長さは最大でも $k+1$ で、サイクル上を大きな $k$ で歩くと出力が巨大になります。

### 述語探索

`max_right` 系は、`pred(e())` が真で、回数を増やすと真から偽へ一度だけ変わる述語を渡します。`pred(e())` が偽なら `std::invalid_argument` です。`limit <= max_k()` が必要です。

- `max_right` の戻り値が `limit` なら、`limit` 回まで真のままです（終端到達後も積が変わらないので、真のままなら `limit` になります）。
- `first_false` は `max_right + 1` で、`limit` まで真のままなら `std::nullopt` です。`UINT64_MAX` 回目が答えの場合と区別できます。
- `min_steps` は偽から真へ変わる述語用です。`pred(e())` が真なら 0 を返します。

## 計算量

構築は段数を $L=\max(1,\lceil\log_2(K+1)\rceil)$（$K$ は `max_k`）として時間・空間とも $O(NL)=O(N(1+\log(K+1)))$ です。$K=0$ でも 1 段あるので、$N$ に比例する時間・空間がかかります。演算とコピーは定数時間とします。問い合わせは立っているビット数だけ表を引きます。移動先と積の両方が必要なときは `jump` を使うと表を一度だけたどれます。

## テーブルの大きさ

$N=200000$、`long long` の値（`next` は 4 バイト、`db` は 8 バイトで 1 要素 12 バイト）では、テーブルは段数 $\times N\times 12$ バイトです。

| `max_k` | 段数 | テーブル MB |
| --- | --- | --- |
| 省略（$2^{60}-1$） | 60 | 144.0 |
| 200000 | 18 | 43.2 |
| `UINT64_MAX` | 64 | 153.6 |

上の $K=200000$ の例では、必要な回数だけを `max_k` に渡すと、省略時よりテーブルが約 70% 小さくなります。

## 実装メモ

- 構築では、各段の移動先と積を 1 回のループで同時に作ります。算術型（`bool` を除く）の `S` は行を先に確保して代入し、それ以外の型は既定構築を要求せずに値から作ります。
- 移動先だけを持つ版は、終端 $-1$ が 1 つもなければ終端判定を省いた経路を使います。
- `to_all`, `jump_all`, `prod_all` は立っているビットの段ごとに全頂点をまとめて進めます。結果は従来と同じです。
