---
title: OnlineLIS
documentation_of: //Algorithm/OnlineLIS.hpp
---

## 概要

数列の末尾へ 1 要素ずつ値を追加しながら、最長増加部分列（LIS）の長さを管理します。`push(x)` は、追加した `x` を終点とする増加部分列の最大長を返します。全体の LIS の長さは `length()` で取得します。

追加の取り消しが必要なら [RollbackLIS](https://mkr33m.github.io/mkreem_library/Algorithm/RollbackLIS.hpp.html)、数列が最初から全部わかっているなら [LIS](https://mkr33m.github.io/mkreem_library/Algorithm/LIS.hpp.html) の `lis_ending_lengths` が使えます。

```cpp
template<class T, bool Strict = true, class Compare = std::less<>>
class OnlineLIS;
```

- `Strict = true` なら狭義増加、`false` なら広義増加です。
- `Compare` は狭義弱順序で、既定は `std::less<>` です。減少列には `std::greater<>` を渡します。
- 型 `T` は指定が必要です。コンストラクタは `explicit OnlineLIS(Compare comp = {})` です。

## 使用例

```cpp
#include <cassert>
#include <functional>
#include <vector>
#include "Algorithm/OnlineLIS.hpp"

int main() {
    std::vector<int> a{3, 1, 2, 2, 5};

    // 狭義。push は「今追加した値を終点とする長さ」を返す
    OnlineLIS<int> lis;
    std::vector<int> ending;
    for (int x : a) ending.push_back(lis.push(x));
    assert((ending == std::vector<int>{1, 1, 2, 2, 3}));
    assert(lis.length() == 3);  // 全体の LIS の長さ
    assert(lis.size() == 5);    // 追加した要素数
    assert((lis.tails() == std::vector<int>{1, 2, 5}));

    // 広義
    OnlineLIS<int, false> weak;
    weak.append(a.begin(), a.end());
    assert(weak.length() == 4);

    // 減少列（比較関数を指定）
    OnlineLIS<int, true, std::greater<>> down;
    down.append(a.begin(), a.end());
    assert(down.length() == 2);  // 3, 2 など

    // tails() は LIS そのものとは限らない
    OnlineLIS<int> t;
    std::vector<int> b{3, 4, 1};
    t.append(b.begin(), b.end());
    assert((t.tails() == std::vector<int>{1, 4}));  // 1, 4 は部分列として並んでいない
    assert(t.length() == 2);

    // clear で空に戻す（確保した領域は再利用される）
    t.clear();
    assert(t.empty() && t.size() == 0 && t.length() == 0);
}
```

## API

| 関数 | 説明 | 計算量 |
| --- | --- | --- |
| `OnlineLIS(comp = {})` | 空の状態で作る | $O(1)$ |
| `int push(const T& x)` | `x` を末尾に追加し、`x` を終点とする増加部分列の最大長を返す | 償却 $O(\log (L+1))$ |
| `void append(first, last)` | 範囲の要素を順に `push` する。返り値はない | 要素数を $m$ として償却 $O(m \log (L+1))$ |
| `int length() const` | 追加した全要素に対する LIS の長さ | $O(1)$ |
| `int size() const` | 追加した要素数 | $O(1)$ |
| `bool empty() const` | 要素が 1 つもないか | $O(1)$ |
| `const std::vector<T>& tails() const` | 長さごとの末尾の最小値（下記） | $O(1)$ |
| `void reserve(int n)` | 内部配列の容量を $n$ 個分確保する。$n \ge 0$ | $O(n)$ |
| `void clear()` | 空に戻す。確保した領域は残る | $O(L)$ |

$L$ は追加後の LIS の長さで、$L=0,1$ でも正しく表せるよう $\log(L+1)$ と書いています。

## 注意点

- `push` の返り値と `length()` は別物です。`push` が返すのは、追加した値を終点とする長さです。全体の LIS の長さは `length()` で取得します。`length()` は `push` の返り値の最大値と一致します。
- `tails()[k-1]` は、長さ $k$ の増加部分列の末尾の最小値です。昇順（`Strict = false` なら広義）に並びますが、LIS を復元した結果とは限りません。部分列を復元したいときは [LIS](https://mkr33m.github.io/mkreem_library/Algorithm/LIS.hpp.html) の `lis_indices` を使ってください。
- 追加は末尾だけです。途中の削除や、追加の取り消しはできません。
- `push` は追加済みの要素数が `int` の上限に達していないことを `assert` で確認します。
- `reserve` は容量を確保するだけで、`size()` や `length()` は変わりません。LIS の長さは要素数以下なので、追加する要素数を渡せば十分です。
- 追加する値が現在の末尾の最大値より大きい（`Strict = false` なら以上の）場合は、二分探索を行わずに末尾へ追加します。

## 計算量

`push` は二分探索で置き換える位置を決めるので $O(\log (L+1))$、`vector` の末尾追加の分を含めると償却 $O(\log (L+1))$ です。$N$ 個の追加で $O(N \log (N+1))$ です。

`tails()` は比較関数の順に並び、最良の末尾（長さごとの末尾の最小値）も比較関数の順で決まります。空間は使用中の要素数では $O(L)$ ですが、実際の確保容量は `reserve` で明示的に確保した分や、`clear` 後に残った確保済み容量を含むため、それらに依存します。
