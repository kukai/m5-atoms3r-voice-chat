# TODO - 買い物リスト音声エージェント

## 🔴 Day 1: AquesTalk-ESP32動作確認（最優先）

### 事前調査
- [ ] AquesTalk-ESP32の入手方法調査
  - [ ] 公式サイト確認: https://www.a-quest.com/
  - [ ] GitHub検索: "AquesTalk ESP32"
  - [ ] Arduino Library Manager検索
  - [ ] 最新の配布形態・インストール方法を特定
- [ ] ライブラリAPI仕様確認
  - [ ] 関数名・引数の正確な仕様確認
  - [ ] サンプルコード入手
  - [ ] ライセンス条件再確認（個人利用無料）
- [ ] ATOMIC Echo BaseのM5Unified対応確認
  - [ ] M5Unifiedで自動認識されるか確認
  - [ ] `M5.Speaker`、`M5.Mic`が使えるか確認
  - [ ] 公式サンプルコード・ドキュメント確認

### 環境セットアップ
- [ ] PlatformIO IDEインストール（VS Code拡張）
- [ ] ATOM S3Rプロジェクト作成
- [ ] M5Unifiedライブラリ追加
- [ ] AquesTalk-ESP32ライブラリ追加
- [ ] platformio.ini設定
  ```ini
  [env:atoms3]
  platform = espressif32
  board = m5stack-atoms3
  framework = arduino
  lib_deps = 
      m5stack/M5Unified@^0.1.16
      ; AquesTalk-ESP32 (調査結果により追加)
  monitor_speed = 115200
  build_flags = 
      -DBOARD_HAS_PSRAM
      -mfix-esp32-psram-cache-issue
  ```

### 段階的動作確認
- [ ] **Step 1**: M5Speaker基本テスト
  - [ ] ビープ音（440Hz）が鳴る
  - [ ] 音量調整が効く
  - [ ] ノイズがない
  ```cpp
  M5.Speaker.tone(440, 1000);
  ```

- [ ] **Step 2**: AquesTalk初期化テスト
  - [ ] 初期化成功（戻り値0）
  - [ ] エラーが出ない
  ```cpp
  int iret = CAqTkPicoF_Init();
  ```

- [ ] **Step 3**: 音声合成テスト
  - [ ] WAVデータが生成される（size > 0）
  - [ ] サイズが妥当（数KB程度）
  - [ ] NULLが返らない
  ```cpp
  uint8_t *wav = CAqTkPicoF_SyntheDa("こんにちは", 100, &size);
  ```

- [ ] **Step 4**: 音声再生テスト
  - [ ] 「こんにちは」が聞こえる
  - [ ] 音質が聞き取れる
  - [ ] ノイズ・歪みがない
  ```cpp
  M5.Speaker.playRaw((int16_t*)pcm, pcm_size/2, 8000, false, 1, 0);
  ```

### 成功判定
- [ ] **最低限**: 「こんにちは」が一度でも聞こえる
- [ ] **理想的**: 安定して3回連続成功、音質実用レベル、レイテンシ500ms以内

### Day 1完了後の判断
- [ ] ✅ 成功 → デバイス側実装に進む
- [ ] ❌ 失敗 → 問題切り分け、代替案検討（バックエンドTTS等）

---

## 🟡 Week 1: デバイス側実装（Day 2-7）

### ATOM S3R ファームウェア
- [ ] WiFi接続処理実装
- [ ] 録音処理実装
  - [ ] M5.Mic初期化
  - [ ] バッファ管理
  - [ ] 無音検出（オプション）
- [ ] HTTP通信実装
  - [ ] 音声データPOST
  - [ ] レスポンス受信
  - [ ] エラーハンドリング
- [ ] AquesTalk統合
  - [ ] テキスト受信
  - [ ] 音声合成
  - [ ] 再生
  - [ ] メモリ管理
- [ ] 状態管理実装
  - [ ] IDLE / RECORDING / PROCESSING / SPEAKING / ERROR
  - [ ] LED表示（状態可視化）
- [ ] ボタン制御
  - [ ] 録音開始トリガー
  - [ ] キャンセル処理

### テスト
- [ ] 単体テスト（各機能）
- [ ] 統合テスト（録音→POST→応答→再生）
- [ ] エラーケーステスト

---

## 🟡 Week 1: バックエンドAPI実装（Day 3-7）

### FastAPI基礎
- [ ] プロジェクト作成
- [ ] 依存関係インストール
  ```bash
  pip install fastapi uvicorn boto3 httpx anthropic openai firebase-admin
  ```
- [ ] 基本エンドポイント作成
  - [ ] `POST /api/voice`
  - [ ] ヘルスチェック `GET /health`

### STT統合
- [ ] OpenAI Whisper API設定
- [ ] 音声データ受信処理
- [ ] Base64デコード
- [ ] Whisper API呼び出し
- [ ] エラーハンドリング

### LLM統合
- [ ] Anthropic Claude API設定（Haiku 4.5）
- [ ] Function Calling定義
  - [ ] `add_item`
  - [ ] `remove_item`
  - [ ] `list_items`
  - [ ] `clear_list`
- [ ] プロンプト設計
- [ ] レスポンス解析

### DynamoDB連携
- [ ] AWS認証設定
- [ ] テーブル作成
  ```bash
  aws dynamodb create-table \
    --table-name shopping_list \
    --attribute-definitions \
      AttributeName=user_id,AttributeType=S \
      AttributeName=item_id,AttributeType=S \
    --key-schema \
      AttributeName=user_id,KeyType=HASH \
      AttributeName=item_id,KeyType=RANGE \
    --billing-mode PAY_PER_REQUEST
  ```
- [ ] CRUD操作実装
  - [ ] 追加
  - [ ] 取得
  - [ ] 削除
  - [ ] 全削除

### FCM通知
- [ ] Firebase プロジェクト作成
- [ ] serviceAccountKey.json設定
- [ ] 通知送信処理
- [ ] 非同期実装

### テスト
- [ ] 単体テスト（各API）
- [ ] 統合テスト（全フロー）
- [ ] エラーケーステスト

---

## 🟢 Week 2: 統合・改善（Day 8-14）

### 統合テスト
- [ ] デバイス ↔ バックエンド通信確認
- [ ] 全機能エンドツーエンドテスト
  - [ ] 追加
  - [ ] リスト確認
  - [ ] 削除
  - [ ] 全削除
- [ ] エラーケース網羅
  - [ ] WiFi切断
  - [ ] API失敗
  - [ ] 音声認識失敗
- [ ] 連続使用テスト（10回）

### 改善・調整
- [ ] レイテンシ測定・改善
- [ ] 音質調整
- [ ] 音量調整
- [ ] エラーメッセージ改善
- [ ] LED表示の調整

### デプロイ準備
- [ ] バックエンドをクラウドにデプロイ
  - [ ] AWS Lambda or EC2
  - [ ] ドメイン設定
  - [ ] HTTPS化
- [ ] 環境変数・シークレット管理
- [ ] ロギング設定

### 家族テスト準備
- [ ] キッチンに設置
- [ ] 使い方説明書作成
- [ ] フィードバック収集方法決定

---

## 🔵 フェーズ2: 家族テスト・改善（Week 3-4）

- [ ] 家族に使ってもらう（1週間）
- [ ] フィードバック収集
- [ ] 改善点洗い出し
- [ ] バグ修正・機能改善
- [ ] 技術ブログ執筆・公開

---

## 📝 ドキュメント作成

- [ ] README.md（プロジェクト概要）
- [ ] セットアップ手順書
- [ ] API仕様書
- [ ] トラブルシューティングガイド
- [ ] 技術ブログ下書き

---

## 🎯 オプション機能（余裕があれば）

- [ ] 音声アクティビティ検出（VAD）で自動録音開始
- [ ] 複数ユーザー対応
- [ ] 買い物リスト共有機能
- [ ] スマホアプリUI開発
- [ ] 音声フィードバック多様化（「了解」「わかりました」等）
- [ ] カテゴリ分類（野菜、日用品等）

---

## 🚨 ブロッカー・課題

### 現在のブロッカー
- **AquesTalk-ESP32の動作確認未完了** ← Day 1で解決必須

### 想定される課題
- メモリ不足 → PSRAM有効化で対処
- WiFi不安定 → リトライロジック
- 音質不良 → サンプリングレート調整

---

## 📅 マイルストーン

- **Day 1 (今日)**: AquesTalk-ESP32動作確認
- **Day 7 (Week 1終了)**: デバイス・バックエンド基本実装完了
- **Day 14 (Week 2終了)**: 統合完了、家族テスト開始準備
- **Day 21 (Week 3終了)**: フィードバック反映
- **Day 28 (Week 4終了)**: 技術ブログ公開

---

## 更新履歴

- 2024-12-12: 初版作成
