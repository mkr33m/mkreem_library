---
title: Inversion
documentation_of: //Algorithm/Inversion.hpp
---

## 概要

数列の転倒数（$i < j$ かつ $a_i > a_j$ となる組の個数）に関する計算をまとめたものです。必要なものを選んでください。

- 転倒数だけなら `inversion_count`。
- 各要素について、自分より前の大きい要素の数、後ろの小さい要素の数が欲しいなら `inversion_counts`。
- 先頭の要素を末尾へ回す操作を繰り返したときの、すべての回転の転倒数なら `rotation_inversions`。
- 列 `a` を列 `b` に並べ替える隣接スワップの最小回数なら `min_adjacent_swaps`。

同じ値の組は転倒に数えません（狭義の $a_i > a_j$ だけです）。比較には `operator<` しか使いません。

内部の方式は要素の型で分かれます。

- 算術型（`int`, `long long`, `double` など）: [Compression](https://mkr33m.github.io/mkreem_library/Algorithm/Compression.hpp.html) の `compress` で $0, 1, \dots$ の順位に直し（条件を満たす `int` は直さずそのまま使います）、[FenwickTree](https://mkr33m.github.io/mkreem_library/DataStructure/FenwickTree.hpp.html) で数えます。値の大きさや負の値を気にする必要はありません。
- それ以外の型（`std::string` や自作の構造体）: 圧縮せず、添字を安定マージソートしながら数えます。

## 使用例

```cpp
#include <cassert>
#include <string>
#include <vector>
#include "Algorithm/Inversion.hpp"

struct P {
    int key, id;
    bool operator<(const P& o) const { return key < o.key; }  // key が同じなら同値
};

int main() {
    std::vector<int> a{3, 1, 2};
    assert(inversion_count(a) == 2);  // (3,1), (3,2)

    // 各位置を「右端」「左端」とする転倒の個数
    auto c = inversion_counts(a);
    assert((c.greater_left == std::vector<int>{0, 1, 1}));   // 左にある、自分より大きい要素の数
    assert((c.smaller_right == std::vector<int>{2, 0, 0}));  // 右にある、自分より小さい要素の数
    assert(c.total == 2);

    // 左に 1 つずつ回した列: 3 1 2 / 1 2 3 / 2 3 1
    assert((rotation_inversions(a) == std::vector<long long>{2, 0, 2}));

    // 同じ値は転倒ではない
    assert(inversion_count(std::vector<int>{2, 2, 1}) == 2);

    // 文字列など `<` だけで比べられる型も使える
    std::vector<std::string> s{"b", "a", "b", "a"};
    assert(inversion_count(s) == 3);  // (0,1), (0,3), (2,3)
    assert((rotation_inversions(s) == std::vector<long long>{3, 1, 3, 1}));

    // `<` で同値な要素（key が同じ P）は転倒ではない
    std::vector<P> p{ {2, 0}, {1, 1}, {2, 2} };
    assert(inversion_count(p) == 1);  // (p[0], p[1]) だけ
    assert((rotation_inversions(p) == std::vector<long long>{1, 0, 2}));

    // a を b に並べ替える隣接スワップの最小回数。同じ値は出現順に対応させる
    assert(min_adjacent_swaps(std::vector<int>{1, 2, 3}, std::vector<int>{3, 2, 1}) == 3);
    assert(min_adjacent_swaps(std::string("aab"), std::string("baa")) == 2);
    // 多重集合が一致しなければ -1
    assert(min_adjacent_swaps(std::vector<int>{1, 1, 2}, std::vector<int>{1, 2, 2}) == -1);
}
```

## 操作表

`N` は列の長さ、`K` は数え上げに使う添字の値域の大きさです（算術型のみ）。圧縮を省略したときは `K = max(ids) + 1`（`ids` は添字に使う値の列）、圧縮したときは異なる値の個数 `M` で `K = M` です。空の列では `K = 0` とします。詳しくは「実装の経路と使い分け」を参照してください。

| 関数 | 返り値 | 内容 | 時間 |
| --- | --- | --- | --- |
| `inversion_count(a)` | `long long` | 転倒数 | $O(N \log N)$ |
| `inversion_counts(a)` | `InversionCounts` | 位置ごとの転倒数と総数 | $O(N \log N)$。算術型で $K \le 16$ なら数え上げは $O(N)$ |
| `rotation_inversions(a)` | `std::vector<long long>` | 各回転の転倒数 | $O(N \log N)$ |
| `min_adjacent_swaps(a, b)` | `long long` | 隣接スワップの最小回数。不可能なら $-1$ | $O(N \log N)$ |

### InversionCounts

| メンバ | 型 | 意味 |
| --- | --- | --- |
| `greater_left[i]` | `int` | $j < i$ かつ $a_j > a_i$ となる $j$ の個数（$i$ を右端とする転倒） |
| `smaller_right[i]` | `int` | $j > i$ かつ $a_j < a_i$ となる $j$ の個数（$i$ を左端とする転倒） |
| `total` | `long long` | 転倒数の総数。`greater_left` の総和で、`smaller_right` の総和とも等しい |

`a` を安定ソートしたときの $a_i$ の位置（0-indexed の順位）は `i - greater_left[i] + smaller_right[i]` です。同じ値は元の順序のまま並びます。

### rotation_inversions

`rotation_inversions(a)[i]` は、列 $a_i, a_{i+1}, \dots, a_{N-1}, a_0, \dots, a_{i-1}$（左へ $i$ 回回した列）の転倒数です。`[0]` は `a` 自身の転倒数です。先頭の要素 $x$ を末尾へ移すと、転倒数は「$x$ より大きい要素の数」だけ増え、「$x$ より小さい要素の数」だけ減ります。この差分を使い、回転ごとに数え直さずに済ませています。ABC190 F はこの形です。

差分は $x$ の値だけで決まるので、同値な要素は同じ差分になります。算術型では順位ごとの個数の累積和から、それ以外の型では安定マージ後に並ぶ同値群 $[l, r)$ から求めます。群の要素の差分は $(N - r) - l$ です。

### min_adjacent_swaps

- `a` と `b` は同じ型のコンテナ（`std::vector`, `std::string` など）で、`size()`, `value_type`, 範囲 for が使えるものです。型が違うと引数の推論に失敗するので、`std::string("baa")` のように型を揃えてください。
- 同じ値は `a` の出現順に `b` の出現順へ対応させます。これが隣接スワップ回数を最小にする対応で、回数は対応させた順列の転倒数です。
- 長さが違う、または多重集合が一致しない場合は $-1$ を返します。両方が空なら $0$ です。
- 値の比較は `operator<` で行います。型に関係なく、`b` を圧縮して Fenwick tree で数えます。

## 入力の要件

- 引数は `std::vector<T>` です。`T` は `<` で比較できる型です。`std::is_arithmetic_v<T>` が真の型は圧縮と Fenwick tree の経路、偽の型は添字の安定マージの経路を通ります。
- `<` は狭義弱順序である必要があります。`<` でも `>` でもない要素は同値として扱い、転倒に数えません。`0.0` と `-0.0` は同値です。`NaN` を含む列は狭義弱順序にならないので対象外です。
- 要素数は `int` に収まる必要があります。
- 空の列では、転倒数は $0$、`inversion_counts` と `rotation_inversions` は空の結果です。
- 整列済み（`std::is_sorted`）の列は、`inversion_count` が型にかかわらず $O(N)$ で $0$ を返します。`inversion_counts` と `rotation_inversions` にこの早期終了はありません。
- 転倒数の最大値は $N(N-1)/2$ なので、$N < 2^{31}$ なら `long long` に収まります。`greater_left` と `smaller_right` は 1 要素あたり $N - 1$ 以下の `int` です。

## 実装の経路と使い分け

### 算術型

値を順位に直したあと、右から走査して Fenwick tree で「すでに見た、狭義に小さい要素の数」を数えます。

- **添字の値域 $K$**: 数え上げに使う添字は $[0, K)$ の整数です。圧縮を省いたときは $K = \max(\mathrm{ids}) + 1$、圧縮したときは異なる値の個数 $M$ に対して $K = M$ です。$M$ と $K$ は別物で、圧縮を省くと $M$ が小さくても $K$ は大きくなりえます。たとえば $N = 32$、値が $0$ と $31$ だけの `std::vector<int>` は $M = 2$ ですが、圧縮されないので $K = 32$ です。
- **圧縮を省く条件**: `T` がちょうど `int` で、すべての値が $[0, N)$ に収まるときだけ、圧縮せずに値をそのまま添字として使います。このとき $K \le N$ です。`long long`、`unsigned`、`short` などは範囲内でも圧縮します。圧縮後は $K = M \le N$ です。
- **圧縮の方式**: [Compression](https://mkr33m.github.io/mkreem_library/Algorithm/Compression.hpp.html) の実装に従い、整列済みなら $O(N)$ です。整列済みでなく、`T` が `bool` 以外の幅 8 バイト以下の整数型で、最大 − 最小 $< 2N$ のときは直接表を引きます（表の大きさは最大 $2N$）。それ以外は、同じ整数型で $N \ge 1024$ なら基数ソート、残り（`double` など）は `std::sort` です。
- **安定順位（`inversion_counts`）**: 添字ごとの個数の累積和を作り、右から走査しながら各値の末尾側から枠を割り当てて、安定ソート後の位置を求めます。同じ値は右の要素ほど後ろの枠になります。この位置 $\mathrm{rank}$ と、走査中に得た「右にある狭義に小さい要素の数」から `smaller_right[i]` と `greater_left[i] = i - rank + smaller_right[i]` を決めます。
- **狭い値域の適用条件**: 位置別の集計（`inversion_counts`）だけで、$K$ が $2$ 以下、$8$ 以下、$16$ 以下のときは、Fenwick tree の代わりに長さ $2$, $8$, $16$ の固定長の配列を持ちます。配列の $j$ 番目に「右にある、添字が $j$ 未満の要素の数」を保ち、1 要素ごとに全体を更新します。1 要素あたり配列の長さ（最大 $16$）に比例する時間がかかり、$K \ge 17$ では通常の Fenwick tree に戻ります。判定は $K$ で行うので、$M$ が小さくても $K$ が $17$ 以上なら Fenwick tree です。値が $10^9$ のように疎でも、圧縮されれば $K = M$ なので固定長の配列を使えます。
- **変更しない経路**: `inversion_count`、`rotation_inversions` の最初の転倒数、`min_adjacent_swaps` は常に Fenwick tree です。固定長の配列は使いません。`rotation_inversions` の差分は、添字ごとの個数の累積和から $O(N)$ で求めます。

### それ以外の型

比較が重い型（`std::string` など）や、圧縮のために並べ替えたくない型では、値を動かさず添字の列だけを安定マージソートします。

- 隣り合う 2 つの半分が整っていれば（左の最後が右の最初以下）、その区間のマージを省きます。
- マージ中に右の要素が左の残りの先頭より狭義に小さいとき、左の残りはすべて狭義に大きいので、その個数をまとめて加えます。等しいときは左を先に取るので、同値は転倒に数えず、順序も保たれます。
- `inversion_counts` では、右から取った要素ごとに `greater_left` へその個数を足し、整列後の順位から `smaller_right[i] = rank - i + greater_left[i]` を求めます。
- `rotation_inversions` では、整列後の並びで同値な要素を群にまとめ、群ごとの差分 $(N - r) - l$ を全要素へ割り当てます。

### 使い分け

- 転倒数だけなら `inversion_count`。位置別の集計は不要なので、`inversion_counts` より軽く済みます。
- 位置別の値や安定ソート後の位置が欲しいときは `inversion_counts`。値の種類が少ない算術型で最も効きます。
- 整数・実数なら算術型の経路、文字列などは安定マージの経路が自動で選ばれます。経路を指定する必要はありません。

## 計算量

$N$ は列の長さ、$K$ は添字の値域の大きさです（圧縮を省くと $K = \max(\mathrm{ids}) + 1 \le N$、圧縮すると $K = M$、$M$ は異なる値の個数）。どちらでも $K \le N$ です。空の列は $N = 0$、$K = 0$ とします。$K = 1$ のときも入力を 1 回読む計数処理が必要なので、Fenwick tree を使う経路の時間は $O(N \log K)$ ではなく $O(N \log (K + 1))$ と書きます。

| 経路 | 時間 | 追加メモリ |
| --- | --- | --- |
| 算術型の `inversion_count`, `rotation_inversions` | 圧縮 + $O(N \log (K + 1))$ | $O(N)$ |
| 算術型の `inversion_counts`、$K \le 16$ | 圧縮 + $O(N)$（固定長の配列の更新、長さは最大 $16$） | $O(N)$（表は固定長） |
| 算術型の `inversion_counts`、$K \ge 17$ | 圧縮 + $O(N \log (K + 1))$ | $O(N)$ |
| それ以外の型 | $O(N \log N)$ 回の `<` | $O(N)$（添字 $N$ 個と作業領域 $N/2$ 個） |
| `min_adjacent_swaps` | $O(N \log N)$ | $O(N)$ |

追加メモリは、出力の `std::vector` を除いて $O(N)$ です。算術型では次の配列が加わります。

- 添字の列（$N$ 個。圧縮したときの順位列、または元の値そのもの）。
- 累積配列（`inversion_counts` と `rotation_inversions`）: 大きさ $K + 1$。
- Fenwick tree: 大きさ $O(K)$。
- 圧縮の直接表（使うときのみ）: 最大 $2N$ 個。圧縮が終われば解放されます。

$K \le N$ なので、累積配列は高々 $N + 1$ 個、Fenwick tree は $O(K) \subseteq O(N)$ です（$K = N$ のときも、どちらも $O(N)$ です）。直接表は最大 $2N$ 個です。いずれも値そのものの大きさには比例しません。
