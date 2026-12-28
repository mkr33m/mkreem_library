---
title: WeightedAhoCorasick
documentation_of: //String/WeightedAhoCorasick.hpp
---

## 概要

固定した辞書の各登録に重みを持たせ、本文に現れる有効な登録の重みの合計を求めます。登録の重みの変更、無効化、有効化が $O(\log(V+1))$ でできます。使うのは `add`、`build`、`count`、`score`、`set_weight`、`add_weight`、`disable`、`enable` です。

重み $w$ の登録 $P$ は、失敗木で $P$ の終端状態の部分木の全状態から $P$ を接尾辞に持つと見なせます。そこで部分木への加算を、Euler Tour 上の区間加算（差分の Fenwick Tree）で管理します。状態 $v$ の `score(v)` は 1 点の値で、$v$ で終わる一致の重みの合計です。

区間 $[l,r)$ への加算は、差分配列の $l$ に $+c$、$r$ に $-c$ を足す操作です。差分の Fenwick Tree（0-indexed）では、$l$ から `l |= l + 1` で、$r$ から `r |= r + 1` で更新先をたどります。この実装は、$l$ の経路が初めて $r$ 以上になった時点で止めます。その節点は $r$ の経路にも現れ、それ以降は $+c$ と $-c$ が相殺するため、両方とも更新しません。右端 $r$ が状態数 $V$ のときは $-c$ の更新先が存在せず、$l$ 側の更新だけです。根（空文字列）の区間は $[0,V)$ なので、右端の更新は行いません。

## 使用例

```cpp
#include <iostream>
#include "String/WeightedAhoCorasick.hpp"

int main() {
    WeightedAhoCorasick<2, 'a'> dict;
    dict.add("a", 2);   // ID 0
    dict.add("ab", 5);  // ID 1
    dict.build();
    std::cout << dict.count("aab") << '\n';
    std::cout << dict.score(dict.automaton().move(0, "aab")) << '\n';
    dict.disable(1);
    std::cout << dict.count("aab") << '\n';
    dict.set_weight(0, 3);
    std::cout << dict.count("aab") << '\n';
}
```

結果です。`"aab"` には `a` が 2 回、`ab` が 1 回現れます。

```text
9
5
4
6
```

## 操作

```cpp
template<int siz, int base, class T = long long>
class WeightedAhoCorasick;
```

`T` は整数型です。重みの値と結果は `T` に収めてください。内部の差分は `T` に対応する符号なし整数 `U` で保持します。`unsigned char` や `unsigned short` に対応する型では演算時に整数昇格を経ますが、`U` への変換・格納のたびに`U` の値ビット数を $w$ とすると $2^w$ を法とした結果が保持されるので、途中経過がオーバーフローしても、最終結果が `T` に収まれば正しい値になります。文字の変換は [AhoCorasick](https://mkr33m.github.io/mkreem_library/String/AhoCorasick.hpp.html) の既定（$x-\mathrm{base}$、`char` は `base` が $0$ 以上のとき符号なしバイト）で、`Mapper` や `store_matches` は指定できません。

$V$ を状態数、$A$ を登録数、$N$ を本文の長さ、$L$ を登録文字列の長さの合計とします。

| 操作 | 内容 | 時間 |
| --- | --- | --- |
| `add(s, weight = T(1))` | `build` 前。`s` を登録して ID を返す。ID は $0$ から順（最小未使用 ID）。範囲外の文字は `std::out_of_range`。空文字列も可 | 密版の `add` と同じ |
| `build()` | 一度だけ。以後は `add` 不可。登録ごとの区間を保存し、差分を子から親へ一度ずつ集約して Fenwick Tree を線形時間で作る | $O(\mathrm{siz}\,V+A)$ |
| `size()` | 登録数 $A$ | $O(1)$ |
| `weight(id)`、`is_enabled(id)` | 現在の重み、有効かどうか | $O(1)$ |
| `set_weight(id, x)` | 重みを `x` にする | $O(\log(V+1))$ |
| `add_weight(id, d)` | 重みに `d` を足す | $O(\log(V+1))$ |
| `disable(id)`、`enable(id)`、`set_enabled(id, on)` | ID の無効化、有効化。重みは保たれ、再び有効にすると現在の重みで復活する | $O(\log(V+1))$ |
| `score(v)` | 状態 $v$ で終わる一致（$v$ の接尾辞である有効な登録）の重みの合計。`build` 後 | $O(\log(V+1))$ |
| `count(s)` | 本文 `s` の全一致の重みの合計。範囲外の文字で根に戻る。長さが分かり、$V\ge32$ かつ $N\ge\lceil V/2\rceil$ かつ（$N\ge1024$ または $N\ge2V$）のときは前置和を一括で復元して $O(V+N)$ 時間、追加空間 $O(V)$。一括復元でなくても、長さが分かり $N\ge1024$ なら、根を含む $N+1$ 個の位置を 32 個ずつまとめて前置和を求める（追加空間 $O(1)$）。それ以外は 1 文字ずつ `score` を求める。詳しくは表の直後 | 一括復元で $O(V+N)$、それ以外は $O((N+1)\log(V+1))$ |
| `automaton()` | 内部の `AhoCorasick<siz, base>` への `const` 参照。`step`、`move`、`getID`、`subtree_range` などに使う | $O(1)$ |
| `reserve_nodes(n)` | 状態数の領域を確保（`add` 前） | |

`count` の走査方法は次のとおりです。結果と API は、どの方法でも同じです。

- 一括復元: 長さが分かり、上記の条件を満たすとき。
- 32 個ずつの集計: 一括復元の条件を満たさず、長さが分かり $N\ge1024$ のとき。`AhoCorasick` の `tally` で、根を含む $N+1$ 個の Euler Tour の位置を最大 32 個ずつ集め、各位置の Fenwick Tree の前置和を加算します。時間 $O((N+1)\log(V+1))$、追加空間 $O(1)$ です。
- 1 文字ずつ: 長さが分からない列と、上記以外（$N<1024$ で一括復元の条件も満たさない場合）。`score` を $N+1$ 回求めます。
- 本文が `std::string_view` に暗黙変換できる文字列のとき、一括復元と 32 個ずつの集計は [AhoCorasick](https://mkr33m.github.io/mkreem_library/String/AhoCorasick.hpp.html) の `tally` が 8 分割の走査を使います。ただし $N\ge1024$ かつ最長の登録文字列の長さが $\lfloor N/32\rfloor$ 以下のときだけで、そろわないときは逐次走査です。この条件は一括復元や 32 個ずつの集計を選ぶ条件とは独立で、本文が文字列というだけでは常に分割しません。

## 補足

- `id` は $0\le id<A$ とします。範囲外は検査しません。
- 重みの更新は、左端と右端の経路が合流する手前で止まるため、$O(\log(V+1))$ の範囲で追加の加算が少なくなります。`score` は 1 点の前置和で $O(\log(V+1))$ です。
- Euler Tour は登録の有無によらず `build` の中で作られ、`build` 後の最初の照会に作成時間は残りません。
- 重みは ID（登録）ごとです。同じ文字列を二度登録すると別々の重みを持ち、どちらも一致します。
- 無効な ID の重みは `count` と `score` に含まれません。`build` 前の `set_weight` や `disable` は設定だけを変え、`build` でまとめて反映されます。
- 空文字列の登録（重みが有効なとき）は根の `score` に入り、`count` では $N+1$ 回分加わります。
- 重みの既定値は $1$ なので、既定のままなら `count` は有効な登録の出現数です。
- `score(automaton().move(0, s))` は、`s` の末尾で終わる一致だけの重みの合計です。

## Verify

ABC268 G の公開サンプルで、文字列を逆順に登録して `disable`、`enable`、`score` を使い、検証しています。提出が AC になることを確認したものではありません。
