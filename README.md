# mkreem's_library
うおーーーーーー

[![GitHub Pages](https://img.shields.io/static/v1?label=GitHub+Pages&message=+&color=brightgreen&logo=github)](https://mkr33m.github.io/mkreem_library/)

## 常用ライブラリ

提出用テンプレートでは `#include "default_includes.hpp"` を使用し、必要なライブラリだけ個別に追加できます。

- `python3 gen.py add RollingHash`：常用ライブラリに追加
- `python3 gen.py remove RollingHash`：常用ライブラリから解除
- `python3 gen.py list`：登録一覧
- `python3 gen.py search Doubling`：ライブラリの検索
- `python3 gen.py`：一括インクルードヘッダーを再生成

全ライブラリ用の `all_includes.hpp` は従来どおり使用できます。
詳しくは [常用ライブラリの使い方](docs/default_includes.md) を参照してください。
