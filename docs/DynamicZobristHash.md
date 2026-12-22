---
title: DynamicZobristHash
documentation_of: //Others/DynamicZobristHash.hpp
---

列に 1 点更新や 2 要素の交換を行いながら、区間 $[l,r)$ の多重集合が一致するかをハッシュで調べます。`DynamicZobristHash` は更新も区間の取得も $O(\log(n+2))$ です。`ZobristBoard` は区間を持たず、どの位置にどの値があるかまで区別した盤面全体のハッシュを、更新ごと $O(1)$ で保ちます。値の登録と乱数表は [ZobristHash](https://mkr33m.github.io/mkreem_library/Others/ZobristHash.hpp.html) の `ZobristContext<T>` が管理し、このヘッダーが `ZobristHash.hpp` も読み込みます。

| 目的 | 使うもの |
| --- | --- |
| 更新なしで区間の多重集合を比較する | `ZobristPrefix`（取得 $O(1)$） |
| 1 点更新・交換ありで区間の多重集合を比較する | `DynamicZobristHash` |
| 並びも区別して区間を比較する（長さ一定、1 点更新） | [DynamicRollingHash](https://mkr33m.github.io/mkreem_library/String/DynamicRollingHash.hpp.html) |
| 探索中の盤面全体が同じ状態かを判定する | `ZobristBoard` |

## 使用例

```cpp
#include "Others/DynamicZobristHash.hpp"
#include <cassert>
#include <vector>

int main() {
    std::vector<int> a{1, 2, 2, 3}, b{2, 3, 1, 2};
    ZobristContext<int> ctx(a, b);          // a, b の値を登録。ctx のコピーは乱数表を共有する

    DynamicZobristHash<int> ha(ctx, a), hb(ctx, b);
    using Hash = DynamicZobristHash<int>::hash_type;
    assert(ha.equal(0, 4, hb, 0, 4));       // {1,2,2,3} と {2,3,1,2} は並べ替えて一致
    assert(ha.get(0, 1) == hb.get(2, 3));   // {1} と {1}。同じ ctx なら配列が違っても同じ値
    assert(ha.parity(1, 3) == Hash{});      // {2,2} は XOR で打ち消し合って 0

    ha.set(0, 2);                           // ha = {2,2,2,3}
    ha.swap_positions(0, 3);                // ha = {3,2,2,2}
    assert(ha.equal(0, 1, hb, 1, 2));       // {3} と {3}
    assert(!ha.equal(0, 4, hb, 0, 4));      // {3,2,2,2} と {2,3,1,2} は不一致

    ZobristBoard<int> board(ctx, a);        // 盤面 {1,2,2,3}
    auto next = board.preview_swap(0, 3);   // 位置 0 と 3 を交換した後のハッシュ。盤面は変わらない
    board.swap_positions(0, 3);             // 盤面 {3,2,2,1}
    assert(board.hash() == next);
    assert(board.hash() == ZobristBoard<int>(ctx, {3, 2, 2, 1}).hash());
}
```

## 操作早見表

`T` は値の型、`Bits` は 64（既定）または 128、$n$ は列の長さです。時間には値から ID への変換を含みません。ID は `ctx` が値に振る 0 以上の整数で、`ctx.id(x)`、`ctx.encode(values)` で得られます。

### `DynamicZobristHash<T, Bits>`

| 分類 | 操作 | 戻り値・効果 | 時間 |
| --- | --- | --- | --- |
| 構築 | `DynamicZobristHash(ctx, values)`、`DynamicZobristHash::from_ids(ctx, ids)` | 値の列、または ID の列から構築。空列も可 | $O(n+1)$ |
| 参照 | `size()`、`id_at(i)` | 長さ、位置 $i$ の ID（値ではない） | $O(1)$ |
| 更新 | `set(i, value)`、`set_id(i, id)` | 位置 $i$ を書き換える。今と同じなら何もしない | $O(\log(n+2))$ |
| 更新 | `swap_positions(i, j)` | 位置 $i$ と $j$ の要素を交換する。$i=j$ や同じ値なら何もしない | $O(\log(n+2))$ |
| 区間 | `get(l, r)`、`parity(l, r)` | 区間の乱数の和、XOR。空区間は `hash_type{}`（$0$） | $O(\log(n+2))$ |
| 比較 | `equal(l, r, other, L, R)` | 長さが等しく、`get` が一致するか。`other` は同じ乱数表の `DynamicZobristHash`（長さ $m$） | $O(\log(n+2)+\log(m+2))$ |
| 比較 | `equal(l, r, L, R)` | 同じ列の二区間を比較する | $O(\log(n+2))$ |

現在の値そのものを返す操作はありません。値が必要なら呼び出し側の配列も更新します。

### `ZobristBoard<T, Bits>`

| 分類 | 操作 | 戻り値・効果 | 時間 |
| --- | --- | --- | --- |
| 構築 | `ZobristBoard(ctx, values)`、`ZobristBoard::from_ids(ctx, ids)` | 値の列、または ID の列から構築。空列も可 | $O(n+1)$ |
| 参照 | `size()`、`id_at(i)`、`hash()` | 長さ、位置 $i$ の ID、盤面全体のハッシュ | $O(1)$ |
| 先読み | `preview_set(i, value)`、`preview_set_id(i, id)` | 位置 $i$ を書き換えた後の `hash()`。盤面は変わらない | $O(1)$ |
| 先読み | `preview_swap(i, j)` | 位置 $i$ と $j$ を交換した後の `hash()`。盤面は変わらない | $O(1)$ |
| 更新 | `set(i, value)`、`set_id(i, id)`、`swap_positions(i, j)` | 盤面を実際に変更し、`hash()` も更新する | $O(1)$ |

### `get`・`parity`・`equal` の違い

| 操作 | 反映されるもの | 使いどころ |
| --- | --- | --- |
| `get` | 値と個数。和なので並びは無関係 | 区間のハッシュ値を取り出して比べる |
| `parity` | 個数が奇数の値の集合。偶数回の値は消える | 区間のすべての値が偶数回かを `hash_type{}` との比較で調べる |
| `equal` | 長さと `get` | 二区間が並べ替えて一致するか。`parity` は見ない |

`parity` は偶数回の値の違いを見ないので、`parity` が一致しても `equal` は偽になり得ます（`{1,1}` と `{2,2}` など）。

## 制約・例外・計算量

- 位置は $0 \le i < n$、区間は $0 \le l \le r \le n$ の 0-indexed 半開区間 $[l,r)$ です。長さ $0$ の二区間は `equal` が真です。
- 値は先に `ctx` へ登録します。`set` や `preview_set` は登録しません。後から現れる値は `ctx.register_value(x)` で足してください。`ctx` のコピーは乱数表を共有するので、作成済みのオブジェクトにも反映されます。`ZobristContext<T>::dense(U)` は整数 $0,\dots,U-1$ をそのまま ID とし、値域は固定です。
- 別々の列を `equal` で比べるときは、同じ `ctx`（またはそのコピー）から作ります。乱数表が同一でなければ例外で、seed が同じでも別に作った `ctx` は共有になりません。`ZobristBoard` に比較の操作はないので、`hash()` を比べる盤面も同じ `ctx` から作ってください。
- 範囲の検査は `assert` ではなく例外なので `NDEBUG` でも有効です。例外が起きた更新は状態を変えません。
- 空間は ID 列を含めて $O(n+1)$ で、コピーも $O(n+1)$ です（乱数表は共有のまま）。値を受け取る操作に加わる ID 変換は、整数型で期待 $O(1)$、比較のみの型で登録した異なる値の数 $U$ に対し $O(\log(U+2))$ です。`_id` 付きの操作と `from_ids` は変換が不要です。

| 例外 | 条件 |
| --- | --- |
| `std::out_of_range` | 区間が $l>r$ または $r>n$。位置が $n$ 以上（`id_at`、`set`、`set_id`、`swap_positions`、`preview_*`）。未登録の値。範囲外の ID |
| `std::invalid_argument` | `equal` の相手の乱数表が異なる |

## 仕組みと注意

`DynamicZobristHash` は各位置の乱数の和と XOR を持つ Fenwick 木です。`ZobristBoard` は、位置 $i$ に値 $v$ があるときの乱数 $K(i,v)$ を全位置で XOR した値を保ちます。$K$ は位置と値の組を混ぜて作るので並びがハッシュに反映されますが、異なる盤面が同じハッシュになる衝突はあり得ます。位置 $i$ を $v$ から $w$ に変えるときは $K(i,v)$ と $K(i,w)$ を XOR するだけで、交換は 2 位置ぶんを同様に更新します。二次元の盤面は $i=yW+x$ のように一次元に並べて渡します。探索では遷移先を `preview_swap` で先に調べ、未訪問のときだけ `swap_positions` で進められます（Verify の ABC224 D と同じ使い方です）。

`hash_type` は `Bits=64` で `std::uint64_t`、`Bits=128` で `ZobristWord128` です。後者は `lo`、`hi` を持ち、`==`、`!=`、`+`、`-`、`^` を使えますが、`<` も `std::hash` もないので、`set` や `unordered_set` のキーにするには `lo`、`hi` から自分で作ります。引数を省略した旧 `ZobristHash<T>`（31 bit）は渡せません。

ハッシュなので、同じ多重集合や盤面は必ず同じ値になり、異なるものが一致する偽陽性だけが確率的に起こります。1 回の比較で `Bits=64` なら $2^{-64}$ 程度で、`Bits=128` ではさらに小さくなります。$S$ 個の状態を重複判定するなら、誤判定の目安は $S^2/2^{65}$ 程度です。`get` の和は成分ごとに $2^{64}$ を法とするので、比べる二つの区間で値ごとの個数の差がすべて大きな 2 の冪の倍数になる極端な入力では、衝突確率が上がります。個数の差すべてに共通する最大の 2 の冪を $2^k$ とすると、乱数を独立な一様乱数と仮定した各成分の衝突確率の目安は $2^{k-64}$ 程度です（実装が独立性を保証するわけではありません）。
