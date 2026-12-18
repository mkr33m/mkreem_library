---
title: next_pairing
documentation_of: //Algorithm/next_pairing.hpp
---

## 概要

$2M$ 人を $M$ 組のペアに分ける全パターンを列挙します。各パターンでは `vec[2*i]` と `vec[2*i+1]` が同じペアです。

このヘッダは [combinatorial_enumeration](https://mkr33m.github.io/mkreem_library/Algorithm/combinatorial_enumeration.hpp.html) を読み込む互換ヘッダです。旧来の `#include "Algorithm/next_pairing.hpp"` と `next_pairing` の使い方は変わりません。`prev_pairing`、探索中にペアを加えて取り消す `for_each_pairing`、部分ペアリング、順位の計算などは統合先のページを参照してください。

## 使用例

```cpp
#include <iostream>
#include <vector>
#include "Algorithm/next_pairing.hpp"

int main() {
    std::vector<int> vec{0, 1, 2, 3};
    int count = 0;
    do {
        // (0,1)(2,3), (0,2)(1,3), (0,3)(1,2) を順に処理。
        ++count;
    } while (next_pairing(vec));
    std::cout << count << '\n';
    // 3
}
```

固定長の `std::array` も渡せます。

```cpp
#include <array>
#include <iostream>
#include "Algorithm/next_pairing.hpp"

int main() {
    std::array<int, 4> vec{0, 1, 2, 3};
    next_pairing(vec);
    std::cout << vec[0] << vec[1] << ' ' << vec[2] << vec[3] << '\n';
    // 02 13
}
```

## 仕様

各ペアの小さい要素を先に置き、その小さい要素の昇順に全ペアを並べた置換を、辞書順に列挙します。

```cpp
template <typename T>
bool next_pairing(std::vector<T>& vec);
template <typename T, std::size_t N>
bool next_pairing(std::array<T, N>& vec);
```

`vec` は上記の条件を満たす置換で、全列挙時の初期値は $0,\ldots,2M-1$ の昇順です。この条件は検査しません。`T` にはこれらの非負整数を表現できる整数型を用い、$2M$ は `int` に収めます。

次があれば `vec` を更新して `true`、最後なら変更せずに `false` を返します。長さが 4 未満の列では `false` です。

更新位置を探すために調べた接尾辞の長さを $s$ とすると、1 回あたり時間 $O(s)$ です。$s$ は、次がなく `false` を返す場合の全体の長さも含み、実際に書き換えた長さではありません。全列挙では償却 $O(1)$ です。追加空間は、$2M\le64$ なら定数です。それより大きい場合は、更新に必要な接尾辞だけを一時的に持つため $O(s)$ です。

## Verify

[AtCoder ABC236 D](https://atcoder.jp/contests/abc236/tasks/abc236_d) の公開サンプルで確認します。この問題の検証コードは、同じヘッダの `for_each_pairing` を使います。統合先のほかの列挙は [combinatorial_enumeration](https://mkr33m.github.io/mkreem_library/Algorithm/combinatorial_enumeration.hpp.html) を参照してください。
