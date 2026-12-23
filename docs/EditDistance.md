---
title: EditDistance
documentation_of: //String/EditDistance.hpp
---

2 つの列の編集距離（Levenshtein 距離）を求めます。挿入、削除、置換の費用はすべて $1$ で、列 `a` を列 `b` に変える最小の操作回数です。距離だけなら `edit_distance`、距離が上限 `limit` 以下かだけ分かればよいときは `edit_distance_bounded`、実際の操作列が必要なら `edit_script` を使います。文字列（`std::string`、`std::string_view`、文字列リテラル）と、64 bit 以下の整数の列（`std::vector<int>`、配列など）のどちらにも使えます。距離は $64$ 要素ごとのビット並列 DP で求めます。

## 目的別の選び方

| やりたいこと | 使うもの |
| --- | --- |
| 編集距離の値だけ | `edit_distance(a, b)` |
| 距離が $k$ 以下か判定する。列が長く、$k$ が小さい | `edit_distance_bounded(a, b, k)`（$k$ を超えたら $k+1$ を返す） |
| どの位置を削除・挿入・置換するか、操作列を復元する | `edit_script(a, b)` |
| 挿入と削除だけで一致させる（置換なし）、共通部分列を取り出す | [LCS](https://mkr33m.github.io/mkreem_library/String/LCS.hpp.html) の `lcs_length` など |

挿入と削除だけを許したときの距離は $n+m-2\cdot\mathrm{LCS}$ です（$n$、$m$ は 2 つの列の長さ）。置換も許す編集距離にはこの関係は成り立たないので、`edit_distance` を使ってください。

## 使用例

```cpp
#include <iostream>
#include <string>
#include <vector>
#include "String/EditDistance.hpp"

int main() {
    // 距離。文字列リテラルも、整数の列も渡せる
    std::cout << edit_distance("kitten", "sitting") << '\n';  // 3
    std::vector<int> x = {1, 2, 3, 4}, y = {1, 3, 4, 5};
    std::cout << edit_distance(x, y) << '\n';                 // 2（2 を削除し、末尾に 5 を挿入）

    // 上限付き: 距離が limit 以下ならその値、超えたら limit + 1
    std::cout << edit_distance_bounded("kitten", "sitting", 3) << '\n';  // 3
    std::cout << edit_distance_bounded("kitten", "sitting", 1) << '\n';  // 2（距離 3 は上限 1 を超える）

    // 操作列。"abc" を "axcd" に変える
    std::string s = "abc", t = "axcd";
    const char* name[] = {"Match", "Replace", "Insert", "Erase"};
    for (const EditStep& step : edit_script(s, t)) {
        std::cout << name[static_cast<int>(step.op)] << ' ' << step.i << ' ' << step.j << '\n';
    }
    // Match 0 0
    // Replace 1 1
    // Match 2 2
    // Insert -1 3
}
```

## 操作表

`n` を長い方、`m` を短い方の列の長さとします。

| 操作 | 内容 | 戻り値 |
| --- | --- | --- |
| `edit_distance(a, b)` | `a` を `b` にする最小の操作回数。 | `int` |
| `edit_distance_bounded(a, b, limit)` | 距離が `limit` 以下ならその距離、超えるなら `limit + 1`。`limit` は $0$ 以上。 | `int` |
| `edit_script(a, b)` | `a` を `b` に変える最短の操作列を、一致も含めて左から順に 1 つ返す。 | `std::vector<EditStep>` |

`EditStep` は `op`、`i`、`j` を持ちます。`i` は `a` の添字、`j` は `b` の添字で、その操作で使わない側は `-1` です。

| `op` | `i` | `j` | 内容 |
| --- | --- | --- | --- |
| `EditOperation::Match` | `a` の添字 | `b` の添字 | `a[i] == b[j]`。操作回数に数えない。 |
| `EditOperation::Replace` | `a` の添字 | `b` の添字 | `a[i]` を `b[j]` に置換する。 |
| `EditOperation::Insert` | `-1` | `b` の添字 | `b[j]` を挿入する。 |
| `EditOperation::Erase` | `a` の添字 | `-1` | `a[i]` を削除する。 |

操作列では、`-1` を除く `i` と `j` はそれぞれ昇順で、`a` と `b` の全要素をちょうど 1 回ずつ使います。`Match` 以外の個数が編集距離です。最短の操作列は複数ありえて、どれが返るかは仕様としません。操作列は `a` から `b` への向きです。`a` と `b` を入れ替えて呼ぶと、`Insert` と `Erase` の役割は逆になりますが、元と同じ最適解の逆変換が返る保証はありません（距離は同じです）。

## 入力と前提

- **列の型**: 文字列（`std::string`、`std::string_view`、`const char*`、文字列リテラル、`char` の配列）か、`operator[]` と `std::size` が使える 64 bit 以下の整数型の要素の列です。文字列リテラルと `char` の配列は、最初の `'\0'` までを列とみなします。`'\0'` を含む文字列は `std::string` で渡してください。`a` と `b` の要素型が違ってもかまいません（`int` の配列と `std::vector<long long>` など）。比較は `==` です。`std::vector<std::string>` のように、要素が整数でない列は使えません（コンパイルエラー）。
- **長さ**: 各列の長さは `INT_MAX` 未満で、超えると `std::length_error` を送出します。空の列も渡せます。`edit_distance("", "abc")` は $3$ で、`edit_script` は `Insert` を 3 つ返します。
- **`limit`**: $0$ 以上で、`assert` で検査します（`NDEBUG` 下では検査されません）。`INT_MAX` も指定できます。
- **対称性**: `edit_distance(a, b)` と `edit_distance(b, a)` は等しく、`edit_distance_bounded` も同様です。`edit_script` だけは向きがあります。

## 計算量

以下、`n` は長い方、`m` は短い方の列の長さです。いずれも、共通する接頭辞と接尾辞を取り除く $O(n)$ の前処理があります。

| 操作 | 時間 | 追加空間 |
| --- | --- | --- |
| `edit_distance` | $O(n\lceil m/64\rceil)$。整数列では下記の $O((n+m)\log m)$ が加わることがある。 | $O(\lceil m/64\rceil)$ 語に、下記の記号ごとのビット列 |
| `edit_distance_bounded` | 上限 $k=\mathrm{limit}$ が小さいとき（$k=0$ を含む）対角線法で $O(n(k+1))$、そうでなければ `edit_distance` と同じ。 | 小さいとき $O(k+1)$ |
| `edit_script` | $O(nm/64+(n+m)\log(n+1))$。広い整数列（下記）では、各再帰層にさらに $O((n+m)\log(m+1))$ が加わる。 | 再帰を含む作業領域 $O(m+\log(n+1))$、結果 $O(n+m)$ |

**文字列と整数列の違い。** 短い方の各記号について、出現位置のビット列を先に作ります。1 バイトの文字、または短い方の最大値と最小値の差が $256$ 未満の整数列では、$256$ 要素の表で引きます。この場合は、異なる記号の個数を $\sigma$ として、ビット列に $O(\sigma\lceil m/64\rceil)$ 語を使い、時間は $O(n\lceil m/64\rceil)$ のままです。値が大きく離れた整数列では、記号を `std::map` で探すので、長い方の要素ごとに $O(\log m)$ が加わります。時間は $O(n\lceil m/64\rceil+(n+m)\log m)$、ビット列に使う空間は $O(m+\lceil m/64\rceil)$ 語です。値の種類が多い整数列は、座標圧縮して小さい範囲に直しても同じ結果になります。

**上限付きの使い分け。** `edit_distance_bounded` は、まず長さの差が `limit` を超えれば即座に `limit + 1` を返します。次に共通の接頭辞・接尾辞を除き、残りの長い方が `limit` 以下なら通常の距離計算に切り替えます。そうでなければ、残りの短い方の長さを $m'$ として、`limit` が $\max(32,\lfloor m'/32\rfloor)$ 以下なら、編集回数ごとに各対角線で最も先に進める位置だけを更新する対角線法で求めます。それより大きいときは、ビット並列の計算に切り替えて $\min(\mathrm{limit}+1,\text{距離})$ を返します。そのため、`limit` が小さく列が非常に長いときに有利で、`limit` が長さに近いときは `edit_distance` と同じ程度です。リポジトリのベンチマークには、500000 文字の列と `limit` が 20 のものがあります。

**復元の使い分け。** `edit_script` は、DP の表を持たない Hirschberg 法で復元します。距離だけの計算に対する定数倍の保証はありません。距離だけで足りるなら、`edit_distance` の方が速くメモリも少なく済みます。距離が `limit` 以下であることを確かめてから復元したいときは、先に `edit_distance_bounded` で調べると、不要な復元を避けられます。

## 注意点

- 費用はすべて $1$ 固定です。操作ごとに費用を変える、隣接する文字の入れ替えを許す、といった変種は扱いません。
- `edit_script` の結果の要素数は $n$ 以上 $n+m$ 以下です。長い列で使うときは、メモリに注意してください。

## Verify

- 距離: AIZU DPL_1_E（`tests/verify/strings_basis/DPL_1_E.test.cpp`）
- 上限付き: AtCoder ABC386 F（`tests/verify/strings_basis/abc386_f.test.cpp`）
- 回帰テスト: `tests/strings_basis.cpp`。素朴な DP との比較（距離、上限付き、操作列の整合性）、文字列と整数列（符号付き・符号なし、極端な値）、長さ 64 の前後、500000 文字・上限 2 の確認。
