---
title: AhoCorasick
documentation_of: //String/AhoCorasick.hpp
---

## 概要

登録した複数パターンを本文の中から探します。`add` と `build` の後、一文字ずつ `to` で進めます。現在位置で終わる一致の数は `get_cnt`、ID の一覧は `get_idxes` を使います。

## 使用例

```cpp
#include "String/AhoCorasick.hpp"

AhoCorasick<26, 'a', true> ac(2);
ac.add("he", 0);
ac.add("she", 1);
ac.build();
int state = 0;
for (char c : std::string("she")) {
    state = ac.to(state, c - 'a');
}
int count = ac.get_cnt(state);           // 2。"she" と "he"。
const auto& ids = ac.get_idxes(state);  // {1, 0}
```

## 操作早見表

| 操作 | 戻り値 |
| --- | --- |
| `getID(idx)` | $0\le idx<M$ に対応する終端状態。未登録なら $-1$。同じ ID を再登録した場合は最新の終端を返します。 |
| `size()` | 根を含む状態数。 |
| `to(pos, i)` | 文字番号 $0\le i<\mathrm{siz}$ で遷移した先の状態。 |
| `get_idxes(pos)` | 現在の位置で終わる全パターンの ID への読み取り専用参照。`store_matches=false` なら空。 |
| `get_cnt(pos)` | 現在の位置で終わる一致の件数。 |
| `is_accept(pos)` | その状態自体が登録文字列の終端か。 |
| `failure_link(pos)` | 失敗リンクの遷移先。根では $0$。 |

## テンプレート引数

```cpp
template <int siz, int base, bool store_matches = false>
struct AhoCorasick;
```

`siz` は正の文字種数、`base` は文字コードの基準値です。文字 `ch` は整数 `ch - base` に対応し、範囲 $[0,\mathrm{siz})$ に収まる必要があります。`store_matches` が真なら、一致するパターン ID の一覧も状態ごとに保持します。

## コンストラクタと構築

```cpp
AhoCorasick(int M);
void add(const std::string& S, int idx);
void read();
void build();
```

`AhoCorasick(M)` は $M\ge0$ 個の ID の枠と、状態番号 $0$ の根を作ります。時間・空間 $O(M+\mathrm{siz})$ です。

`add(S, idx)` は $0\le idx<M$ の ID で `S` を登録します。同じ文字列の複数回の登録は、その回数分を一致数に加えます。各 ID と文字列終端の一対一対応を必要とする場合、ID は一度だけ使います。`read()` は標準入力から空白区切りの文字列 $M$ 個を読み、ID を $0$ から順に割り当てて `build()` まで行います。登録後に `build()` を一度だけ呼びます。`add` は構築前に呼びます。

全登録文字列の長さの合計を $L$、状態数を $V$、保持される全一致リストの要素数を $K$ とします。`add` 全体は償却 $O(L+\mathrm{siz}\,V+A)$ 時間です。$A$ は `add` の呼び出し回数です。`build` は $O(\mathrm{siz}\,V+K)$ 時間、追加の作業キューは $O(V)$ 空間です。保持空間は $O(M+\mathrm{siz}\,V+K)$ です。`store_matches=false` の場合は $K=0$ となります。状態番号・一致数は `int` に収めます。

## 操作

```cpp
int getID(int idx) const;
int size() const;
int to(int pos, int i) const;
const std::vector<int>& get_idxes(int pos) const;
int get_cnt(int pos) const;
bool is_accept(int pos) const;
int failure_link(int pos) const;
```

状態引数は $0\le pos<\texttt{size()}$ とします。完全な遷移や失敗リンクを使った照会は `build` 後に行います。空文字列を登録すると根が終端になり、その一致数は全状態に加わります。`build` 前の `to` は未完成の遷移（子がなければ $-1$）を返します。各操作は $O(1)$ 時間で、全一致 ID の走査には別途その件数に比例する時間がかかります。

## アルゴリズム

Trie の失敗リンクを使い、現在の状態の接尾辞に一致する登録パターンも取得します。
