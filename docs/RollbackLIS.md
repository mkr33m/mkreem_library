---
title: RollbackLIS
documentation_of: //Algorithm/RollbackLIS.hpp
---

## 概要

数列の末尾への追加（`push`）と、直前の追加の取り消し（`pop`）ができる LIS の管理です。木を根から DFS し、根から現在の頂点までの経路の LIS を求める、といった用途に向きます。

`push(x)` は、追加した `x` を終点とする増加部分列の最大長を返します。全体の LIS の長さは `length()` です。取り消しは、1 回の `push` で変わる箇所が高々 1 つであることを利用して、変更前の値を記録して戻します。

追加だけでよいなら [OnlineLIS](https://mkr33m.github.io/mkreem_library/Algorithm/OnlineLIS.hpp.html) の方が軽く、記録を持ちません。

```cpp
template<class T, bool Strict = true, class Compare = std::less<>>
class RollbackLIS;
```

- `Strict = true` なら狭義増加、`false` なら広義増加です。
- `Compare` は狭義弱順序で、既定は `std::less<>` です。
- 型 `T` は指定が必要です。コンストラクタは `explicit RollbackLIS(Compare comp = {})` です。

## 使用例

木の頂点 $v$ に値 $a_v$ があるとき、根から $v$ までの経路の値の列に対して、次の 2 つを求めます。

- `best[v]`: 経路全体の狭義 LIS の長さ（`length()`）
- `last[v]`: $a_v$ を終点とする狭義増加部分列の最大長（`push` の返り値）

```cpp
#include <cassert>
#include <vector>
#include "Algorithm/RollbackLIS.hpp"

std::vector<std::vector<int>> g;
std::vector<int> a, best, last;
RollbackLIS<int> rb;

void dfs(int v, int parent) {
    int mark = rb.snapshot();   // この時点の履歴を控える
    last[v] = rb.push(a[v]);    // v を終点とする長さ
    best[v] = rb.length();      // 根から v までの LIS の長さ
    for (int u : g[v]) {
        if (u != parent) dfs(u, v);
    }
    rb.rollback(mark);          // v を追加する前に戻す
}

int main() {
    // 0 - 1, 0 - 2, 1 - 3, 1 - 4
    g = { {1, 2}, {0, 3, 4}, {0}, {1}, {1} };
    a = {1, 3, 2, 4, 0};
    best.assign(5, 0);
    last.assign(5, 0);
    dfs(0, -1);
    assert((best == std::vector<int>{1, 2, 2, 3, 2}));
    assert((last == std::vector<int>{1, 2, 2, 3, 1}));
    assert(rb.empty());  // すべて巻き戻した

    // pop と rollback
    RollbackLIS<int> r;
    [[maybe_unused]] int l1 = r.push(1);
    assert(l1 == 1);
    [[maybe_unused]] int l2 = r.push(2);
    assert(l2 == 2);
    int mark = r.snapshot();  // 2 要素の状態
    [[maybe_unused]] int l0 = r.push(0);  // 0 を終点とする長さは 1
    assert(l0 == 1);
    assert((r.tails() == std::vector<int>{0, 2}));
    r.pop();                  // 直前の push を取り消す
    assert((r.tails() == std::vector<int>{1, 2}));
    r.push(5);
    r.push(6);
    assert(r.length() == 4 && r.size() == 4);
    r.rollback(mark);         // 2 要素の状態に戻る
    assert(r.size() == 2 && r.length() == 2);
    r.clear();
    assert(r.empty());
}
```

頂点 3 の経路は $1, 3, 4$ なので LIS は 3、頂点 4 の経路は $1, 3, 0$ なので LIS は 2 ですが、$0$ を終点とする長さは 1 です。

## API

| 関数 | 説明 | 計算量 |
| --- | --- | --- |
| `RollbackLIS(comp = {})` | 空の状態で作る | $O(1)$ |
| `int push(const T& x)` | `x` を末尾に追加し、`x` を終点とする増加部分列の最大長を返す。変更前の 1 箇所を記録する | 償却 $O(\log (L+1))$ |
| `void pop()` | 直前の `push` を取り消す。空のときは呼べない | $O(1)$ |
| `int snapshot() const` | 現在の追加済みの要素数を返す。巻き戻しの目印になる | $O(1)$ |
| `void rollback(int mark)` | 要素数が `mark` になるまで `pop` する。$0 \le \text{mark} \le$ `size()` | $O(\text{size()} - \text{mark})$ |
| `void clear()` | 空に戻す。履歴も消える | $O(\text{size()})$ |
| `int length() const` | 現在の全要素に対する LIS の長さ | $O(1)$ |
| `int size() const` | 現在の要素数（`pop` や `rollback` で減る） | $O(1)$ |
| `bool empty() const` | 要素が 1 つもないか | $O(1)$ |
| `const std::vector<T>& tails() const` | 長さごとの末尾の最小値 | $O(1)$ |
| `void reserve(int n)` | 内部配列の容量を $n$ 個分確保する。$n \ge 0$ | $O(n)$ |

$L$ は追加後の LIS の長さで、$L=0,1$ でも正しく表せるよう $\log(L+1)$ と書いています。`push` の記録は 1 回あたり $O(1)$ の空間で、全体で $O(N)$ です。

## 前提と注意点

- `pop()` は要素が 1 つ以上あるときだけ呼べます（`assert` で検査）。
- `rollback(mark)` の `mark` は $0$ 以上 `size()` 以下です（`assert` で検査）。`mark` が現在の `size()` と同じなら何もしません。
- `snapshot()` が返すのは要素数だけで、状態のコピーではありません。そのため、**同じ履歴の祖先**にしか戻せません。上の DFS のように「`snapshot` を取り、その後に `push` を重ね、`rollback` で戻す」という使い方は問題ありません。
- `pop` や `rollback` で `mark` より小さい要素数まで戻した後に別の値を `push` すると、`mark` の指す履歴が変わります。その古い `mark` で `rollback` しても、取得時の状態には戻りません。`pop` の後で別の枝を復元する機能もありません。必要な `mark` はそのつど取り直してください。
- `push` の返り値は追加した値を終点とする長さで、全体の LIS の長さは `length()` です。
- `tails()` は長さごとの末尾の最小値であり、LIS を復元したものとは限りません。復元は [LIS](https://mkr33m.github.io/mkreem_library/Algorithm/LIS.hpp.html) の `lis_indices` を使ってください。
- `clear()` は履歴ごと消すので、それ以前の `mark` はすべて使えなくなります。
- DFS を再帰で書くときは、深さ（スタックの使用量）に注意してください。

## 計算量

$N$ 回の `push` に $O(N \log (N+1))$、`pop` と `rollback` は取り消した `push` の数に比例します。DFS で各頂点を 1 回ずつ追加して取り消すなら、全体で $O(N \log (N+1))$ です。空間は $O(N)$ です。
