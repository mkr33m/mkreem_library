---
title: DynamicSegtree
documentation_of: //DataStructure/DynamicSegtree.hpp
---

## 概要

座標が $10^{18}$ や負の値にまで広がる疎な列で、一点の更新と、座標の半開区間 $[l,r)$ の積（和・最小値・関数合成など、結合的な演算）を求めます。実際に `set` / `add` した座標（登録点）だけに節点を作るため、座標の範囲が巨大でも、メモリは登録点の数に比例します。未登録の座標の値は単位元 `e()` です。

適した場面と、他のライブラリとの使い分けは次のとおりです。

| 状況 | 使うもの |
| --- | --- |
| 座標が小さく、全て配列で持てる | [Segtree](https://mkr33m.github.io/mkreem_library/DataStructure/Segtree.hpp.html) |
| 座標が大きい・負・疎で、最新の状態だけを使う | この `DynamicSegtree` |
| 問い合わせの座標が先に全て分かる | [座標圧縮](https://mkr33m.github.io/mkreem_library/Algorithm/Compression.hpp.html)して `Segtree`（軽い） |
| 過去の版を残して問い合わせる | [PersistentSegtree](https://mkr33m.github.io/mkreem_library/DataStructure/PersistentSegtree.hpp.html) |
| 区間更新（遅延）が必要 | [LazySegtree](https://mkr33m.github.io/mkreem_library/DataStructure/LazySegtree.hpp.html)（座標は配列の添字） |

演算は非可換でもかまいません。値は座標の昇順に畳み込みます。C++17 以降で使えます。

## 使用例

```cpp
#include <iostream>
#include "DataStructure/DynamicSegtree.hpp"

long long plus(long long a, long long b) { return a + b; }
long long zero() { return 0; }
bool le10(long long s) { return s <= 10; }

int main() {
    // 座標 [0, 10^18) の疎な列。未登録の座標は 0
    DynamicSegtree<long long, plus, zero> seg(1000000000000000000LL);
    seg.set(5, 3);
    seg.set(1000000000000LL, 4);
    seg.set(999999999999999999LL, 6);
    seg.add(5, 2);                        // 座標 5 の値は 3 + 2 = 5

    std::cout << seg.get(5) << '\n';                       // 5
    std::cout << seg.get(6) << '\n';                       // 0（未登録）
    std::cout << seg.prod(0, 1000000000001LL) << '\n';     // 9（5 + 4）
    std::cout << seg.prod(6, 1000000000000LL) << '\n';     // 0（[6, 10^12) に登録点なし）
    std::cout << seg.all_prod() << '\n';                   // 15
    std::cout << seg.size() << '\n';                       // 3（登録点の数）

    // 先頭から和が 10 以下に収まる限界。座標 999999999999999999 を足すと 15 になる
    std::cout << seg.max_right<le10>(0) << '\n';           // 999999999999999999
    // 末尾から和が 10 以下に収まる限界。座標 5 を足すと 15 になる
    std::cout << seg.min_left<le10>(1000000000000000000LL) << '\n';  // 6

    std::cout << seg.erase(5) << ' ' << seg.erase(5) << '\n';        // 1 0
    std::cout << seg.size() << '\n';                       // 2
}
```

非可換な演算では、座標の昇順に畳み込みます。座標の範囲は 2 引数のコンストラクタで指定できます（負の座標も可）。

```cpp
#include <iostream>
#include <string>
#include "DataStructure/DynamicSegtree.hpp"

std::string cat(const std::string& a, const std::string& b) { return a + b; }
std::string nil() { return {}; }

int main() {
    DynamicSegtree<std::string, cat, nil> t(-100, 100);  // 座標 [-100, 100)
    t.set(40, "c");
    t.set(-5, "a");
    t.set(0, "b");
    std::cout << t.all_prod() << '\n';     // abc（座標の昇順）
    std::cout << t.prod(-5, 1) << '\n';    // ab
    t.add(0, "x");                         // 座標 0 の値は cat("b", "x") = "bx"
    std::cout << t.prod(-5, 1) << '\n';    // abx
}
```

## 操作早見表

$K$ は登録点の数、$B$ は座標の型のビット幅（`long long` なら $64$）、$M$ は前回の `clear` 以降（なければ構築以降）の登録点の最大同時数です。`set` / `add` の $O(B)$ は、既存の座標への操作なら最悪、新規登録では `pool_` の再確保を含めた償却です（下の「計算量と前提」を参照）。

| 操作 | 内容 | 時間 |
| --- | --- | --- |
| `DynamicSegtree(n)` | 座標 $[0,n)$ の空の列 | $O(1)$ |
| `DynamicSegtree(l, r)` | 座標 $[l,r)$ の空の列 | $O(1)$ |
| `size()` / `empty()` | 登録点の数 / 登録点がないか | $O(1)$ |
| `reserve(points)` | 登録点 `points` 個分の節点を確保する | $O(\text{points})$ |
| `clear()` | 全ての登録点を消す | $O(M+1)$ |
| `set(i, x)` | 座標 `i` の値を `x` にする（未登録なら登録する） | $O(B)$（新規登録は再確保込みの償却） |
| `add(i, x)` | 座標 `i` の値を `op(現在の値, x)` にする（未登録なら登録して値を `x` にする） | $O(B)$（新規登録は再確保込みの償却） |
| `erase(i)` | 座標 `i` の登録を消し、消したら真を返す | $O(B)$ |
| `get(i)` | 座標 `i` の値（未登録なら `e()`） | $O(B)$ |
| `prod(l, r)` | 座標 $[l,r)$ の積（登録点がなければ `e()`） | $O(B)$ |
| `all_prod()` | 全登録点の積（なければ `e()`） | $O(1)$ |
| `max_right<f>(l)` / `max_right(l, f)` | `f(prod(l, r))` が真となる最大の `r` | $O(B)$ |
| `min_left<f>(r)` / `min_left(r, f)` | `f(prod(l, r))` が真となる最小の `l` | $O(B)$ |

非負の座標が $[0,C)$ に収まるなら、深さは $\lceil\log_2 C\rceil$ 以下なので $B$ を $\log_2 C$ に読み替えられます。負の座標を含むと、符号ビットの違いから $B$ 段になることがあります。

## 仕様

```cpp
template <class S, auto op, auto e, class Coord = long long>
class DynamicSegtree;
```

- `op` は結合的な二項演算、`e()` は両側単位元を返す関数です。`op` と `e` の渡し方と制約は [Segtree](https://mkr33m.github.io/mkreem_library/DataStructure/Segtree.hpp.html) と同じで、C++17 では関数ポインタを使います。
- `Coord` は座標の型で、`bool` 以外の整数型です。符号なしでもかまいません。
- 座標は半開区間 $[\text{left},\text{right})$ に入る必要があります。`DynamicSegtree(n)` は $[0,n)$、`DynamicSegtree(l, r)` は $[l,r)$ で、$l\le r$ を `assert` で検査します。上端の `right` 自体は登録できません（`long long` で $[-2^{63},2^{63}-1)$ を指定すると、最大の座標は $2^{63}-2$ です）。

### 操作

```cpp
explicit DynamicSegtree(Coord n);
DynamicSegtree(Coord l, Coord r);
std::size_t size() const;
bool empty() const;
void reserve(std::size_t points);
void clear();
void set(Coord i, S x);
void add(Coord i, S x);
bool erase(Coord i);
S get(Coord i) const;
S prod(Coord l, Coord r) const;
S all_prod() const;
template <class F> Coord max_right(Coord l, F f) const;
template <auto f> Coord max_right(Coord l) const;
template <class F> Coord min_left(Coord r, F f) const;
template <auto f> Coord min_left(Coord r) const;
```

- `set`、`add`、`erase`、`get` の座標は $\text{left}\le i<\text{right}$、`prod` は $\text{left}\le l\le r\le\text{right}$ です。範囲外は `assert` で検査します（`NDEBUG` では検査しません）。
- `set` と `add` は、値が `e()` と等しくても座標を登録し、`size()` に数えます。値を消すには `erase` を使います。
- `add(i, x)` は `op(現在の値, x)` の順に適用します。`x` は右側です。登録済みでない座標では、`x` がそのまま値になります。
- `prod(l, r)` は $l\le x<r$ を満たす登録点の値を、座標の昇順に `op` で畳み込みます。$l=r$ や、区間に登録点がないときは `e()` です。
- `all_prod()` は `prod(left, right)` と同じ結果を $O(1)$ で返します。
- `erase(i)` は、登録されていれば削除して真、されていなければ偽を返します。削除した節点は再利用されます。
- `reserve(points)` は節点を $2\cdot\text{points}-1$ 個分、あらかじめ確保します。省略してもかまいません。登録点が多すぎる場合（節点番号が `unsigned` に収まらない場合）は `std::length_error` を送出します。
- `clear()` は全ての登録点と節点を消します。確保した容量は保持します。

### 境界探索

- `max_right(l, f)` は、`f(prod(l, r))` が真となる最大の `r`（$l\le r\le\text{right}$）を返します。登録点だけを調べるので、`f` が偽になる最初の登録点の座標を返します。偽にならなければ `right` です。
- `min_left(r, f)` は、`f(prod(l, r))` が真となる最小の `l`（$\text{left}\le l\le r$）を返します。`f` が偽になる最後の登録点の座標に $1$ を足した値を返し、偽にならなければ `left` です。
- 述語 `f` は `f(e())` が真で、純粋（副作用なし）であり、区間を広げると真から偽へ高々一度だけ変化する（単調な）ものとします。`f(e())` は `assert` で検査します。
- 登録点がない区間は飛ばすので、座標の幅は時間に影響しません。時間は $O(B)$ です。

## 計算量と前提

- 登録点 $K$ 個につき、節点は最大 $2K-1$ 個です。分岐しない経路を省略した（圧縮した）二分トライなので、座標が離れていても節点は増えません。
- 新規登録の `set` / `add` は、節点を保持する `pool_` の再確保を含めて償却 $O(B)$ です。登録点数が十分に入る `reserve` をしてあれば、再確保が起きず最悪でも $O(B)$ です。
- 点操作・区間積・境界探索は、座標の型のビット幅 $B$ に比例します。`op` や述語の評価は $O(1)$ として見積もっています。
- 削除で空いた節点は、次の登録で先に再利用します。登録と削除を繰り返しても、使われる節点数は同時に存在した節点数の最大値で抑えられます。
- `clear` が破棄する節点の数は、前回の `clear` 以降の最大同時登録数 $M$ に比例するので、時間は $O(M+1)$ です。保持している容量は縮まず、過去の最大同時登録数と `reserve` の値に依存します。したがって空間は現在の $K$ ではなく、保持容量の分も使います。
- `S` は節点ごとに保持されます。大きな値を持つ場合は、メモリ使用量に注意してください。

## 注意

- 座標の範囲 $[\text{left},\text{right})$ は、構築時に決まります。後から変更できません。
- 配列の添字ではないので、`Segtree` のように「長さ $N$ の列」ではなく、座標ごとに値が登録された集合として扱います。登録していない座標の `get` は `e()` を返すだけで、登録しません。
- 範囲加算などの区間更新はできません。必要なら座標圧縮と [LazySegtree](https://mkr33m.github.io/mkreem_library/DataStructure/LazySegtree.hpp.html) を使います。

## Verify

- 非可換な区間合成: Library Checker Point Set Range Composite（`tests/verify/segment_variants/point_set_range_composite.test.cpp`、`Coord = int`）
- 回帰: `tests/segment_variants.cpp`（`std::map` との比較。`long long` の最小値・最大値付近や $\pm 2^b$ の座標、文字列連結による非可換演算、符号なし座標、空の座標範囲を含む）
