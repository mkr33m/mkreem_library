---
title: Doubling
documentation_of: //Algorithm/Doubling.hpp
---

## 概要

各頂点の次の行き先が固定されたとき、任意回数の移動先と、訪問順のモノイド積を取得します。終端のある遷移にも対応します。新しい API は読み取り専用オブジェクトからも利用できます。

## 使用例

```cpp
#include "Algorithm/Doubling.hpp"

std::vector<int> p{1, 2, 0};
Doubling<> db(p, 100000);
int dest = db.to(0, 4);  // 1
db.reserve(UINT64_MAX);  // 必要な段だけ追加
dest = db.to(0, UINT64_MAX);

constexpr auto add = [](long long a, long long b) { return a + b; };
constexpr auto zero = [] { return 0LL; };
const Doubling<long long, add, zero> agg(p, {10, 20, 30}, 100);
auto [v, sum] = agg.jump(0, 4);  // v = 1, sum = 70
auto k = agg.max_right(0, [](long long s) { return s <= 55; }, 100);  // 2
auto first = agg.first_false(0, [](long long s) { return s <= 55; }, 100); // 3
```

## テンプレート引数・構築

```cpp
template<class S = void, auto op = nullptr, auto e = nullptr>
struct Doubling;

// S = void
Doubling();
Doubling(const std::vector<int>& P, uint64_t max_k = (1ULL << 60) - 1);
void build(const std::vector<int>& P, uint64_t max_k = (1ULL << 60) - 1);

// S != void
Doubling();
Doubling(const std::vector<int>& P, const std::vector<S>& V,
         uint64_t max_k = (1ULL << 60) - 1);
void build(const std::vector<int>& P, const std::vector<S>& V,
           uint64_t max_k = (1ULL << 60) - 1);
```

頂点数を $N$ とします。行き先は $-1$（終端）または $0\le P_i<N$ です。モノイド版では値配列の長さも $N$ とします。演算は結合的で、単位元を持ち、交換法則は不要です。値はコピー・代入できればよく、既定構築は不要です。構築される全区間で演算が有効である必要があります（整数加算のオーバーフロー等に注意）。

既定の60段と公開メンバ `N`、`next[b][v]`、`db[b][v]`（モノイド版）は従来どおりです。これらは読み取り用とし、直接書き換えないでください。明示的に最大回数を与えると、その上限のみをカバーします。64 bit 全域を使うには `UINT64_MAX` を指定します。最大回数0でも直後の頂点が取得できるよう第0段を持ちます。空グラフも構築できます。既定構築したオブジェクトの再利用には `build` を使います。

## 移動・積

| 操作 | 意味 | 時間 |
| --- | --- | --- |
| `size()` | 頂点数 | $O(1)$ |
| `levels()` | 構築済みの段数 | $O(1)$ |
| `max_k()` | 指定した最大移動回数 | $O(1)$ |
| `next_vertex(v)` | 1回移動した先 | $O(1)$ |
| `to(v,k)` | k 回移動した先 | $O(1+\operatorname{popcount}(k))$ |
| `prod(v,k)` | 最初の k 頂点の値の積 | $O(1+\operatorname{popcount}(k))$ |
| `jump(v,k)` | 移動先（モノイド版は移動先と積の pair） | $O(1+\operatorname{popcount}(k))$ |
| `prod(v,l,r)` | 訪問経路上の半開区間 [l,r) の積 | $O(1+\log(r+1))$ |
| `get_path(v,k)` | 始点・終点を含む訪問頂点列（終端に達したら終了） | 出力長に比例 |
| `to_all(k)` | 全頂点の移動先 | $O(N(1+\operatorname{popcount}(k)))$ |
| `prod_all(k)` | 全頂点の積 | $O(N(1+\operatorname{popcount}(k)))$ |
| `jump_all(k)` | 全頂点の jump の結果 | $O(N(1+\operatorname{popcount}(k)))$ |
| `reserve(k)` | 上限を拡張し不足段のみ追加 | 追加段数あたり $O(N)$ |

`prod` 系はモノイド版のみです。すべて訪問順に演算し、移動回数0なら始点と単位元を返します。`k` は非負で、指定上限以下とします。区間では `0 <= l <= r <= max_k()` が必要です。上限超過・不正頂点は `std::out_of_range`、不正入力（負の符号付き回数・遷移・区間等）は `std::invalid_argument` です。

終端 `-1` は吸収状態で、移動先が存在しない場合は `-1`、積は存在する頂点の分だけ返します。つまり終端以降の値は単位元とみなします。`get_path` には `-1` は含めません。始点 `-1` も許容し、空の経路として扱います。

## 単調述語探索（モノイド版）

| 操作 | 返り値 |
| --- | --- |
| `max_right(v,pred,limit)` | pred が真である最大の回数 |
| `first_false(v,pred,limit)` | 初めて偽になる回数（存在しなければ nullopt） |
| `max_right_jump(v,pred,limit)` | tuple（回数、移動先、区間積） |
| `min_steps(v,pred,limit)` | pred が初めて真になる回数（存在しなければ nullopt） |

`limit <= max_k()` とします。`max_right` 系では単位元に対して真であり、回数の増加につれて真から偽へ単調に変化する述語を渡します。`min_steps` は逆向き（偽から真）で、単位元に対して真なら0を返します。終端以降は積が変化しないため、そこで条件が真のままなら上限まで延長可能です。

存在しない場合は `std::optional<uint64_t>` の `std::nullopt` で表し、64 bit 最大値が答えのときと区別できます。探索は上位ビットから最大の許容区間を貪欲に選び、$O(1+\log(\mathrm{limit}+1))$ 時間です。

## 計算量

構築時間・空間は、段数を $L$ として $O(NL)$ です。段ごとの連続配列と従来の公開テーブル形式を保つことで、互換性と一括問い合わせの局所性を両立します。クエリは立っているビットのみ走査し、移動先と集計が必要なら `jump` でまとめられます。

## 性能比較

旧版（commit fceaa57）と比較する再現用コマンド：

```bash
python .github/scripts/benchmark_doubling.py
```

頂点数・問い合わせ数ともに200,000、最大回数200,000、64 bit 加算、ランダム関数グラフ、GCC 12.2 / Windows、`-O3 -march=native` の一回の測定例です。問い合わせは各回について移動先と積を別々に求め、チェックサムは全実装で一致しました。時間は ms で環境・入力に依存します。表のメモリはテーブル要素のみです。

| 版 | 段数 | テーブル MB | 構築 ms | 1ビットクエリ ms | 混合クエリ ms |
| --- | --- | --- | --- | --- | --- |
| 旧版 | 60 | 144.0 | 90.1 | 79.2 | 235.6 |
| 最大回数指定 | 18 | 43.2 | 25.3 | 10.4 | 121.7 |
| 64 bit 全域 | 64 | 153.6 | 95.7 | 9.9 | 105.7 |

最大回数指定では旧版に対しテーブルを70%削減できます。必要に応じて段数を追加する場合は `reserve`、遷移そのものの遅延メモ化には `LazyDoubling` や `SparseDoubling` を利用してください。
