---
title: Permutation
documentation_of: //Algorithm/Permutation.hpp
---

0 始まりの順列 `std::vector<int> p`（$0,\dots,n-1$ を 1 回ずつ含む）を扱います。ソート後の元の添字、逆順列、合成、累乗（負の指数を含む）、サイクル分解、交換回数、安定な順位を求められます。

`apply_permutation(a, p)` は、新しい列の位置 $i$ に**元の位置 $p[i]$** の要素を置きます。つまり結果を $b$ とすると $b_i=a_{p_i}$ です。`sort_indices` が返す添字列をそのまま渡すと、`a` が整列されます。

同順位を同じ番号にする座標圧縮は [Compression](https://mkr33m.github.io/mkreem_library/Algorithm/Compression.hpp.html) の `compress` を使います。配列の分割・連結・出現位置は [Array](https://mkr33m.github.io/mkreem_library/Algorithm/Array.hpp.html) にあります。

## 使用例

```cpp
#include "Algorithm/Permutation.hpp"
#include <cassert>
#include <string>
#include <vector>

int main() {
    // 並べ替え: order[i] は、整列後の i 番目の元の添字
    std::vector<int> a = {30, 10, 30, 20};
    auto order = stable_sort_indices(a);
    assert(order == std::vector<int>({1, 3, 0, 2}));
    assert(apply_permutation(a, order) == std::vector<int>({10, 20, 30, 30}));

    // 安定順位は全て異なる。compress は同じ値に同じ番号を与える
    assert(stable_ranks(a) == std::vector<int>({2, 0, 3, 1}));
    assert(compress(a) == std::vector<int>({2, 0, 2, 1}));

    // 複数の列を同じ順列で並べ替える。各列は別のオブジェクトを渡す
    std::string label = "abcd";
    reorder_by(order, a, label);
    assert(a == std::vector<int>({10, 20, 30, 30}) && label == "bdac");

    // 逆順列・合成・累乗
    std::vector<int> p = {1, 2, 0, 4, 3};
    assert(inverse_permutation(p) == std::vector<int>({2, 0, 1, 4, 3}));
    assert(permutation_power(p, 2) == std::vector<int>({2, 0, 1, 3, 4}));
    assert(permutation_power(p, -1) == inverse_permutation(p));
    std::vector<int> q = {2, 0, 1, 3, 4};
    // compose_permutations(p, q)[i] = p[q[i]]。p を先に、q を後に適用した結果
    assert(compose_permutations(p, q) == std::vector<int>({0, 1, 2, 4, 3}));
    assert(apply_permutation(apply_permutation(std::string("abcde"), p), q) == "abced");

    // サイクルと交換回数
    assert(permutation_cycles(p) == std::vector<std::vector<int>>({ {0, 1, 2}, {3, 4} }));
    assert(min_permutation_swaps(p) == 3);
    assert(min_permutation_swaps(std::vector<int>({2, 0, 1}), std::vector<int>({0, 1, 2})) == 2);
}
```

## API 早見表

`p`, `q` は 0 始まりの順列、$n$ はその長さです。

| 呼び出し | 戻り値・内容 | 時間 |
| --- | --- | --- |
| `is_permutation_0based(p)` | $p$ が $0,\dots,n-1$ の順列なら真。空列は真 | $O(n)$ |
| `sort_indices(a, comp)` | `a[p[0]], a[p[1]], ...` が `comp` で整列する `p`。同値の順序は不定 | $O(n\log n)$ |
| `stable_sort_indices(a, comp)` | 同値を元の順に保つ `p` | $O(n\log n)$ |
| `inverse_permutation(p)` | $q[p[i]]=i$ となる `q` | $O(n)$ |
| `apply_permutation(a, p)` | $b_i=a_{p_i}$ の列を返す。`p` は `a` と同じ長さの順列 | $O(n)$ |
| `reorder_by(p, cols...)` | 各列を `apply_permutation` の結果で置き換える | 列数 $\times O(n)$ |
| `compose_permutations(p, q)` | $r_i=p_{q_i}$。`apply_permutation(apply_permutation(a,p),q)` と `apply_permutation(a,r)` が一致する | $O(n)$ |
| `permutation_power(p, k)` | 写像 $i\mapsto p_i$ の $k$ 乗 $p^k$。負の $k$ や 0 も可 | $O(n)$（$k$ によらない） |
| `permutation_cycles(p)` | 各サイクルを $i,p_i,p_{p_i},\dots$ の順に並べたもの。最小の添字から小さい順で、固定点も長さ 1 のサイクル | $O(n)$ |
| `min_permutation_swaps(p)` | $p$ を恒等順列にする、任意の 2 位置の交換の最小回数 $n-(\text{サイクル数})$ | $O(n)$ |
| `min_permutation_swaps(from, to)` | 順列 `from` を `to` にする最小交換回数 | $O(n)$ |
| `stable_ranks(a, comp)` | `a[i]` の整列後の位置（$0,\dots,n-1$ で全て異なる）。同値は元の添字順 | $O(n\log n)$ |

`comp` の既定値は `std::less<>` です。`comp` は狭義弱順序で、降順にしたいときは `std::greater<>` を渡します。

## 使い分けと向き

- 向きは $b_i=a_{p_i}$（`p[i]` が元の添字）です。「要素 $i$ が行く先」を表す順列は、`inverse_permutation` で変換してから渡します。$q_{p_i}=i$ となる $q$ を求める問題（AtCoder ABC217 C など）は、`inverse_permutation(p)` そのものです。
- `permutation_power` は、$a$ に `apply_permutation(a, p)` を $k$ 回繰り返した結果と `apply_permutation(a, permutation_power(p, k))` が一致する向きです。$p^{-1}$ は `inverse_permutation(p)` と同じになります。
- `stable_ranks` は `inverse_permutation(stable_sort_indices(a, comp))` と同じです。同じ値に同じ番号が欲しい（座標圧縮、BIT の添字など）ときは `compress` を使います。例えば `{30,10,30,20}` では、`stable_ranks` は `{2,0,3,1}`、`compress` は `{2,0,2,1}` です。
- 交換回数は、2 つの位置を自由に選べる交換の回数です。隣接交換の回数（転倒数）は [Inversion](https://mkr33m.github.io/mkreem_library/Algorithm/Inversion.hpp.html) を使います。

## 制約・注意

- 長さは `int` に収まる必要があります。順列の検査と添字の範囲は `assert` なので、`NDEBUG` ではこの検査が消え、順列でない入力は未定義動作になり得ます。
- `apply_permutation` の `Sequence` は、`size()`、`reserve()`、`push_back()`、添字アクセスを持つ型（`std::vector` や `std::string` など）です。`std::array` は使えません。`compose_permutations(p, q)` は `p` と `q` が同じ長さの順列であることを要求します。
- `reorder_by` に渡す列は、互いに別のオブジェクトで、`p` とも別のものにします。`p` 自身を列に含めると、並べ替えの途中で `p` が書き換わります。各列の長さは `p` と同じにします。
- `sort_indices` と `stable_sort_indices` の `Sequence` は `size()` と添字アクセスを持つ型です。`std::stable_sort` は追加の作業領域を確保できないと、時間が $O(n\log^2 n)$ になる場合があります。
- `permutation_power` の指数は `long long` 全域に対応します。結果は `p` と同じ長さで、$k$ に依存する時間はかかりません。空の順列には空列を返します。
- `min_permutation_swaps(from, to)` は、`from` と `to` が同じ長さの順列であることを `assert` で確かめます。
