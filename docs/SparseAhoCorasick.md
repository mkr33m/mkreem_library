---
title: SparseAhoCorasick
documentation_of: //String/SparseAhoCorasick.hpp
---

## 概要

文字種が非常に大きいとき（$10^{12}$ 程度の整数、座標圧縮が面倒など）の Aho-Corasick です。完成した遷移表は作らず、本文を読むときに失敗リンクをたどります。共通の API は [AhoCorasick](https://mkr33m.github.io/mkreem_library/String/AhoCorasick.hpp.html) と同じです。ここでは違う点と、よく使う操作だけを説明します。

用途ごとの選び方です。

- 大きな整数や、`<` で比較できる型の列で、出現の有無・個数・位置を調べる: このページの `SparseAhoCorasick`（`contains`、`count`、`count_each`、`count_distinct`、`find_first`、`find_all`、`for_each_match`）
- 文字種が小さい、または全状態と全文字の組を調べる DP（禁止パターンを避ける数え上げなど）: [AhoCorasick](https://mkr33m.github.io/mkreem_library/String/AhoCorasick.hpp.html)。大きな整数は `AhoCorasickAlphabet` で圧縮します
- 登録した全パターンを含む長さ $n$ の列の個数（`count_containing_all`）、完全な遷移表なしの Trie と失敗リンク（`build_links`）: 密版 `AhoCorasick` にだけあります
- パターンの追加・削除は [DynamicAhoCorasick](https://mkr33m.github.io/mkreem_library/String/DynamicAhoCorasick.hpp.html)、登録ごとの重みは [WeightedAhoCorasick](https://mkr33m.github.io/mkreem_library/String/WeightedAhoCorasick.hpp.html)

状態ごとの遷移は次のように持ちます。子が 0 個または 1 個の状態は辺を直接保持します。分岐した状態だけ `std::map` を使います。`build` のとき、整数キーが小さな区間に密集している分岐は、`map` を配列参照に置き換えます。いずれも結果は変わりません。

## 使用例

```cpp
#include <iostream>
#include <vector>
#include "String/SparseAhoCorasick.hpp"

int main() {
    using Seq = std::vector<long long>;
    SparseAhoCorasick<> ac(std::vector<Seq>{Seq{1000000000000LL, 5}, Seq{5}, Seq{5, 7}});
    Seq text{1000000000000LL, 5, 7, 5};
    auto each = ac.count_each(text);
    auto first = ac.find_first(text);
    std::cout << each[0] << ' ' << each[1] << ' ' << each[2] << '\n';
    std::cout << first->l << ' ' << first->r << ' ' << first->id << '\n';
    std::cout << ac.count(text) << '\n';
}
```

結果です。

```text
1 2 1
0 2 0
4
```

`find_first` は終了位置が最小の一致のうち最も長いものを返すので、`{10^12, 5}`（ID 0）が $[0,2)$ で選ばれます。同じ位置で終わる `{5}`（ID 1）も一致しており、`count` はこれも数えます。

## テンプレート引数

```cpp
template<class Key = long long, class Mapper = aho_corasick_detail::AsKey<Key>>
struct SparseAhoCorasick;
```

- `Key` は `operator<` で比較できるコピー可能な型です。同値かどうかも `<` だけで判定するので、既定構築、ハッシュ、`operator==` は要りません。文字番号の範囲に制限はなく、範囲外による例外はありません。
- 既定の `Mapper` は要素を `Key(x)` に変換するだけです。`char` は符号なしバイトとして変換します。`Key` より広い整数を渡すと切り詰められるので、`Key` は十分広い型にします。
- `Key` が 8 バイト以下の整数型のときだけ、前述の配列への置き換えが働きます。それ以外の型は `std::map` のままで、動作と計算量の上界は同じです。
- `store_matches` は常に偽です。`get_idxes` は空で、一致の ID は `match_ids` で得ます。
- 本文やパターンには `std::string` や `std::vector<long long>` などを渡せます。`Key = long long` のままでも文字列を扱えます。

配列に置き換える条件は、分岐の子の個数 $d$ が 8 以上で、キーの最大と最小の差 $\mathrm{span}$ が $2d$ 未満のときです。配列の長さは $\mathrm{span}+1$ なので $2d$ 以下で、領域は辺の数の定数倍に収まります。例えば $d=8$、$\mathrm{span}=15$ なら長さ 16 の配列になります。`add` の途中は、子が 2 個以上の分岐だけが `std::map` を使い、子が 1 個までなら辺を直接保持します。置き換えは `build` が 1 回だけ行います。

## 使える操作

構築（`SparseAhoCorasick<>(M)`、`SparseAhoCorasick<>(patterns)`、`add`、`read`、`build`、`reserve_nodes`）、状態の操作（`size`、`id_count`、`getID`、`to`、`step`、`move`、`failure_link`、`parent`、`depth`、`bfs_order`、`failure_tree`、`subtree_range`）、一致の情報、検索（`contains`、`count`、`count_each`、`count_distinct`、`find_first`、`find_all`、`for_each_match`）、集約（`aggregate`、`longest_match`、`shortest_match`、`match_masks`、`forbidden_states`）は [AhoCorasick](https://mkr33m.github.io/mkreem_library/String/AhoCorasick.hpp.html) と同じ意味と戻り値です。ID の扱い（最小未使用 ID、重複登録）、空パターン、一致の順序も同じです。

密版にだけある次の操作はありません。

- `safe_transitions`、`transition_matrix`
- `build_links`、`count_containing_all`

`to(v, key)` の `key` は `Mapper` を通さない `Key` の値です。`build` 前は Trie の辺（なければ $-1$）、`build` 後は失敗リンクをたどった遷移先です。

長い本文を区間に分けて交互に読む `count`、`count_each`、`count_distinct` の高速化は、密版の文字列入力だけが対象です。疎版は常に先頭から順に読みます。

## 計算量

$V$ を状態数、$L$ を登録文字列の長さの合計、$N$ を本文の長さ、$d$ を 1 状態から出る辺の最大数（根だけなら $0$）とします。$A$ は登録回数、$M$ は ID の枠数です。`Mapper`、`Key` の比較、`aggregate` の演算は $O(1)$ とします。`std::map` の探索は $O(\log(d+2))$ で、これを 1 回の辺の探索の上界とします。子が 1 個以下の状態や、配列に置き換えた分岐では $O(1)$ です。

| 操作 | 時間 |
| --- | --- |
| `add` 全体 | $O(L\log(d+2)+A+M)$ |
| `build` | $O(V+L\log(d+2))$ |
| `parent`、`depth` | 初回 $O(V)$、以後 $O(1)$ |
| `step`、`to` の 1 回 | 最悪 $O((\mathrm{depth}(v)+1)\log(d+2))$ |
| 根からの連続した走査（`count`、`contains`、`find_*`、`move(0, s)`） | 全体で償却 $O((N+1)\log(d+2))$ |
| `move(v, s)` | 開始深さを加えた $O((\mathrm{depth}(v)+N+1)\log(d+2))$ |
| `count_each`、`count_distinct` | $O((N+1)\log(d+2)+V+A+M)$ |
| `find_first`、`find_all`、`for_each_match` | 上の走査に初回 $O(V+A)$ の準備を加える。`find_all`、`for_each_match` は出力する一致の件数も加える |
| `match_ids(v)` | $O(1+Z_v)$（$Z_v$ はその状態での一致件数）。初回のみ `prepare_matches` の $O(V+A)$ が加わる |
| 集約、`forbidden_states` | $O(V+A)$ |

領域は $O(V+A+M)$ で、文字種の大きさに依存しません。

1 回の `step` や `to` は失敗リンクを何度もたどる場合があり、最悪は状態の深さに比例します。本文を先頭から続けて読むと、深さは 1 文字ごとに高々 1 しか増えず、失敗リンクをたどるたびに減るので、失敗回数の合計は本文の長さ以下です。この償却は連続した走査にだけ成り立ちます。全状態と全文字の組を `to` で調べる DP のように、毎回違う状態から呼ぶ使い方では最悪の費用がそのままかかるので、密版（必要なら `AhoCorasickAlphabet` で圧縮）を使います。

## 注意点

- `add` は `build` 前、検索・集約は `build` 後です。`assert` で確認しています。
- 状態数、ID の枠数、登録数は `INT_MAX` 以下で、超えると `std::length_error` です。
- `find_first`、`find_all`、`for_each_match` で `INT_MAX` 文字を読んだ後に、さらに 1 文字を処理しようとすると `std::length_error` です。
- 初回の `parent`、`depth`、`prepare_matches` などは内部の表を作るので、`const` のメンバ関数でも複数スレッドから同時に呼ばないでください。

## Verify

自動検証は ABC362 G の 1 件で、`read` と `count_each` を使います。AtCoder の公開サンプルでの検証で、提出が AC になることを確認したものではありません。Library Checker の Aho Corasick（公式ケース）と ABC419 F の公開サンプルは密版 [AhoCorasick](https://mkr33m.github.io/mkreem_library/String/AhoCorasick.hpp.html) の検証で、疎版は使っていません。

`tests/aho_corasick.cpp` では、小さな乱数の辞書を素朴な全探索と比べています。整数キーの密集、穴、`LLONG_MIN` と `LLONG_MAX` の混在、`operator<` だけを持つ `Key` も含みます。これはリポジトリ内の単体テストで、外部のジャッジでの検証ではありません。
