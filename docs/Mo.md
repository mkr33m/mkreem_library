---
title: Mo
documentation_of: //Algorithm/Mo.hpp
---

## 概要

固定長の列に対する区間クエリをまとめて処理します。左端を幅 $B$ のブロックに分け、同じブロック内では右端をブロックの偶奇に応じて昇順または降順に並べます。

```cpp
template <typename Add, typename Del>
struct Mo;
```

## コンストラクタと操作

```cpp
Mo(int N, const Add& add, const Del& del);
void add_query(int l, int r);

template <typename Out>
void solve(Out&& output);
```

- コンストラクタは列長 $N\ge0$ と、添字 `i` に対する追加 `add(i)` と削除 `del(i)` を受け取り、コールバックをコピーします。
- `add_query` は $0\le l\le r\le N$ の半開区間 $[l,r)$ を登録します。ID は登録順に $0$ から振られます。償却 $O(1)$ 時間です。
- `solve` は空区間を表す初期状態から開始し、各クエリの区間に達したとき `output(id)` を呼びます。呼び出し順は並べ替え後の順です。クエリは保持されます。再実行時は集計状態を空に戻してください。

## 制約

移動時は先に区間を広げてから縮めます。`add(i)` には区間外の添字、`del(i)` には区間内の添字が渡ります。コールバックはどちらの端からの追加・削除にも対応する必要があります。

## 計算量

$Q>0$ をクエリ数、$B=\max(1,\lfloor N/\sqrt Q\rfloor)$ とします。コールバックが $O(1)$ なら `solve` の時間は $O(Q\log(Q+1)+QB+N(1+N/B))$、クエリの格納は $O(Q)$ 空間です。$Q=0$ なら `solve` は $O(1)$ 時間です。
