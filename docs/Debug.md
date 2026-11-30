---
title: Debug
documentation_of: //Others/Debug.hpp
---

## 概要

変数名と値をまとめて出力します。`#define LOCAL` をヘッダーより前に置くと `debug(...)` が有効になり、配列や組も読める形で表示できます。

## 使用例

```cpp
#define LOCAL
#include "Others/Debug.hpp"

int x = 7;
std::vector<int> xs{2, 4};
debug(x, xs);  // x, xs = 7, [2, 4]
```

## 仕様

```cpp
inline void Initialize_DebugOutput();
#define debug(...)
```

`debug(...)` は引数の式を文字列化し、`式 = 値` の形式で一行出力します。`LOCAL` が未定義なら引数を評価しません。既定の出力先は `std::cout` です。`Initialize_DebugOutput()` は作業ディレクトリの `debug.txt` を開き、公開されている `debug_out` を `debug_outfile` に切り替えます。ファイルを開けたかは確認しないため、ファイル出力を使う場合は呼び出し側で一度だけ初期化して状態を確認してください。

## 出力関数

`LOCAL` が定義されているとき、以下を名前空間 `debug` から利用できます。

```cpp
template <typename T>
void debug_print(const T& t);
template <typename T, typename... Args>
void debug_print(const T& t, const Args&... args);
template <typename T1, typename T2>
void debug_print(const std::pair<T1, T2>& p);
template <typename Tuple, std::size_t... Is>
void print_tuple(const Tuple& t, std::index_sequence<Is...>);
template <typename... Args>
void debug_print(const std::tuple<Args...>& t);
template <typename Key, typename Value>
void debug_print(const std::map<Key, Value>& m);
template <typename T>
void debug_print(const std::set<T>& s);
template <typename T>
void debug_print(const std::vector<T>& vec);
template <typename T>
void debug_print(const std::vector<std::vector<T>>& vec);
```

- 汎用版は `operator<<` を使います。可変引数版は各値をカンマ区切りで出力します。`pair` と `tuple` の版は中括弧で囲み、`print_tuple` は指定した添字の要素をカンマ区切りで出力します。
- `map` と `set` は反復順で中括弧内に、`vector` は添字順で角括弧内に出力します。二次元ベクトルは各行を改行して出力します。
- 可変引数や対応するコンテナの入れ子でも、各値を対応する形式で出力します。

出力時間は各要素のストリーム出力と書き込む文字数に依存します。可変引数とコンテナの入れ子は、その深さに応じた呼び出しを行います。
