---
title: PersistentBinaryTrie
documentation_of: //DataStructure/PersistentBinaryTrie.hpp
---

## 概要

非負整数の多重集合を、更新のたびに新しい「版」として残す完全永続のビットトライです。配列の区間や木のパスについて、$k$ 番目、順位、前後の要素、XOR の最小・最大を、過去の版を残したままオンラインで求められます。最新の集合だけを更新すればよいなら、軽くて機能も多い動的版 [BinaryTrie](https://mkr33m.github.io/mkreem_library/DataStructure/BinaryTrie.hpp.html) を使います（「使い分け」を参照）。

- 版は $0$ 始まりの `int` で、版 $0$ は空です。`insert`、`erase`、`erase_all`、`fork`、`xor_all` は、任意の版 `t` から新しい版を作ってその番号を返します。元の版は変わりません。版の番号は、元の版によらず、作った順に $1, 2, \ldots$ です。
- 照会は、版を指す `View` から行います。`t[i]` は版 `i`、`t.range(l, r)` は版 `r` から版 `l` を引いた差分、`t.path(u, v, lca, parent)` は版 `u` と版 `v` を足して、版 `lca` と版 `parent` を引いたものです（引数はすべて版番号）。
- `T` は `bool` 以外の 64 bit 以下の整数型、`Bits`（以下 $B$）は $1$ 以上 `std::numeric_limits<T>::digits` 以下です。既定は `T = unsigned`、`Bits = std::numeric_limits<T>::digits` です。符号付きの `T` でも、値と XOR の `mask` は $0 \le x < 2^B$ の非負にします。
- 順位と添字は 0 始まりで、区間は半開区間 $[l, r)$ です。`mask` を渡す照会は、各要素を `mask` と XOR した集合への操作で、比較も返す値も XOR 後の値です。`argmin_xor` と `argmax_xor` だけは、XOR 前の要素を返します。
- C++17 以上が必要です。

## 使用例

```cpp
#include <iostream>
#include "DataStructure/PersistentBinaryTrie.hpp"

int main() {
    PersistentBinaryTrie<int, 4> t;  // 値は 0 以上 15 以下。版 0 は空
    int v1 = t.insert(0, 5);         // 版 1 = {5}
    int v2 = t.insert(v1, 3, 2);     // 版 2 = {3, 3, 5}
    int v3 = t.insert(v1, 9);        // 版 3 = {5, 9}。版 1 から枝分かれ
    int v4 = t.erase(v2, 3);         // 版 4 = {3, 5}。版 2 から 3 を 1 個消す
    int v5 = t.xor_all(v2, 15);      // 版 5 = {10, 12, 12}。版 2 の全要素を 15 と XOR

    std::cout << t[v2].size() << ' ' << t[v2].count(3) << '\n';    // 要素数と 3 の個数
    std::cout << t[v4].count(3) << ' ' << t[v2].count(3) << '\n';  // 版 2 は削除後も変わらない
    std::cout << t[v5].min() << ' ' << t[v5].count(12) << '\n';    // 最小値と 12 の個数
    std::cout << t[v3].lower_bound(6).value_or(-1) << ' '          // 6 以上の最小
              << t[v1].upper_bound(5).value_or(-1) << '\n';        // 5 より大きい最小。なければ std::nullopt
    std::cout << t[v2].count_less(100) << ' ' << t[v2].count_range(4, 100) << '\n';  // 100 は範囲外でもよい
    std::cout << t[v2].min_xor(6) << ' ' << t[v2].argmin_xor(6) << '\n';  // e ^ 6 の最小と、そのときの e
    auto r = t.range(v1, v2);        // 版 2 から版 1 を引いた {3, 3}
    std::cout << r.size() << ' ' << r.min() << '\n';
}
```

結果です。`min_xor(6)` は、版 2 の `e ^ 6` が 5、5、3 なので 3 で、そのときの `e` が `argmin_xor(6)` の 5 です。

```text
3 2
1 2
10 2
9 -1
3 1
3 5
2 3
```

## 早見表

照会はすべて `View` のメンバーで、`PersistentBinaryTrie` 本体にはありません。版番号 `t` は 0 以上 `version_count()` 未満です。$B$ は `Bits`、$m$ は `a.size()` です。

### 版を作る

更新はすべて新しい版の番号を返し、元の版は変えません。何も変わらない更新でも、呼ぶたびに版が 1 つ増えます。

| 操作 | 内容 | 時間 |
| --- | --- | --- |
| `PersistentBinaryTrie<T, Bits> t` | 版 $0$（空）だけを持つトライを作る | $O(1)$ |
| `PersistentBinaryTrie<T, Bits> t(a)`、`t.build(a)` | `std::vector<T>` の `a` から、版 $i$ が `a[0, i)` の多重集合になるように $m$ 個の版を作る。以前の版は捨てる | $O(mB)$ |
| `insert(t, x, n = 1)` | 版 `t` に `x` を `n` 個足す。$n \ge 0$ で、$n = 0$ は `fork` と同じ | 償却 $O(B)$（$n = 0$ は償却 $O(1)$） |
| `erase(t, x, n = 1)` | 版 `t` から `x` を `n` 個消す。`n` 個に満たなければ、ある分だけ消す。何も消えなくても新しい版を作る | 償却 $O(B)$ |
| `erase_all(t, x)` | 版 `t` から `x` をすべて消す | 償却 $O(B)$ |
| `xor_all(t, mask)` | 版 `t` の全要素を `mask` と XOR した版 | 償却 $O(1)$ |
| `fork(t)` | 版 `t` と同じ内容の新しい版 | 償却 $O(1)$ |
| `version()`、`version_count()` | 最新の版番号、版の個数（`version() + 1`） | $O(1)$ |

`reserve(k)` は、版 $0$ を除く `k` 個の版まで（節点は変更のある更新 `k` 回ぶん）、再確保なしで作れるように容量を確保します。すでにある版も数えた合計で、縮めません。`clear()` は版 $0$ だけに戻します。以前の版と、それを指していた `View` は使えなくなります。

### 版を選ぶ

`View` を返します。どれも $O(1)$ で、型は `View<1>`、`View<2>`、`View<4>` なので `auto` で受けます。

| 操作 | 多重集合 | 個数の型 |
| --- | --- | --- |
| `t[i]` | 版 `i` | `int` |
| `t.range(l, r)` | 版 `r` − 版 `l` | `int` |
| `t.path(u, v, lca, parent)` | 版 `u` + 版 `v` − 版 `lca` − 版 `parent` | `long long` |

### 照会（`View`）

`mask` は省略すると 0 で、渡すと各要素を `mask` と XOR した集合への照会になります。時間は、`size`、`empty` が $O(1)$、それ以外は $O(B)$ です（`range` は約 2 倍、`path` は約 4 倍の定数）。前後検索と `count_range` は、根からの走査を 2 回行います。

| 目的 | 使うもの | 備考 |
| --- | --- | --- |
| 要素数、空か | `size()`、`empty()` | $O(1)$ |
| `x` の個数、あるか | `count(x)`、`contains(x)` | 範囲外の `x` は 0 個 |
| $k$ 番目 | `kth_smallest(k, mask)`、`kth_largest(k, mask)` | 0 始まりで、`kth_largest(0)` が最大。$k$ は 0 以上 `size()` 未満 |
| 最小、最大 | `min(mask)`、`max(mask)` | 空でないこと |
| `x` との XOR の最小、最大 | `min_xor(x)`、`max_xor(x)`、`argmin_xor(x)`、`argmax_xor(x)` | 前の 2 つは XOR した値、後ろの 2 つはその要素。空でないこと |
| 順位 | `count_less(x, mask)`、`count_less_equal`、`count_greater`、`count_greater_equal` | `x` 未満、以下、より大きい、以上の個数 |
| 区間の個数 | `count_range(l, r, mask)` | 値が $[l, r)$ にある個数。$l \ge r$ なら 0 |
| 前後の要素 | `lower_bound(x, mask)`、`upper_bound`、`prev`、`floor` | `x` 以上で最小、より大きい最小、未満で最大、以下で最大。なければ `std::nullopt` |

## 使い方

以降のコードは、include と `main` を省略します。

### 単一の版

`t[i]` は版 `i` の多重集合です。更新が返した番号を控えておけば、過去の版を何度でも照会できます。最新の版は `t[t.version()]` です。使用例の `t[v2]` や `t[v5]` がこの使い方です。

### 配列の区間

`PersistentBinaryTrie<T, Bits> t(a)` は、版 $i$ を `a[0, i)` の多重集合にします（版 $0$ は空）。このとき、$0 \le l \le r \le$ `a.size()` なら `t.range(l, r)` が `a[l, r)` の多重集合で、差分の条件も満たします。`l == r` は空の `View` なので、`kth_smallest` などの前に `empty()` で確かめます。

```cpp
std::vector<int> a = {5, 3, 8, 3, 1};
PersistentBinaryTrie<int, 4> t(a);  // 版 i は a[0, i)。値は 0 以上 15 以下
auto r = t.range(1, 4);             // a[1, 4) = {3, 8, 3}
r.kth_smallest(1);                  // 3。小さい方から 0 始まりで 1 番目
r.count_range(4, 9);                // 1。値が [4, 9) にある個数（8 だけ）
r.lower_bound(4);                   // std::optional に入った 8。4 以上の最小
```

### 木のパス

根から各頂点 `v` までの値の多重集合を、版 `ver[v]` として作ります。親の版に `insert` するだけなので、親を先に処理する順（頂点番号順や DFS 順）で作ります。根の親は版 $0$（空）とします。頂点 `u` と `v` の LCA を `w` とすると、パス上の値は、版 `ver[u]` + 版 `ver[v]` − 版 `ver[w]` − 版 `ver[parent(w)]` で、`w` の値は 1 回だけ数えられます。これが `t.path(ver[u], ver[v], ver[w], ver[parent(w)])` です。LCA は [EulerTourIndex](https://mkr33m.github.io/mkreem_library/Graph/EulerTourIndex.hpp.html) の `lca(u, v)` などで求めます。

```cpp
std::vector<int> parent = {-1, 0, 0, 1}, val = {5, 3, 8, 3}, ver(4);  // 根は 0。parent[v] < v
PersistentBinaryTrie<int, 4> t;
auto ver_of = [&](int v) { return v < 0 ? 0 : ver[v]; };  // 根の親（-1）は版 0
for (int v = 0; v < 4; ++v) ver[v] = t.insert(ver_of(parent[v]), val[v]);

// 頂点 3 から頂点 2 へのパス 3 → 1 → 0 → 2。LCA は 0
auto p = t.path(ver[3], ver[2], ver[0], ver_of(parent[0]));  // 値は {3, 3, 5, 8}
p.size();           // 4（long long）
p.kth_smallest(2);  // 5
p.count(3);         // 2
```

値が辺にあるときは、根の版を `ver[root] = 0` とし、根以外の頂点 `v` の版を、親の版に「親から `v` への辺の値」を `insert` して作ります。パス上の辺の値は `t.path(ver[u], ver[v], ver[w], ver[w])` です。

## 計算量・境界・注意点

### 計算量と領域

| 処理 | 時間 | 増える領域 |
| --- | --- | --- |
| 変更のある `insert`、`erase`、`erase_all`（`n` 個まとめても同じ） | 償却 $O(B)$ | 節点 $B$ 個と版 1 つ |
| `fork`、`xor_all`、$n = 0$ の `insert` | 償却 $O(1)$ | 版 1 つ |
| 何も消えない `erase` | 償却 $O(B)$（先に個数を調べる） | 版 1 つ |
| `build(a)` | $O(mB)$ | 節点 $mB$ 個と版 $m$ 個 |
| `View` の照会 | $O(B)$。`range` は約 2 倍、`path` は約 4 倍の定数 | なし |
| `t[i]`、`range`、`path` | $O(1)$ | なし |

節点は 1 つ 8 バイト、版は 1 つ 12 バイト（`T` が 8 バイトなら 16 バイト）です。$B = 30$ で、変更のある更新が $2 \times 10^5$ 回なら、節点は約 48 MB、版は約 2.4 MB です。時間も領域も $B$ に比例するので、`Bits` は値の上限に合わせて小さくします（$10^9$ 以下なら 30）。`build` と `reserve` は容量を先に確保します。更新の回数が分かるなら `reserve` で、再確保と、そのときの一時的なメモリの増加を避けられます。`reserve(k)` は合計の容量を指定するので、`build(a)` のあとに $d$ 回の更新を足すなら `reserve(a.size() + d)` です。

### 境界と前提

- **版番号と更新**: `insert` などの `t` は省略できません。最新の版を使うなら `t.version()` を渡します。`insert` と `erase` の `n` は 0 以上で、大きくても時間は変わりません。`erase` は、消せたかどうかを戻り値から判別できません（常に新しい版の番号を返します）。必要なら、先に `count` で調べます。
- **値と `mask`**: `insert`、`erase`、`erase_all`、`xor_all` の値と、照会の `mask`、`min_xor` などの `x` は、$0 \le x < 2^B$ の非負です。版番号の範囲も含め、違反は `assert` で検査するだけです。`NDEBUG` を定義すると検査されず、結果は保証されません。
- **閾値**: `count`、`contains`、順位（`count_less` など）、`count_range`、前後検索の `x`、`l`、`r` は、`std::numeric_limits<X>::is_integer` が真になる整数型 `X` なら何でもよく（`T` より広くてもよい）、負数や $2^B$ 以上の値も渡せます。数として比較するので、`count_less` は負数で 0、$2^B$ 以上で `size()` です。`count` は範囲外なら 0 個、`contains` は `false` です。`count_range(l, r)` は $l \ge r$ なら 0 です。`mask` を付けた閾値は、XOR 後の値と数として比較します。
- **空と $k$**: `kth_smallest`、`kth_largest`、`min`、`max`、`min_xor`、`max_xor`、`argmin_xor`、`argmax_xor` は、`View` が空でないことと、$k$ が 0 以上 `size()` 未満であることが前提です（`assert`）。前後検索は、空でも、条件を満たす要素がなくても `std::nullopt` を返します。
- **差分の前提**: `range` と `path` は、合成した多重度が全ての値で非負であることが前提で、守らないと結果は保証されません。`range(l, r)` は、版 `r` が版 `l` から `insert` と `fork` だけで作られていれば満たします。接頭辞の版では $l \le r$ のときです。`xor_all` した版との差は、通常は満たしません。`path` は、「木のパス」の例のように各頂点の版を親の頂点の版への `insert` だけで根から累積して作り、`lca` が `u` と `v` の LCA、`parent` が `lca` の親の版なら満たします。親の版から子の版を作る更新に `erase` や `xor_all` が混ざると、`lca` と `parent` が正しくても満たすとは限りません。
- **個数の型**: `path` の `View<4>` は、個数・順位・`k` が `long long` です。2 つの版を足すので、1 つの版の要素数の上限 `INT_MAX` を超えうるためです。`t[i]` と `range` は `int` で、型は `decltype(v)::count_type` で参照できます。
- **XOR タグ**: `xor_all` は節点を作らず、版ごとに持つ XOR タグを更新するだけです。`insert`、`erase`、照会が扱う値は、いつもタグを適用した後の値です。タグの違う版を `range` や `path` で組み合わせてもよく、多重度の条件もその値についてです。照会の `mask` は、タグとは別に、その 1 回の照会だけに掛かります。
- **例外**: `insert` は、結果の要素数が `INT_MAX` を超えるなら `std::overflow_error` を投げます。版の個数が `INT_MAX` に達したあとの更新、節点の総数が `INT_MAX` を超える更新、`a.size()` や `reserve` の引数が `(INT_MAX - 1) / Bits` を超える指定は `std::length_error` です。通常は先にメモリが尽きます。照会は例外を投げません。
- **`View` の寿命**: `View` は、所有者の `PersistentBinaryTrie` を指すポインタと、版の情報（根、要素数、XOR タグ）の写しを持つ小さな値で、自由にコピーできます。版を追加しても使い続けられます。所有者の破棄と、`clear`、`build`、代入、move による所有者の中身の変更のあとは使えません。

## 使い分け

| やりたいこと | 使うもの |
| --- | --- |
| 最新の集合だけを更新して照会する。要素の `pop`、欠番、列挙、XOR が最小・最大の組、XOR 最小全域木も使いたい | [BinaryTrie](https://mkr33m.github.io/mkreem_library/DataStructure/BinaryTrie.hpp.html)。確保される容量は、同時に存在した異なる値の個数の最大値と `reserve` で決まり、このクラスより軽い。`erase` や `clear` では縮まない |
| 過去の版を残して照会する。任意の版から枝分かれして更新する | `PersistentBinaryTrie` |
| 配列の区間や木のパスの $k$ 番目、順位、前後の要素、XOR 最小をオンラインで答える | `PersistentBinaryTrie` の `range`、`path` |

動的版の `insert` と `erase` は個数を返しますが、このクラスの更新は新しい版の番号を返します。動的版の `pop_*`、`kth_missing`、`mex`、列挙（`for_each` など）、ペアの照会（`min_pair_xor` など）、`xor_mst_cost`、異なる値の個数（`distinct_size` など）は、このクラスにはありません。

## アルゴリズム

経路を複製する永続トライです。木は $B$ 段で、各節点は、その部分木で次のビットが 0 の子の個数だけを持ちます。1 の子の個数は、親の個数との差で求めます。更新では、根から下りる $B$ 個の節点を新しく作ります。更新した側の子は新しい節点で、反対側の子は元の版と共有します。末端の葉は個数だけで表すので、節点を作りません。版は（根、要素数、XOR タグ）の組です。

照会は、根から 1 ビットずつ下りながら、各版の個数を足し引きして合成します。`range` は 2 つ、`path` は 4 つの版の個数の加減算なので、1 つの版と同じ $B$ 段で答えられます。`xor_all` は節点を共有したまま、タグのビットが 1 の段で 0 と 1 の向きを入れ替えて読みます。$k$ 番目は、0 側の個数と $k$ を比べて向きを決めます。

## Verify

- [Library Checker: Range Kth Smallest](https://judge.yosupo.jp/problem/range_kth_smallest)（`tests/verify/binary_trie/range_kth_smallest.test.cpp`）: `PersistentBinaryTrie<int, 30> trie(a)` で版 $i$ を `a[0, i)` にし、各クエリ `l r k` を `trie.range(l, r).kth_smallest(k)` で答えます。値は $2^{30}$ 未満の前提で `Bits = 30` です。

回帰テストの `tests/persistent_binary_trie.cpp` は、要素を `std::vector` で持つ素朴な実装と照合します。乱数の更新列（`insert`、`xor_all`、`fork`、`erase`、`erase_all`）を、最新の版と過去の版の両方から作り、新しい版と元の版の全照会（`mask` 付きを含む）が一致するかを調べます。`unsigned char`（`Bits = 1`）、`int`（`Bits = 7`）、`uint64_t`（`Bits = 64`）で行い、版を追加しても、先に作った `View` が使えることも確かめます。`build` した配列の `range`、`reserve` 後の `View`、`clear` 後の状態、1000 頂点の乱数の木（`Bits = 13`）の `path` も調べます。負数や $2^{64}$ の閾値、`INT_MAX` 個の多重度と `path` の `long long` の個数、`std::overflow_error`、XOR タグのある版どうしの `range` と `path` が境界の確認です。
