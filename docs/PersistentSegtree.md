---
title: PersistentSegtree
documentation_of: //DataStructure/PersistentSegtree.hpp
---

点更新のたびに新しい版を作り、過去のどの版でも参照でき、どの版からでも更新を枝分かれさせられるセグメント木（完全永続）です。各版で区間 $[l,r)$ のモノイド積を求められ、`copy_range` で別の版の区間をそのまま取り込めます。更新で通る経路の節点だけを複製し、残りの部分木は版の間で共有するので、1 回の更新で増える節点は $O(\log N)$ 個です。座標が巨大でも、触れた箇所の分しか節点を作りません。区間の $k$ 番目に小さい値は、先頭から順に要素を足した版を並べて `kth` で求められます。

## 目的別の選び方

| やりたいこと | 使うもの |
| --- | --- |
| 過去の版を参照する、過去の版から分岐して更新する | `PersistentSegtree`（`set` / `add` の最後の引数に版を渡す） |
| 静的な配列の区間 $[l,r)$ で $k$ 番目（$0$ 始まり）に小さい値 | 先頭から $i$ 個を追加した版 $i$ を作り、`kth(l, r, k)` |
| ある版の区間を、別の版の同じ区間に差し替える | `copy_range(l, r, from, t)` |
| 版は不要で、巨大な座標の点更新・区間積だけ | [DynamicSegtree](https://mkr33m.github.io/mkreem_library/DataStructure/DynamicSegtree.hpp.html) |
| 版も座標の疎さも不要な点更新・区間積 | [Segtree](https://mkr33m.github.io/mkreem_library/DataStructure/Segtree.hpp.html) |
| 区間加算・区間代入など区間への更新 | [LazySegtree](https://mkr33m.github.io/mkreem_library/DataStructure/LazySegtree.hpp.html) |
| 静的な列の区間 $k$ 番目 | [WaveletMatrix](https://mkr33m.github.io/mkreem_library/DataStructure/WaveletMatrix.hpp.html)も選択肢。本ページの版を並べる方法でも求められる |

## 使用例

版の番号は、初期状態が $0$、更新のたびに $1,2,\dots$ と増えます。更新関数は作った版の番号を返します。版を省略した操作は最新の版を対象にします。

```cpp
#include <iostream>
#include <vector>
#include "DataStructure/PersistentSegtree.hpp"

long long plus_op(long long a, long long b) { return a + b; }
long long zero() { return 0; }

int main() {
    // 版 0: {3, 1, 4, 1, 5}
    PersistentSegtree<long long, plus_op, zero> seg(std::vector<long long>{3, 1, 4, 1, 5});
    int v1 = seg.set(2, 10);      // 版 1: 版 0 の添字 2 を 10 にする。{3, 1, 10, 1, 5}
    int v2 = seg.add(0, 7, 0);    // 版 2: 版 0 から分岐し、添字 0 に 7 を足す。{10, 1, 4, 1, 5}
    std::cout << seg.prod(0, 5, 0) << ' ' << seg.prod(0, 5, v1) << ' '
              << seg.prod(0, 5, v2) << '\n';                    // 14 20 21

    // 版 3: 版 2 の [1, 3) を版 1 の同じ区間で置き換える。{10, 1, 10, 1, 5}
    int v3 = seg.copy_range(1, 3, v1, v2);
    std::cout << seg.get(2, v3) << ' ' << seg.all_prod(v3) << '\n';  // 10 27

    // 版 3 で、左端 0 からの和が 12 以下に収まる最大の右端
    std::cout << seg.max_right(0, [](long long x) { return x <= 12; }, v3) << '\n';  // 2
    std::cout << seg.version_count() << '\n';  // 4
}
```

区間の $k$ 番目に小さい値は、値を座標圧縮して、先頭から 1 つずつ個数を足していきます。版 $i$ は先頭 $i$ 個を足した状態なので、配列の区間 $[l,r)$ の個数は「版 $r$ − 版 $l$」です。この例は更新のない静的な列が対象です。過去の版から分岐しても既存の後続版は変わらない。変更後の列で同じ方法を使うには、変更位置以降の累積版を作り直す必要がある。

```cpp
#include <algorithm>
#include <iostream>
#include <vector>
#include "DataStructure/PersistentSegtree.hpp"

int add_count(int a, int b) { return a + b; }
int zero_count() { return 0; }

int main() {
    std::vector<int> a = {30, 10, 20, 10};
    std::vector<int> sorted = {10, 20, 30};  // a を昇順・重複なしにした座標
    PersistentSegtree<int, add_count, zero_count> cnt(3);  // 版 0: 個数はすべて 0
    for (int x : a) {
        int i = int(std::lower_bound(sorted.begin(), sorted.end(), x) - sorted.begin());
        cnt.add(i, 1);  // 版 1, 2, 3, 4
    }
    // a[1..4) = {10, 20, 10} の 2 番目（0 始まり）に小さい値
    std::cout << sorted[cnt.kth(1, 4, 2)] << '\n';  // 20
}
```

座標が大きいときは、`Index` に `long long` などを指定します。初期状態は節点を持たないので、$N$ が巨大でも更新した箇所の分だけメモリを使います。

```cpp
#include <iostream>
#include "DataStructure/PersistentSegtree.hpp"

long long plus_op(long long a, long long b) { return a + b; }
long long zero() { return 0; }

int main() {
    PersistentSegtree<long long, plus_op, zero, long long> big(1LL << 40);  // 添字は [0, 2^40)
    std::cout << big.node_count() << '\n';        // 0
    big.set(1LL << 39, 5);
    std::cout << big.node_count() << '\n';        // 41（葉 1 個と、根までの 40 個）
    std::cout << big.prod(0, 1LL << 40) << '\n';  // 5
}
```

## 操作表

$N$ は `size()` です。`t` は版の番号で、$0\le t<$ `version_count()` です。`t` を省略できる操作は、最新の版（`version()`）を対象にします。`op` と述語の評価を $O(1)$ とします。版を追加する操作（`set`、`add`、`copy_range`、`fork`）は、版の配列などの拡張を含めた償却時間です。それ以外は最悪時間です。

| 操作 | 内容 | 時間 |
| --- | --- | --- |
| `PersistentSegtree(n)` | 長さ `n` の単位元列を版 $0$ とする。節点は作らない。 | $O(1)$ |
| `PersistentSegtree(a)` | `std::vector<S>` の `a` を版 $0$ とする。 | $O(N)$ |
| `size()` / `empty()` | 長さ $N$、$N=0$ かどうか。 | $O(1)$ |
| `version()` / `version_count()` | 最新の版の番号、版の個数。`version() == version_count() - 1`。 | $O(1)$ |
| `node_count()` | これまでに作った節点の数。単位元の共有節点は数えない。 | $O(1)$ |
| `fork(t)` | 版 `t` と同じ内容の新しい版を作り、その番号を返す。節点は増えない。 | 償却 $O(1)$ |
| `set(i, x, t)` | 版 `t` の `a[i]` を `x` にした新しい版を作り、番号を返す。`t` は省略可。 | 償却 $O(\log N)$ |
| `add(i, x, t)` | 版 `t` の `a[i]` を `op(a[i], x)` にした新しい版を作る。`t` は省略可。 | 償却 $O(\log N)$ |
| `copy_range(l, r, from, t)` | 版 `t` の $[l,r)$ を、版 `from` の同じ区間で置き換えた新しい版を作る。`t` は省略可。 | 償却 $O(\log N)$ |
| `get(i, t)` | 版 `t` の `a[i]`。`t` は省略可。 | $O(\log N)$ |
| `prod(l, r, t)` | 版 `t` の $[l,r)$ の積。空区間は `e()`。`t` は省略可。 | $O(\log N)$ |
| `all_prod(t)` | 版 `t` 全体の積。`t` は省略可。 | $O(1)$ |
| `max_right(l, f, t)` / `max_right<f>(l, t)` | `f(prod(l, r))` が真となる最大の `r`。`t` は省略可。 | $O(\log N)$ |
| `min_left(r, f, t)` / `min_left<f>(r, t)` | `f(prod(l, r))` が真となる最小の `l`。`t` は省略可。 | $O(\log N)$ |
| `kth(a, b, k)` | 版 `b` と版 `a` の個数の差で、$0$ 始まりの `k` 番目の座標。 | $O(\log N)$ |

`set`、`add`、`copy_range`、`fork` は、どれも新しい版を 1 つ追加して番号を返します。番号は常に直前の `version_count()` と等しくなります。`set(i, x, 0)` のように古い版から作ったときも、新しい版が最新になります。

## 仕様と前提

```cpp
template <class S, auto op, auto e, class Index = int>
class PersistentSegtree;
```

`op` は結合的な二項演算、`e()` は単位元を返す関数です。非可換でもかまいません。積は添字の昇順に結ぶので、`add(i, x)` は `op(a[i], x)`（現在の値が左）です。`op` と `e` は非型テンプレート引数で、C++17 では関数ポインタを渡します。副作用のない純粋な関数にしてください。

- **添字と区間**: `set`、`add`、`get` は $0\le i<N$、`prod` と `copy_range` は $0\le l\le r\le N$、`max_right` の `l` と `min_left` の `r` は $[0,N]$ です。区間は半開 $[l,r)$ です。版の番号は $0\le t<$ `version_count()` です。違反は `assert` で検出されますが、`NDEBUG` 下では検査されません。
- **`copy_range`**: `from` と `t` が同じ版でもかまいません。区間が空か全体のときは、節点は増えず、版だけが 1 つ増えます。それ以外では $O(\log N)$ 個の節点を作り、変更のない部分は共有します。
- **境界探索**: `max_right` は $l\le r\le N$ で `f(prod(l, r))` が真となる最大の `r`、`min_left` は $0\le l\le r$ で真となる最小の `l` を返します。`f(e())` が真で、区間を広げると真から偽へ高々一度だけ変わる純粋な述語が前提です。`f(e())` は `assert` で検査します。述語は関数・ラムダを引数に渡す形のほか、`max_right<f>(l, t)` のようにテンプレート引数で渡す形もあります。
- **`kth`**: 要素が個数を表すときだけ使えます。`op` は加算、`e()` は $0$ で、`S` は `S(0)`、引き算、大小比較ができる型にします。版の番号が範囲内であることと、$0\le k<$ `all_prod(b) - all_prod(a)` は `assert` で検査します。各座標で版 `b` の値が版 `a` 以上であること（`a` から `b` へ `add` で個数を足してきたこと）は検査しないので、呼び出し側で保証してください。`k` は $0$ 始まりで、返すのは座標（添字）です。
- **`Index`**: 添字の型で、既定は `int` です。`bool` 以外の整数型を指定でき、テストでは `int` と `long long` を使っています。$N$ は `Index` で表せる範囲に収めます。
- **例外**: `PersistentSegtree(n)` に負の長さを渡すと、`std::length_error` を送出します。`a.size()` が `Index` に収まらないときも同様です。節点が約 $2^{32}$ 個を超えるときと、版が `int` の上限を超えるときも `std::length_error` を送出します。

## 計算量とメモリ

`set` と `add` は 1 回で最大 $\lceil\log_2 N\rceil+1$ 個の節点を作ります。`copy_range` は区間の境界 2 本の経路ぶん、$O(\log N)$ 個です。節点は `S` の値と子の番号 2 つを持ちます。古い版は解放されないので、メモリは更新回数に比例して増えます。版 $0$ を `a` から作るときの節点は $O(N)$ 個です。節点の領域は少しずつ増え、拡張のたびに過去の版をコピーしません。再帰の深さは $O(\log N)$ です。

`get`、`prod`、`all_prod` は `S` を値で返します。`S` が `std::string` のような大きい型のときは、`op` とコピーの費用も計算量に含めてください。

## Verify

- 区間 $k$ 番目: Library Checker Range Kth Smallest（`tests/verify/segment_variants/range_kth_smallest.test.cpp`）
- 回帰テスト: `tests/segment_variants.cpp`。全版を配列で保持した独立した計算との比較（`set` / `add` / `fork` / `copy_range`、区間積、境界探索、`kth`）、`long long` の疎な座標、文字列連結（非可換）の確認。
