# M5 AtomS3R 買い物リスト音声エージェント

M5Stack AtomS3R + ATOMIC Echo Baseを使った買い物リスト音声エージェントプロジェクトです。

## 現在の状態

**Day 1: AquesTalk-ESP32 TTS動作確認フェーズ**

このプロジェクトは段階的に実装を進めています。現在はTTS（Text-to-Speech）機能の動作確認を行っています。

### 完了項目
- [x] プロジェクト設計完了（PROJECT_SPEC.md、DECISIONS.md参照）
- [x] PlatformIO環境セットアップ
- [x] プロジェクト構造作成

### 実装中
- [ ] AquesTalk-ESP32動作確認
  - [ ] M5Speaker基本テスト（ビープ音）
  - [ ] AquesTalk初期化・音声合成
  - [ ] 音声再生テスト

## プロジェクト概要

### 目的
家族が毎日使える実用的な買い物リスト音声ガジェット

### 主な機能（予定）
1. 音声でアイテムを追加
2. リストの読み上げ
3. アイテムの削除
4. リスト全削除

### システム構成
- **デバイス**: M5Stack AtomS3R + ATOMIC Echo Base
- **TTS**: AquesTalk-ESP32（デバイス組み込み、完全無料）
- **STT**: OpenAI Whisper API（バックエンド）
- **LLM**: Anthropic Claude API (Haiku 4.5)（バックエンド）
- **データストア**: AWS DynamoDB

## ハードウェア要件

- M5Stack AtomS3R (ESP32-S3)
- ATOMIC Echo Base（スピーカー・マイク）
- USB-Cケーブル

## ソフトウェア要件

### 開発環境
- PlatformIO IDE (VS Code拡張推奨)
- Python 3.11+ (バックエンド開発時)

### AquesTalk-ESP32ライブラリ
このプロジェクトは商用ライブラリ「AquesTalk ESP32」を使用します：

#### ライブラリのダウンロード
1. [AQUEST公式サイト](https://www.a-quest.com/products/aquestalk_esp32.html)にアクセス
2. ESP32-S3用のSDKをダウンロード（評価版または商用版）
3. ZIPファイルを解凍

#### ライブラリの配置
解凍したファイルから以下のファイルを配置：

```bash
lib/aquestalk-esp32_s/
└── src/
    └── esp32/
        ├── libaquestalk_s.a    # ESP32-S3用静的ライブラリ
        └── aquestalk.h          # ヘッダーファイル
```

**重要**: ESP32-S3用のライブラリ（`libaquestalk_s.a`）を使用してください。ESP32オリジナル用ではAtomS3Rで動作しません。

詳細な手順は `lib/aquestalk-esp32_s/README.md` を参照してください。

#### ライブラリの確認
```bash
# プロジェクトルートから実行
ls -la lib/aquestalk-esp32_s/src/esp32/
```

以下のファイルが表示されればOK：
- `libaquestalk_s.a`
- `aquestalk.h`

**注意**:
- 評価版では「ナ行、マ行」→「ヌ」の制限があります
- 個人利用は無料、商用利用にはライセンス購入が必要です

## ビルドと実行

```bash
# ビルド
pio build

# アップロード
pio run --target upload

# シリアルモニター
pio device monitor

# アップロード＋モニター
pio run --target upload --target monitor
```

## 現在のテストコード

Day 1の動作確認用コード:
1. M5Speaker基本動作（ビープ音）
2. AquesTalk-ESP32初期化
3. 音声合成テスト
4. 音声再生テスト

## 設計ドキュメント

- `PROJECT_SPEC.md`: プロジェクト仕様書（全体設計）
- `DECISIONS.md`: 技術的意思決定ログ
- `TODO.md`: 開発タスクリスト

## 参考資料

- [AquesTalk-ESP32実装記事](https://zenn.dev/aoya_uta/articles/44faca65380004)
- [M5Unified公式ドキュメント](https://github.com/m5stack/M5Unified)
- [ATOM S3R仕様](https://docs.m5stack.com/en/core/AtomS3R)

## ライセンス

このプロジェクトのコードはオープンソースですが、AquesTalk-ESP32ライブラリは商用ライセンスが必要です。
詳細は[AQUEST](https://www.a-quest.com/)にお問い合わせください。

## 開発状況

プロジェクトはフェーズ1（Day 1-14）の初期段階です。
詳細な進捗状況は`TODO.md`を参照してください。
