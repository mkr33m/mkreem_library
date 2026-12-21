---
title: SparseAhoCorasick
documentation_of: //String/SparseAhoCorasick.hpp
---

## 概要

文字種が非常に大きい（$10^{12}$ 程度の整数、座標圧縮が面倒など）ときの Aho-Corasick です。各状態の遷移を `std::map` で持ち、完成した遷移表は作らず、本文を読むときに失敗リンクをたどります。共通の API は [AhoCorasick](https://mkr33m.github.io/mkreem_library/String/AhoCorasick.hpp.html) と同じです。ここでは違う点と、よく使う操作だけを説明します。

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

## テンプレート引数

```cpp
template<class Key = long long, class Mapper = aho_corasick_detail::AsKey<Key>>
struct SparseAhoCorasick;
```

- `Key` は `operator<` で比較できるコピー可能な型です。文字番号の範囲に制限はなく、範囲外による例外はありません。
- 既定の `Mapper` は要素を `Key` に変換するだけです。`char` は符号なしバイトとして変換します。`Key` より広い整数を渡すと切り詰められるので、`Key` は十分広い型にします。
- `store_matches` は常に偽です。`get_idxes` は空で、一致の ID は `match_ids` で得ます。
- 本文やパターンには `std::string` や `std::vector<long long>` などを渡せます。`Key = long long` のままでも文字列を扱えます。

## 使える操作

構築（`SparseAhoCorasick<>(M)`、`SparseAhoCorasick<>(patterns)`、`add`、`read`、`build`、`reserve_nodes`）、状態の操作（`size`、`id_count`、`getID`、`to`、`step`、`move`、`failure_link`、`parent`、`depth`、`bfs_order`、`failure_tree`、`subtree_range`）、一致の情報、検索（`contains`、`count`、`count_each`、`count_distinct`、`find_first`、`find_all`、`for_each_match`）、集約（`aggregate`、`longest_match`、`shortest_match`、`match_masks`、`forbidden_states`）は [AhoCorasick](https://mkr33m.github.io/mkreem_library/String/AhoCorasick.hpp.html) と同じ意味と戻り値です。ID の扱い（最小未使用 ID、重複登録）、空パターン、一致の順序も同じです。

密版にだけある `safe_transitions` と `transition_matrix` はありません。`to(v, key)` は `build` 前は Trie の辺（なければ $-1$）、`build` 後は失敗リンクをたどった遷移先です。

## 計算量

$V$ を状態数、$L$ を登録文字列の長さの合計、$N$ を本文の長さ、$d$ を 1 状態から出る辺の最大数（根だけなら $0$）とします。$A$ は登録回数、$M$ は ID の枠数です。`Mapper`、`Key` の比較、`aggregate` の演算は $O(1)$ とします。`std::map` の探索は $O(\log(d+2))$ です。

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

## Verify

ABC362 G の公開サンプルで、`read` と `count_each` を使って検証しています。提出が AC になることを確認したものではありません。
