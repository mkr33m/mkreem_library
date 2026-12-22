---
title: ZobristHash
documentation_of: //Others/ZobristHash.hpp
---

## 概要

値ごとにランダムなハッシュを割り当て、配列の接頭辞や区間に現れる集合・多重集合が等しいかをハッシュの比較で判定します。新しく書くときは `ZobristContext<T>`（64 bit）を使い、衝突をさらに減らしたいときは `ZobristContext<T, 128>` にします。従来の `ZobristHash<T>` は 31 bit のままで、`val` が `int`、列が `std::vector<ll>` という以前の形で使えます。ファイル末尾で `detail/zobrist_queries.hpp` を読み込むため、`#include "Others/ZobristHash.hpp"` だけで `ZobristDistinct` なども使えます。C++17 が必要です。

| 求めたいこと | 使うもの |
| --- | --- |
| 接頭辞に現れる集合の一致（重複は無視） | `hash_pref_xor`。衝突を許さないなら `PrefixSetEquality` |
| 区間の多重集合（出現回数も区別）の一致 | `ZobristPrefix`（`hash_pref_sum` の差） |
| 区間内で出現回数が奇数の値の集合 | `hash_pref_parity` の XOR |
| 任意の区間に現れる異なる値の集合 | `ZobristDistinct`。クエリを先にすべて渡せるなら `zobrist_distinct_queries` |
| 追加・削除のある集合・多重集合 | `ZobristSet`、`ZobristMultiSet` |
| 一点更新や交換のある列、盤面 | [DynamicZobristHash](https://mkr33m.github.io/mkreem_library/Others/DynamicZobristHash.hpp.html) |

添字は 0-indexed、区間は半開区間 $[l,r)$ です。接頭辞の列は長さ $n+1$ で、添字 $i$ が $[0,i)$ に対応し、先頭は $0$ です。異なる配列を比べるときは、同じコンテキスト（乱数表）から得た値どうしを比べます。

## 使用例

```cpp
#include "Others/ZobristHash.hpp"
#include <cassert>
#include <vector>

int main() {
    std::vector<int> a{1, 2, 1, 3}, b{2, 1, 2};
    ZobristContext<int> ctx(a, b);  // 比較する配列の値をまとめて登録する。以降は同じ ctx を使う

    // 接頭辞の集合: a[0,3) = {1,2,1} と b[0,2) = {2,1} はどちらも集合 {1,2}
    const auto xa = ctx.hash_pref_xor(a);
    const auto xb = ctx.hash_pref_xor(b);
    assert(xa[3] == xb[2]);

    // 区間の多重集合: a[0,2) = {1,2} と b[1,3) = {1,2}
    ZobristPrefix<int> pa(ctx, a), pb(ctx, b);
    assert(pa.equal(0, 2, pb, 1, 3));

    // 区間の集合（異なる値を一度ずつ）: a[1,4) = {2,1,3}
    ZobristDistinct<int> da(ctx, a);
    assert(da.get(1, 4) == ctx.hash_set({2, 1, 3}));

    // 衝突しない判定: a の先頭 3 個の集合 {1,2} と b の先頭 2 個の集合 {1,2} は等しい。
    // a の先頭 4 個の集合 {1,2,3} と b の先頭 3 個の集合 {1,2} は異なる
    PrefixSetEquality<int> exact(a, b);
    assert(exact.equal(3, 2) && !exact.equal(4, 3));

    // 多重集合の更新: {1,1,2,3} から 1 を 2 個消すと {2,3}
    ZobristMultiSet<int> ms(ctx, a);
    ms.erase(1, 2);
    assert(ms.hash() == ctx.hash_multiset({2, 3}));
}
```

Verify の ABC 250 E は `hash_pref_xor`、ABC 367 F は `dense` と `ZobristPrefix` を使っています。

## 操作早見表

$n$ は配列の長さ、$U$ は登録数 `size()`、$A$ は構築時に渡した要素の総数、$q$ はクエリ数です。$L$ は値から ID を求める 1 回の辞書引きで、`dense` と整数型は期待 $O(1)$、`<` だけの型は $O(\log(U+2))$ です。配列 `a` は `std::vector<T>`、`ids` は `std::vector<int>` で渡します。コンテキストが 128 bit のときは、`ZobristPrefix<T, 128>` のように型の `Bits` を合わせます。

### コンテキスト

| 操作 | 内容 | 時間 |
| --- | --- | --- |
| `ZobristContext<T> ctx(a, b, ...)` | 渡した配列（`begin()`・`end()` を持つ範囲）の全要素を登録する。配列は 0 個以上 | 整数型は期待 $O(A+1)$、`<` だけの型は $O(A\log(A+1))$ |
| `ZobristContext<T>::from_seed(seed, a, b, ...)` | seed を指定して構築する | 同上 |
| `ZobristContext<T>::dense(m, seed)` | 整数型の $0\le x<m$ を、ID = 値として登録する。`seed` は省略できる | $O(m+1)$ |
| `register_value(x)` | 未登録なら登録して ID を返す。登録済みなら ID を返すだけ | 償却 $O(L)$ |
| `id(x)`、`find_id(x)`、`encode(a)` | 値から ID を求める。未登録のとき `id` と `encode` は例外、`find_id` は $-1$ を返す | $O(L)$、$O(L)$、$O(nL)$ |
| `val(x)`、`val_id(k)` | 値 `x`、ID `k` のハッシュ | $O(L)$、$O(1)$ |
| `size()`、`seed()`、`shares_table(other)` | 登録数、seed、`other` と表を共有しているか | $O(1)$ |
| `position_key(i, k)` | 位置 `i` に ID `k` を置いたときのキー。`ZobristBoard` が使う | $O(1)$ |

### 配列全体・接頭辞

返す列を `p`（長さ $n+1$、`p[0]` は $0$）とします。

| 操作 | 内容 | 時間 |
| --- | --- | --- |
| `hash_pref_xor(a)` | `p[i]` は `a[0,i)` の異なる値のハッシュの XOR（集合）。`p[r] ^ p[l]` は区間の集合にならない | $O(nL)$ |
| `hash_pref_sum(a)` | `p[i]` は `a[0,i)` の全出現の和（多重集合）。`p[r] - p[l]` が $[l,r)$ のハッシュ | $O(nL)$ |
| `hash_pref_parity(a)` | `p[i]` は全出現の XOR。`p[r] ^ p[l]` は $[l,r)$ で奇数回現れる値のハッシュ | $O(nL)$ |
| `hash_set(a)`、`hash_multiset(a)` | 配列全体の集合（XOR）と多重集合（和）。`hash_pref_xor(a)`、`hash_pref_sum(a)` の末尾と同じ | $O(nL)$ |
| `hash_pref_xor_ids(ids)` など `_ids` 付き | `encode(a)` の結果を渡す版。辞書引きを省ける | $O(n)$ |

### 区間クエリ

`from_ids` は `encode(a)` の結果から作ります。

| 型・関数 | 内容 | 時間 |
| --- | --- | --- |
| `ZobristPrefix<T>(ctx, a)`、`ZobristPrefix<T>::from_ids(ctx, ids)` | 区間の多重集合。`get(l, r)` は $[l,r)$ のハッシュ。`equal(l, r, other, L, R)` は別の配列 `other` の $[L,R)$ と長さ・ハッシュが一致するか、`equal(l, r, L, R)` は同じ配列内の比較。`size()` は長さ | 構築 $O(nL)$、他は $O(1)$ |
| `ZobristDistinct<T>(ctx, a)`、`ZobristDistinct<T>::from_ids(ctx, ids)` | 区間の集合。`get(l, r)` は $[l,r)$ の異なる値のハッシュの XOR。`size()` は長さ | 構築 $O(nL+n\log(n+2))$、`get` $O(\log(n+2))$ |
| `zobrist_distinct_queries(ctx, a, ranges)`、`zobrist_distinct_queries_from_ids(ctx, ids, ranges)` | `ZobristDistinct::get` と同じ値をオフラインで求める。`ranges` は `std::vector<std::pair<int, int>>` の半開区間 $[l,r)$ で、結果は同じ順の `std::vector` | 全体で $O(nL+(n+q)\log(n+2))$ |
| `PrefixSetEquality<T>(a, b)`、`PrefixSetEquality<T>::from_ids(ia, ib, universe)` | `equal(x, y)` は `a` の先頭 $x$ 個と `b` の先頭 $y$ 個の集合が一致するか。ハッシュを使わず衝突しない。`universe` は ID の個数（`ctx.size()`） | $n$、$m$ を `a`、`b` の長さとして、構築は整数型で期待 $O(n+m+1)$、`<` だけの型は `a` の整列を含めて $O(1+n\log(n+2)+(n+m)L)$。`from_ids` は作業配列の初期化を含めて $O(n+m+\mathrm{universe}+1)$ 時間、追加の一時領域は $O(\mathrm{universe}+1)$。`equal` は $O(1)$ |

全出現の XOR に、区間内で直前にも同じ値がある出現のハッシュをもう一度 XOR すると、異なる値を 1 回ずつ XOR した結果になります。`ZobristDistinct` は直前の位置を鍵にしたウェーブレット行列、オフライン版は右端の昇順に Fenwick 木でこれを数えます。`PrefixSetEquality` は、`a` の接頭辞の集合が初出順に伸びる列になることを使い、`b` の接頭辞の値がすべて `a` にあり、初出順の番号の最大値が種類数に一致するときだけ `a` の接頭辞と一致とみなします。

### 集合・多重集合

`ZobristSet<T> s(ctx)` は空、`ZobristSet<T> s(ctx, a)` は `a` の値で初期化します（構築 $O(U)$、$O(U+nL)$）。`ZobristMultiSet<T>` も同じです。値 `x` を渡す関数には、ID `k` を渡す `insert_id` などの `_id` 版があり、時間は $O(1)$ です。ただし、構築後に登録された値の ID を `insert`・`replace`（`_id` 版を含む）で初めて格納するとき、内部の個数配列を延ばす必要があれば、通常の時間に最悪 $O(U)$ が加わります。

| 操作 | 内容 | 時間 |
| --- | --- | --- |
| `insert(x, n=1)` | `n` 個追加する。集合では $n>0$ を 1 個とみなす。変化したら `true`、`n=0` は何もしない | $O(L)$ |
| `erase(x, n=1)` | `n` 個削除する。足りなければ何もせず `false`。集合では $n>0$ を 1 個とみなす | $O(L)$ |
| `replace(x, y, n=1)` | `x` の `n` 個を `y` に移す。集合では $n>0$ を 1 個とみなし、`y` が既にあれば異なる値の数が 1 減る。`x == y`、`n=0`、`x` が足りないときは何もせず `false` | $O(L)$ |
| `count(x)`、`contains(x)` | 個数（`std::uint64_t`）、1 個以上あるか。未登録の値は 0 個として扱う | $O(L)$ |
| `size()`、`distinct_size()`、`empty()` | 総個数（集合では異なる値の数と同じ）、異なる値の数、空か | $O(1)$ |
| `hash()` | 集合は異なる値のハッシュの XOR、多重集合は個数 × ハッシュの和 | $O(1)$ |
| `clear()` | 空にする | $O(U)$ |

## 制約・計算量・注意点

### 幅と型

| 型 | `hash_type`（列・和の型） | `val` の型 | 備考 |
| --- | --- | --- | --- |
| `ZobristHash<T>`（`ZobristContext<T, 31>` と同じ型） | `long long` | `int` | 各値は $[0,2^{31}-1]$。和は桁あふれしない |
| `ZobristContext<T>` | `std::uint64_t` | `std::uint64_t` | 和は mod $2^{64}$ |
| `ZobristContext<T, 128>` | `ZobristWord128` | `ZobristWord128` | `lo`、`hi`（各 `std::uint64_t`）を持つ。`+`、`-`、`^`、`std::uint64_t` 倍は成分ごとに計算し、`==`、`!=` もある。`<` や `std::hash` はない |

`Bits` は 31、64、128 のいずれかです。`ZobristSet` と `ZobristMultiSet` は 64 / 128 bit だけで使えます。`T` は 64 bit 以下の整数型か、コピーできて `operator<`（狭義弱順序）を持つ型です。後者に `==` は要らず、比較が $O(1)$ でない型ではその分が $L$ に掛かります。

### 登録・共有・seed

- 比較する配列の値は最初にまとめて登録するか、あとから `register_value` で足します。登録済みの値の ID とハッシュは変わりません。ID は $[0,U)$ の連番で、整数型は構築時に渡した順の初出順、`<` だけの型は構築時の値の昇順、あとから足した値は末尾に付きます。
- コンテキストのコピーは同じ表を共有します。`ZobristPrefix` や `ZobristSet` などは内部にコピーを持つので、`register_value` の結果がそのまま見えます。
- 配列版の戻り値、`ZobristPrefix::get`、`ZobristDistinct::get`、集合の `hash()` は、同じ表から得たものどうしだけ比べられます。別々に構築したコンテキストの値は比べないでください。このページの型で表の違いを検査するのは `ZobristPrefix::equal` だけで、違うと `std::invalid_argument` を投げます。
- seed を省くと `std::random_device` を元にした値になり、構築のたびに変わります。`from_seed(seed, ...)` で固定すると再現できます。ハッシュは seed と ID だけで決まるので、同じ seed・同じ登録順なら別のコンテキストでも同じ値になりますが、表は共有されず `shares_table` は偽です。
- `dense(m)` は ID = 値なので辞書引きがなく、領域は $O(m)$ です。値域は固定で、範囲外の値は `find_id` が $-1$、`id`・`register_value`・各走査が `std::out_of_range` です。
- 同じ配列を何度も走査するなら、`encode(a)` で ID 配列にして `_ids` 版を使うと、辞書引きが 1 回で済みます。

### 集合の走査と世代配列

`hash_set` と `hash_pref_xor`（`_ids` 版を含む）は、初出の判定に表が持つ世代配列（値ごとに最後に見た走査の番号を持つ配列）を使います。そのため呼び出しごとに配列を消す必要はありません。ただし `const` 関数なのにこの配列を書き換え、配列はコンテキストのコピー間で共有されます。同じ表を使うコンテキストをスレッド間で同時に呼ぶとデータ競合になるので、並行して使うならスレッドごとに別のコンテキストを作るか、排他制御してください。`register_value` も表を変更するため、他のどの関数とも並行できません。配列の大きさは `unsigned` を $U$ 個で、最初の集合走査で確保され、登録が増えると次の走査で延びます。この確保・延長（`resize`）と、世代番号が `unsigned` を一周したときの全消去（`fill`）では、通常の時間に追加で最悪 $O(U)$ かかります。`hash_multiset`、`hash_pref_sum`、`hash_pref_parity`、`ZobristSet` などは使いません。

### 衝突

ハッシュは、値ごとの乱数を独立な一様乱数とみなした確率的な判定で、一致しても衝突の可能性があります。異なる二つの集合が衝突する確率は、31 bit で約 $2^{-31}$、64 bit で約 $2^{-64}$ です（128 bit はさらに小さくなります）。31 bit のまま大量の比較をする提出では、偽陽性に注意してください。

31 bit の和は `long long` の通常の加算です。64 bit の和は mod $2^{64}$、128 bit は上下を別々に mod $2^{64}$ で計算します。64 / 128 bit では、異なる二つの多重集合について、値ごとの個数の差のすべてを割り切る最大の 2 冪を $2^s$ とします（異なるので $s<64$）。乱数を独立な一様乱数とみなしたモデルでは、1 成分（64 bit は全体、128 bit は上下の一方）が衝突する確率は $2^{s-64}$、128 bit で上下が同時に衝突する確率は $2^{2(s-64)}$ です。ただし実装が独立性を保証するわけではなく、これは目安です。個数の差に奇数がある通常の入力は $s=0$ で、1 成分の確率は上で述べた $2^{-64}$ です。$s>0$ になるのは差がすべて偶数という例外的な入力に限られます。長さ $n$ の配列から作る限り $2^s\le n$ なので確率は高々 $n/2^{64}$ ですが、`ZobristMultiSet::insert(x, c)` に $2^{32}$ を超えるような個数 `c` を直接入れる極端な使い方では、無視できなくなります。XOR を使う集合（`ZobristSet`、`hash_pref_xor`）は影響を受けません。

### 空間

保持空間は、コンテキストが $O(A+U)$、`ZobristPrefix` が $O(n+1)$、`ZobristDistinct` が $O(n\log(n+2))$、オフライン版が $O(n+q)$、`PrefixSetEquality` が $O(n+m)$、集合・多重集合が $O(U)$ です。列を返す関数は出力に $O(n+1)$ を使います。

### 例外

いずれも `NDEBUG` に関係なく投げます。

| 例外 | 条件 |
| --- | --- |
| `std::out_of_range` | 未登録の値（`id`、`val`、`encode`、値を渡す走査・構築、`insert`、`replace`）、範囲外の ID（`val_id`、`_ids` 版、`_id` 版、`from_ids`、`position_key`）、範囲外の添字・区間（`ZobristPrefix`、`ZobristDistinct`、`zobrist_distinct_queries`、`PrefixSetEquality::equal`）、`dense` の値域外 |
| `std::invalid_argument` | 表を共有しない `ZobristPrefix::equal`、`universe` が負の `PrefixSetEquality::from_ids` |
| `std::length_error` | ID が `int` に収まらない、`dense(m)` の `m` が負、または $m>0$ で $m-1$ が `T` の最大値を超える（8 bit の `unsigned char` でも $m=256$ は可）、配列長が `int` を超える（`ZobristDistinct`、オフライン版、`PrefixSetEquality`、31 bit の和） |
| `std::overflow_error` | `ZobristMultiSet` の総個数が $2^{64}-1$ を超える |
