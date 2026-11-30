---
title: AhoCorasick
documentation_of: //String/AhoCorasick.hpp
---

## 概要

複数のパターン文字列から Aho–Corasick オートマトンを構築します。Trie の失敗リンクをたどると、現在の状態が表す文字列の接尾辞として登録されたパターンを取得できます。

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

`add(S, idx)` は $0\le idx<M$ の ID で `S` を登録します。同じ文字列の複数回の登録は、その回数分を一致数に加えます。各 ID と文字列終端の一対一対応を必要とする場合、ID は一度だけ使います。`read()` は標準入力から空白区切りの文字列 $M$ 個を読み、ID を $0$ から順に割り当てて `build()` まで行います。登録後に `build()` を一度だけ呼びます。構築後に `add` を呼ぶと、失敗遷移を Trie の子と誤って解釈します。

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

| 操作 | 戻り値 |
| --- | --- |
| `getID(idx)` | $0\le idx<M$ に対応する終端状態。未登録なら $-1$。同じ ID を再登録した場合は最新の終端を返します。 |
| `size()` | 根を含む状態数。 |
| `to(pos, i)` | 文字番号 $0\le i<\mathrm{siz}$ で遷移した先の状態。 |
| `get_idxes(pos)` | 当該状態と失敗リンク鎖の終端に登録された全 ID への読み取り専用参照。`store_matches=false` なら空。 |
| `get_cnt(pos)` | 当該状態および失敗リンク鎖で一致するパターンの登録回数の合計。 |
| `is_accept(pos)` | その状態自体が登録文字列の終端か。 |
| `failure_link(pos)` | 失敗リンクの遷移先。根では $0$。 |

状態引数は $0\le pos<\texttt{size()}$ とします。完全な遷移や失敗リンクを使った照会は `build` 後に行います。各操作は $O(1)$ 時間で、全一致 ID の走査には別途その件数に比例する時間がかかります。

## 使用例

```cpp
AhoCorasick<26, 'a'> ac(2);
ac.add("he", 0);
ac.add("she", 1);
ac.build();

int pos = 0;
for (char ch : std::string("she")) {
    pos = ac.to(pos, ch - 'a');
}
int matches = ac.get_cnt(pos); // 2
```
