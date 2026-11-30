---
title: Grid
documentation_of: //String/Grid.hpp
---

## 概要

二次元の長方形グリッドに、回転、転置、反転、循環移動を適用します。`T` は各要素の型で、添字 $(i,j)$ は $0$ 始まりの行・列です。

## コンストラクタ

```cpp
template<typename T>
class Grid;
```

```cpp
Grid();
Grid(const std::vector<std::vector<T>>& grid_arg);
Grid(std::vector<std::string> grid_arg);
```

ベクトル版では長方形のデータをコピーします。文字列版では空でない行リストの各行を最長行に合わせて空白で右側を埋め、文字を `T` に代入します。グリッドのサイズを $H\times W$ とすると、どちらも時間・保持空間 $O(1+H+HW)$ です。デフォルト構築ではデータは空で、オフセットは未初期化です。

## 要素アクセスと出力

```cpp
T get(int i, int j) const;
void set(int i, int j, T x);
size_t get_H() const;
size_t get_W() const;
const std::vector<std::vector<T>>& get_data() const;
void print(bool space = false) const;
```

`get`, `set` は $0\le i<H,\ 0\le j<W$ の要素を取得、更新します。`get_H`, `get_W` は高さと幅、`get_data` は内部の二次元ベクトルへの読み取り専用参照を返します。値のコピーを $O(1)$ とすると、これらは $O(1)$ 時間です。`get_W` は先頭の行を参照するため、$H>0$ が必要です。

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

| 操作 | 元の添字 $(i,j)$ の移動先 |
| --- | --- |
| `rotate90` | $(W-1-j,i)$（反時計回り $90^\circ$） |
| `rotate180` | $(H-1-i,W-1-j)$ |
| `rotate270` | $(j,H-1-i)$（時計回り $90^\circ$） |
| `transpose` | $(j,i)$ |
| `left_right_flip` | $(i,W-1-j)$ |
| `upside_down` | $(H-1-i,j)$ |
| `parallel_shift` | $((i+di)\bmod H,(j+dj)\bmod W)$。剰余は非負に正規化します。 |

変換では $H,W>0$ とし、次元と添字・移動量を加算する途中式が `int` に収まる必要があります。特に幅 $0$ のグリッドを $90^\circ$ 回転したり転置したりすると、行がなくなり元の高さは保持されません。変換は新しい配列を作って差し替えるため、定数時間の要素操作を仮定すると時間・追加空間ともに $O(HW)$ です。

`offset_i()`, `offset_j()` は、循環移動で加算したオフセットをそれぞれの次元で正規化した記録を $O(1)$ 時間で返します。回転・転置・反転では記録が更新されないため、変換を混ぜたときは元の座標からの変換を表しません。
