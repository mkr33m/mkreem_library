---
title: SWAG
documentation_of: //DataStructure/SWAG.hpp
---

## 概要

列の先頭・末尾に対する追加と削除を繰り返しながら、**現在の列全体の積**を求めます。モノイドの積が条件で、可換性や逆元は不要です。キューとして使うなら `SWAG`、両端から出し入れするなら `DequeAggregation` を使います。

- `SWAG`: 末尾に追加、先頭を削除。
- `DequeAggregation`: 先頭・末尾の両方に追加と削除。

`op(x, y)` は $x$ の後ろに $y$ を連結した積で、結合律を満たす必要があります。`e()` は単位元で、空の列の積を返すほか、`SWAG` の初期化と `clear` でも使います。

## 使用例

```cpp
#include "DataStructure/SWAG.hpp"
#include <string>

// 1 次関数 x -> a x + b の合成。x を先に適用し、その後に y を適用する。
struct Affine { long long a, b; };
Affine op(Affine x, Affine y) { return {y.a * x.a, y.a * x.b + y.b}; }
Affine e() { return {1, 0}; }

// 非可換な文字列連結。
std::string cat(std::string a, std::string b) { return a + b; }
std::string nil() { return ""; }

int main() {
    SWAG<Affine, op, e> q;
    q.push({2, 1});              // 列: 2x+1
    q.push({3, 0});              // 列: 2x+1, 3x
    Affine f = q.prod();         // {6, 3}、すなわち 3(2x+1) = 6x+3
    long long y = f.a * 1 + f.b; // x = 1 なら 9
    q.pop();                     // 先頭の 2x+1 を削除
    f = q.prod();                // {3, 0}

    DequeAggregation<std::string, cat, nil> d;
    d.push_back("b");
    d.push_front("a");
    d.push_back("c");
    std::string s = d.prod();    // "abc"
    d.pop_front();
    d.pop_back();
    s = d.prod();                // "b"
}
```

## API

どちらのクラスもテンプレート引数は `<class S, auto op, auto e>` です。`op` と `e` は関数（ポインタ）で、`S op(S, S)`、`S e()` の形にします。

| API | 結果 | 対象 |
| --- | --- | --- |
| `push(x)` | 末尾に `x` を追加します。 | `SWAG` のみ |
| `push_back(x)` | 末尾に `x` を追加します。 | 両方。`SWAG` では `push` と同じです。 |
| `push_front(x)` | 先頭に `x` を追加します。 | `DequeAggregation` のみ |
| `pop()` | 先頭を削除します。 | `SWAG` のみ |
| `pop_front()` | 先頭を削除します。 | 両方。`SWAG` では `pop` と同じです。 |
| `pop_back()` | 末尾を削除します。 | `DequeAggregation` のみ |
| `front()` / `back()` | 先頭 / 末尾の要素への `const` 参照。 | 両方 |
| `prod()` / `all_prod()` | 列全体の積を返します。空なら `e()`。同じ操作です。 | 両方 |
| `size()` / `empty()` | 要素数 / 空かどうか。 | 両方 |
| `reserve(n)` | 内部の 2 本の配列に、それぞれ `n` 要素分を確保します。 | 両方 |
| `clear()` | 全要素を削除します。確保済みの容量は残ります。 | 両方 |

空の列に対する `pop*`、`front`、`back` は `assert` で検査されます。変更操作の後は、それ以前に取得した `front()` / `back()` の参照が無効になり得ます。

## 計算量

要素数を $n$ とします。`op`、`e`、`S` のコピー・ムーブが定数時間であると仮定します。

| 操作 | 時間 |
| --- | --- |
| `push*`、`pop*` | 償却 $O(1)$ |
| `prod`、`all_prod`、`front`、`back`、`size`、`empty` | $O(1)$（`prod` は `op` を高々 1 回呼びます） |
| `clear` | 要素数に比例 |
| `reserve(n)` | $n$ に比例 |

空間は $O(n)$ です。1 回の `pop*` が $O(n)$ になることがあるため、各操作の最悪時間ではなく、操作列全体の償却時間で評価してください。

## アルゴリズムの要点

列を「前側」と「後ろ側」の 2 本のスタックに分けて持ちます。前側のスタックは、各要素までの累積積を保持します。`prod` は前側の積の後ろに後ろ側の積を連結して返します。

- `SWAG` では、前側が空のときに `pop` が来ると、削除する先頭の要素を捨て、後ろ側の残り全要素を前側へ移して累積積を作り直します。各要素が移されるのは高々 1 回です。
- `DequeAggregation` では、削除したい側が空のとき、反対側のスタックのうち削除したい側に近い半分から、削除する要素を除いて空の側へ移し、反対側に残った要素の累積積を作り直します。両側がほぼ同じ大きさになるため、償却 $O(1)$ です。

## 注意

- `S` はコピー・ムーブできる型にします。`op` が重いと、再構築の回数に応じて遅くなります。
- 逆元は使わないため、行列積、関数合成、文字列連結のような非可換な積も扱えます。向きは `op(前, 後)` と一致させてください。
