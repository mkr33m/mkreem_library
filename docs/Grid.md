---
title: Grid
documentation_of: //String/Grid.hpp
---

## 概要

文字列グリッドなどの回転・転置・反転・循環移動を行います。`get(i, j)` で結果の一マスを、`get_data()` で変換後の配列全体を取得できます。

## 使用例

```cpp
#include "String/Grid.hpp"

Grid<char> g(std::vector<std::string>{"abc", "def"});
g.rotate90();   // 反時計回り。行は "cf", "be", "ad"。
char cell = g.get(0, 1);            // 'f'
auto height = g.get_H();            // 3
const auto& board = g.get_data();   // 変換後の 3 行 2 列。
```

## 操作早見表

元の添字を $(i,j)$、変換前の行数・列数を $H,W$ とします。

| 操作 | 元の添字 $(i,j)$ の移動先 |
| --- | --- |
| `rotate90` | $(W-1-j,i)$（反時計回り $90^\circ$） |
| `rotate180` | $(H-1-i,W-1-j)$ |
| `rotate270` | $(j,H-1-i)$（時計回り $90^\circ$） |
| `transpose` | $(j,i)$ |
| `left_right_flip` | $(i,W-1-j)$ |
| `upside_down` | $(H-1-i,j)$ |
| `parallel_shift` | $((i+di)\bmod H,(j+dj)\bmod W)$。剰余は非負に正規化します。 |

## コンストラクタ

添字 $(i,j)$ は $0$ 始まりの行・列です。`T` は要素型です。

```cpp
template<typename T>
class Grid;
```

```cpp
Grid();
Grid(const std::vector<std::vector<T>>& grid_arg);
Grid(std::vector<std::string> grid_arg);
```

ベクトル版では長方形のデータをコピーします。文字列版では各行を最長行に合わせて空白で右側を埋め、文字を `T` に代入します。グリッドのサイズを $H\times W$ とすると、どちらも時間・保持空間 $O(1+H+HW)$ です。デフォルト構築と空の行リストは $0\times0$ のグリッドを作ります。オフセットの初期値は $(0,0)$ です。

## 要素アクセスと出力

```cpp
T get(int i, int j) const;
void set(int i, int j, T x);
size_t get_H() const;
size_t get_W() const;
const std::vector<std::vector<T>>& get_data() const;
void print(bool space = false) const;
```

`get`, `set` は $0\le i<H,\ 0\le j<W$ の要素を取得、更新します。`get_H`, `get_W` は高さと幅、`get_data` は内部の二次元ベクトルへの読み取り専用参照を返します。値のコピーを $O(1)$ とすると、これらは $O(1)$ 時間です。高さが $0$ の場合も幅を保持します。

`print` は行ごとに標準出力へ出力します。`space=true` なら同じ行の要素間に空白を入れます。$H=0$ では何も出力しません。各要素の出力を定数時間とすると時間は $O(1+H+HW)$ です。

## グリッドの変換

```cpp
void rotate90();
void rotate180();
void rotate270();
void transpose();
void left_right_flip();
void upside_down();
void parallel_shift(int di, int dj);
int offset_i();
int offset_j();
```

寸法 $H,W$ は `int` に収めます。いずれかが $0$ の場合、循環移動は何もしません。変換は新しい配列を作って差し替えます。定数時間の要素操作を仮定すると、変換の時間・追加空間はいずれも $O(1+H+W+HW)$ です。

`offset_i()`, `offset_j()` は、循環移動で加算した変位を現在の座標軸で表し、それぞれの次元で正規化して $O(1)$ 時間で返します。回転・転置・反転では、座標の変換に合わせて変位も変換します。次元が $0$ の軸の変位は $0$ です。
