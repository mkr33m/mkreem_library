---
title: next_combination
documentation_of: //Algorithm/next_combination.hpp
---

## 概要

$N$ 個から $K$ 個を選ぶ組合せを列挙します。最初の選び方を `{0, 1, ..., K-1}` とし、`next_combination` が真を返す間、次の組合せを使えます。

このヘッダは [combinatorial_enumeration](https://mkr33m.github.io/mkreem_library/Algorithm/combinatorial_enumeration.hpp.html) を読み込む互換ヘッダです。旧来の `#include "Algorithm/next_combination.hpp"` と `next_combination` の使い方は変わりません。`prev_combination`、固定長の配列版、マスク版、順位の計算などは統合先のページを参照してください。

## 使用例

```cpp
#include <iostream>
#include <vector>
#include "Algorithm/next_combination.hpp"

int main() {
    std::vector<int> idx{0, 1};
    do {
        std::cout << idx[0] << ' ' << idx[1] << '\n';
    } while (next_combination(idx, 4));
    // 0 1
    // 0 2
    // 0 3
    // 1 2
    // 1 3
    // 2 3
}
```

長さが決まっているときは `std::array` も使えます。

```cpp
#include <array>
#include <iostream>
#include "Algorithm/next_combination.hpp"

int main() {
    std::array<int, 2> idx{0, 1};
    int count = 0;
    do {
        ++count;
    } while (next_combination(idx, 4));
    std::cout << count << ' ' << idx[0] << ' ' << idx[1] << '\n';
    // 6 2 3
}
```

## 仕様

選び方は辞書順に進みます。

```cpp
bool next_combination(std::vector<int>& idx, int N);
template <std::size_t K>
bool next_combination(std::array<int, K>& idx, int N);
```

`idx` の長さを $K$、`idx[j]` を $i_j$ として $0\le K\le N$、$0\le i_0<\cdots<i_{K-1}<N$ とします。この条件は検査しません。次があれば `idx` を更新して `true`、最後なら `idx` を変更せず `false` を返します。$K=0$ の組合せは空列の一通りで、`false` を返します。

時間は 1 回あたり最悪 $O(K+1)$、追加空間は $O(1)$ です。

## Verify

[AtCoder ABC263 C](https://atcoder.jp/contests/abc263/tasks/abc263_c) の公開サンプルで確認します。統合先のほかの列挙は [combinatorial_enumeration](https://mkr33m.github.io/mkreem_library/Algorithm/combinatorial_enumeration.hpp.html) を参照してください。
