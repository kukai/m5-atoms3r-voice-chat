# Wake Word Detection Phase 1 実装レポート

**日付**: 2026-01-08
**ステータス**: ブロック中（TensorFlow Liteライブラリ互換性問題）

## 実装目標

ESP Homeの`micro_wake_word`コンポーネントを参考に、okay_nabuウェイクワードモデルを使った音声起動機能を実装する。

## Phase 1 達成事項

### 1. TensorFlow Lite Micro統合
- ライブラリ: `tanakamasayuki/TensorFlowLite_ESP32@^1.0.0`
- `platformio.ini`に依存追加完了
- ビルド成功（Flash使用率: 94.1%）

### 2. モデルファイル管理
- `okay_nabu.tflite`（60,264バイト）をダウンロード
- `data/`フォルダに配置、LittleFSにアップロード成功
- LittleFS.open()でモデル読み込み成功

### 3. モデル検証
- TFLite schema version 3確認
- モデルサイズ正常（60264バイト）

### 4. メモリ管理
- Tensor arena: 100KB in PSRAM（ps_malloc）
- Ring buffer: 1920サンプル（120ms）in PSRAM（PSRAMAllocator）
- メモリリークなし

### 5. 必要演算子の特定
ESPHomeのコードから20個の演算子を特定：
- Reshape, StridedSlice, Concatenation, Pack, SplitV
- **VarHandle, ReadVariable, AssignVariable, CallOnce** ← ステートフル演算子
- Conv2D, DepthwiseConv2D, FullyConnected
- Mul, Add, AveragePool2D, MaxPool2D, Mean
- Logistic, Quantize, Pad

### 6. 実装完了ファイル
```
include/WakeWordDetector.h          # クラス定義
src/WakeWordDetector.cpp            # 実装（モデルロードまで完了）
include/config.h                    # ウェイクワード設定追加
platformio.ini                      # ライブラリ依存、LittleFS設定
max_app_4MB.csv                     # パーティション調整
data/okay_nabu.tflite               # モデルファイル
```

## ブロッカー

### 問題: TensorFlow Lite Microライブラリの互換性

**現象**:
```
[WAKE_WORD] Model schema version: 3 (OK)
[WAKE_WORD] TFLite operations registered

abort() was called at PC 0x42032abf on core 1
```

**原因分析**:

#### 1. ESP HomeとArduinoのライブラリ差異

| 項目 | ESP Home | 我々のプロジェクト |
|------|----------|-------------------|
| フレームワーク | ESP-IDF | Arduino |
| TFLiteライブラリ | esp-tflite-micro v1.3.3 | TensorFlowLite_ESP32 v1.0.0 |
| リリース時期 | 2023-2024 | 2020年頃 |
| ステートフル演算子 | サポート | 非サポート |

#### 2. okay_nabuモデルの要求

okay_nabuモデルは**ストリーミング推論**用に設計されており、以下のステートフル演算子を使用：
- `VarHandle`: 変数ハンドル作成
- `ReadVariable`: 状態読み出し
- `AssignVariable`: 状態書き込み
- `CallOnce`: 初期化関数

これらは`TensorFlowLite_ESP32 v1.0.0`では未実装のため、`MicroInterpreter`コンストラクタ内でabort()が発生。

#### 3. 試行錯誤の記録

| 試行 | tensor_arena | 結果 |
|------|--------------|------|
| 1 | 26KB | abort() at 0x4204b93b |
| 2 | 70KB | abort() at 0x4204b93b（同じPC） |
| 3 | 100KB | abort() at 0x42032abf（微妙に違うPC） |

→ メモリ不足ではなく、演算子サポート不足が原因

## 技術的調査結果

### ESP-IDF専用ライブラリの制約

`esp-tflite-micro`は**ESP-IDF v4.4以降専用**で、Arduinoフレームワークと互換性なし：
- ESP-IDFコンポーネントマネージャー経由でインストール
- `idf.py`コマンド使用
- Arduino環境では利用不可

### Arduino用TFLiteライブラリの現状

`TensorFlowLite_ESP32`は2020年頃の古いTFLite Microをベースにしており：
- `MicroMutableOpResolver<N>`のテンプレート構文非サポート（初回エラー）
- ステートフル演算子（VarHandle等）非サポート（現在のブロッカー）
- 最終更新: 2020-2021年頃

## 次のステップ選択肢

### 選択肢A: より新しいArduino互換TFLiteライブラリを探す（推奨）

**アプローチ**:
1. `arduino-library-manager`で最新TFLite Microライブラリ検索
2. ESP32-S3対応、ステートフル演算子サポートを確認
3. M5Unifiedとの互換性テスト

**リスク**: Arduino互換で十分新しいライブラリが存在しない可能性

**調査項目**:
- `EloquentTinyML`（TFLite Microラッパー）
- TensorFlow公式の`tflite-micro`最新版（Arduino互換性確認）
- ESP32-Arduino-TFLite系の最近のフォーク

### 選択肢B: 非ストリーミング型ウェイクワードモデルを使用

**アプローチ**:
1. micro-wake-word-modelsのv1モデルを試す（ステートレス可能性）
2. カスタムモデル作成（TensorFlow Lite Model Maker使用）
3. ステートフル演算子を使わない軽量モデル探索

**利点**: 現在のライブラリで動作可能
**欠点**: モデル精度低下、ストリーミング推論不可（レイテンシ増加）

### 選択肢C: ESP-IDFへの移行（非推奨）

**理由**: DECISIONS.md（2026-01-06）でESP-SR統合失敗時に同様の選択肢を却下
- Arduino/M5Unified非互換
- 既存コード大規模リファクタリング
- ESP-IDF学習コスト

### 選択肢D: ウェイクワード機能を見送り

**代替案**: ボタンUX改善
- ダブルクリック: 録音開始
- 長押し: 音量調整
- ビープ音改善

## メモリ使用状況

### 現在の使用量（Phase 1実装時）
```
RAM:   [==        ]  15.5% (50,696 bytes / 327,680 bytes)
Flash: [========= ]  94.1% (3,393,209 bytes / 3,604,480 bytes)
```

### ウェイクワード機能追加後の予想
```
PSRAM: 約100KB増加
  - Tensor arena: 100KB（実際の必要量は検証待ち）
  - Ring buffer: 3.8KB（1920サンプル × 2バイト）
  - TFLite interpreter: 数KB

Flash: 約200KB増加
  - TensorFlow Lite Microライブラリ
  - okay_nabu.tflite: 60KB（LittleFSに配置、Flash別カウント）
```

### パーティション構成
```csv
app0:    0x370000 (3.4MB) - 現在94.1%使用
spiffs:  0x70000  (448KB) - モデルファイル用に調整済み
```

## 参考資料

### ESP Home実装
- [micro_wake_word component](https://github.com/esphome/esphome/tree/dev/esphome/components/micro_wake_word)
- [streaming_model.cpp](https://github.com/esphome/esphome/blob/dev/esphome/components/micro_wake_word/streaming_model.cpp) - 演算子登録実装

### モデル
- [micro-wake-word-models](https://github.com/esphome/micro-wake-word-models)
- [okay_nabu.json](https://github.com/esphome/micro-wake-word-models/blob/main/models/v2/okay_nabu.json)

### ライブラリ
- [TensorFlowLite_ESP32](https://github.com/tanakamasayuki/Arduino_TensorFlowLite_ESP32) - 現在使用中
- [esp-tflite-micro](https://components.espressif.com/components/espressif/esp-tflite-micro) - ESP-IDF専用

## Phase 2 追加調査（2026-01-09）

### 実施した調査

#### 1. ESP Homeのフレームワーク再確認
- **発見**: ESP Homeは**Arduino as ESP-IDF component**を使用（純粋なArduinoではない）
- ESP Home 2025.10.0: ESP-IDF v5.3.2 + Arduino 3.1.3
- ハイブリッドアーキテクチャでesp-tflite-micro v1.3.3を利用

#### 2. okay_nabu v1モデルのテスト
- v1モデル（115,400バイト）をダウンロード・テスト
- **結果**: v2と同じabort()エラー（PC 0x42032abf）
- **原因**: v1もステートフル演算子（VarHandle, CallOnce）を使用
- 結論: モデルバージョンの問題ではなく、ライブラリの問題

#### 3. ESP-IDF v5.3.2ハイブリッドモード試行
- PlatformIOの`platform_packages`機能でESP-IDF v5.3.2を指定
- `framework = espidf, arduino`構成を試行
- sdkconfig.defaults作成（CONFIG_AUTOSTART_ARDUINO=y等）
- **結果**: CMakeエラー - framework-espidfが正しくダウンロードされず
  ```
  CMake Error: include could not find load file:
  /Users/kouhei/.platformio/packages/framework-espidf/tools/cmake/project.cmake
  ```
- **原因**: PlatformIOの`platform_packages`がGitHub URLからの完全なESP-IDFダウンロードに非対応

#### 4. pioarduinoフォーク発見
- **リポジトリ**: https://github.com/pioarduino/platform-espressif32
- **最新安定版**: v55.03.35（2025-12-19リリース、14,000+ダウンロード）
- **ESP-IDF**: v5.5.1.251215
- **Arduino**: v3.3.5
- **特徴**:
  - ESP-IDF v5.x系のネイティブサポート
  - Arduino as ESP-IDF componentの正式対応
  - コミュニティ駆動で最新版を提供
  - 設定が簡単（platformio.iniのplatform行変更のみ）

### 結論

#### 判明した事実
1. **Arduino TFLiteライブラリの限界**: TensorFlowLite_ESP32 v1.0.0ではステートフル演算子非サポート
2. **モデルの要求**: okay_nabu（v1/v2両方）はストリーミング推論用でステートフル演算子必須
3. **ESP-IDF v5.x必須**: esp-tflite-micro v1.3.xはESP-IDF v4.4以降が必要
4. **PlatformIO制約**: 公式espressif32 v6.9.0はESP-IDF v4.4.7のみ、platform_packagesも不完全

#### 実現可能な解決策
**pioarduinoフォークの利用**:
- ESP-IDF v5.5.1 + Arduino 3.3.5の組み合わせを提供
- esp-tflite-micro v1.3.xの要求を満たす
- PlatformIOのネイティブplatformとして動作（CMake問題回避）

**設定例**:
```ini
platform = https://github.com/pioarduino/platform-espressif32/releases/download/55.03.35/platform-espressif32.zip
board = m5stack-atoms3
framework = arduino
```

**未検証リスク**:
- M5UnifiedがESP-IDF v5.x環境で動作するか
- ビルド時間の増加
- 追加のESP-IDF設定（sdkconfig.defaults、CMakeLists.txt）が必要な可能性

### 推奨アクション

#### 現時点の判断（2026-01-09）
**ウェイクワード機能を一旦見送り**:
1. Phase 1以前の成果物（会話履歴機能等）をPR化
2. ウェイクワード調査結果をドキュメント化
3. 将来の選択肢として以下を残す:
   - **選択肢A（推奨）**: pioarduinoフォークでの再挑戦
   - **選択肢B**: ボタンUX改善に注力
   - **選択肢C**: ESP-IDF完全移行（長期）

#### pioarduinoフォークを試す場合の手順
1. ブランチ作成: `git checkout -b feature/wake-word-pioarduino`
2. platformio.iniのplatform変更
3. .pioフォルダ削除（クリーンビルド）
4. main/idf_component.ymlでesp-tflite-micro追加
5. sdkconfig.defaultsで必要設定追加
6. M5Unified動作確認
7. ウェイクワード実装再開

## コミット推奨

現在のPhase 1実装は、モデルロードまで正常動作しているため、コミット価値あり：

```bash
git add include/WakeWordDetector.h src/WakeWordDetector.cpp \
        include/config.h platformio.ini max_app_4MB.csv

git commit -m "Add wake word detection infrastructure (Phase 1 partial)

- Integrate TensorFlowLite_ESP32 library
- Load okay_nabu.tflite from LittleFS (60KB)
- Allocate tensor arena and ring buffer in PSRAM
- Identify required TFLite operations

Status: Model loads successfully, but inference blocked by
library compatibility (stateful ops not supported in v1.0.0)

Next: Investigate newer Arduino-compatible TFLite library"
```

**注意**: `data/okay_nabu.tflite`は`.gitignore`追加推奨（バイナリファイル、外部ソース）

## 関連ドキュメント

- 過去の教訓: `DECISIONS.md`（ESP-SR統合失敗）
- 本レポート: `docs/wake-word/WAKE_WORD_PHASE1_REPORT.md`
