# multi_species_boids

複数の「種」を持つ Boids シミュレーションです。  
各種ごとに姿勢制御パラメータ（分離・整列・結合の半径・重み・最大速度）と色を設定でき、  
さらに「誰が誰をどのように避ける／追いかけるか」を種間の重み行列として編集できます。

SFML と ImGui を用いて、リアルタイムにパラメータを調整しながら挙動を観察できます。

## Demo

▶ [Multi-Species Boids の動作動画を X で見る](https://x.com/eguchi1012/status/2007728975536353642)

---

## 主な機能

- Boids アルゴリズムによる 2D 群れシミュレーション
  - 分離（Separation）
  - 整列（Alignment）
  - 結合（Cohesion）
- 複数種 (Species) のサポート
  - 種ごとに半径・最大速度・表示色・自己ループ重みを設定
  - 種間の相互作用（誰が誰を避ける／整列する／引き寄せる）を重み行列として編集
- 空間分割グリッドによる近傍探索で高速化
- ImGui ベースの GUI
  - グラフビュー（種ノードと相互作用エッジの可視化・クリック選択）
  - パラメータエディタ（種・エッジごとの詳細編集）
  - 個体数変更・種の追加/削除
  - プロジェクト/ノード/エッジ プリセットの保存・読み込み

---

## 必要環境

- OS: Debian GNU/Linux 11 (bullseye) などの Linux 環境
- コンパイラ: `gcc` / `g++`
- ライブラリ:
  - [SFML](https://www.sfml-dev.org/) (Graphics, System)
  - [ImGui](https://github.com/ocornut/imgui)
  - [ImGui-SFML](https://github.com/eliasdaler/imgui-sfml)

dev container には C/C++ 開発ツール一式（`gcc`, `g++`, `cmake` 等）が含まれています。

---

## ビルド方法（例）

典型的な CMake プロジェクト構成を想定した例です。  
本リポジトリの CMakeLists.txt などに合わせて適宜読み替えてください。

```bash
cd /workspaces/multi_species_boids
mkdir -p build
cd build
cmake ..
make

# ビルドされた実行ファイルを実行
./<生成された実行ファイル名> [SIM_WIDTH] [SIM_HEIGHT]
```

引数を省略した場合のデフォルトは、ソースコード中の `main.cpp` に従いだいたい以下のようになります。

- シミュレーション領域幅: 1200
- シミュレーション領域高さ: 900
- GUI 領域幅: 400（固定）

---

## 実行方法と操作

### 起動

```bash
./<実行ファイル> 1200 900
```

ウィンドウ右側に GUI 領域が表示され、左側がシミュレーション領域になります。

### キー操作

- `Space` … シミュレーションの一時停止 / 再開
- ウィンドウ右領域 … GUI 操作（マウス）

---

## GUI 概要

### Graph View（上側）

- 右側の上半分に、種 (Species) をノード、種間相互作用を矢印付きエッジとして表示
- ノードをクリック:
  - 該当種のパラメータ編集モードに切り替え
- エッジ（矢印）をクリック:
  - 「行: 観測者 / 列: 相手」の相互作用重み（分離・整列・結合）編集モードに切り替え
- 自己ループ（種自身への反応）はノード上部の小さな円で表示

### Parameter Editor（下側）

選択対象に応じて内容が変わります。

#### 種 (Node) 選択時

- Separation / Alignment / Cohesion Radius
- Max Speed
- Color（色）
- Boid Count（その種の個体数）  
  - シミュレーション一時停止中のみ変更可
  - 「Apply Boid Count」で適用（全 Boid 位置がランダムに再配置されます）
- Delete This Species（種の削除・要停止）
- Node Preset
  - 種パラメータを `preset/species/*.bsp` として保存/読み込み

#### エッジ (Interaction) 選択時

- Separation / Alignment / Cohesion Weight
  - Cohesion は負の値も指定可（反発的な挙動など）
- Edge Preset
  - 相互作用重みを `preset/weights/*.bwt` として保存/読み込み

#### 共通・その他

- `dt`（シミュレーションの時間刻み）
- Interaction Matrix 表示
  - 行: 観測側の種ID
  - 列: 対象側の種ID
  - セルをクリックすると該当エッジが選択されます
- Species Management
  - Boids per new species … 新規追加種あたりの個体数
  - Add Species … デフォルトパラメータの種を追加
- Simulation Utilities
  - Randomize All Boid Positions … 全 Boid の位置をランダム再配置
- Project Preset
  - 世界全体（種パラメータ・個体数・相互作用行列）を
    - `preset/project/*.bproj` として保存/読み込み

---

## プリセットファイル

すべて `preset/` 以下に保存されます。  
拡張子は自動的に付与されます（拡張子を含めない名前で指定可能）。

- `preset/project/*.bproj`
  - 種数・各種パラメータ・個体数・種間重み行列をまとめて保存
- `preset/species/*.bsp`
  - 単一種のパラメータ（半径・速度・色・自己ループ重み）
- `preset/weights/*.bwt`
  - 単一エッジの相互作用重み（avoid / unite / align）

ファイル形式はテキスト（空白区切り）なので、エディタで開いて内容を確認することもできます。

---

## コード構成（概要）

- `main.cpp` … エントリポイント。ウィンドウサイズ引数を解釈して `Simulation` を起動
- `simulation.h` … メインループ、描画、GUI 初期化
- `world.h` … Boid 群全体・種情報・ステップ更新ロジック
- `boid.h` … 単一 Boid の位置・速度・種ID
- `species.h` … 種パラメータと種間重み行列
- `grid.h` … 近傍探索用の空間分割グリッド
- `gui_manager.h` … ImGui による各種 GUI ロジック
- `preset_manager.h` … プリセット（プロジェクト・種・重み）の保存/読み込み
- `imgui.ini` … ImGui ウィンドウレイアウト設定

---
