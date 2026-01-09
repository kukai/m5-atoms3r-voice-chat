# TODO - 買い物リスト音声エージェント

## ✅ Day 1: AquesTalk-ESP32動作確認（完了）

### 事前調査
- [x] AquesTalk-ESP32の入手方法調査
  - [x] 公式サイト確認: https://www.a-quest.com/
  - [x] 最新の配布形態・インストール方法を特定
- [x] ライブラリAPI仕様確認
  - [x] 関数名・引数の正確な仕様確認（フレーム単位API）
  - [x] サンプルコード参照（Zenn記事）
  - [x] ライセンス条件確認（評価版：ナ行・マ行制限あり）
- [x] ATOMIC Echo BaseのM5Unified対応確認
  - [x] M5Unifiedで自動認識（cfg.external_speaker.atomic_echo = true）
  - [x] `M5.Speaker`、`M5.Mic`が使える
  - [x] M5Atomic-EchoBaseライブラリ追加が必要

### 環境セットアップ
- [x] PlatformIO IDEインストール（VS Code拡張）
- [x] ATOM S3Rプロジェクト作成
- [x] M5Unifiedライブラリ追加（最新版）
- [x] M5Atomic-EchoBaseライブラリ追加
- [x] AquesTalk-ESP32ライブラリ配置（lib/aquestalk-esp32_s/）
- [x] platformio.ini設定
  ```ini
  [env:m5stack-atoms3]
  platform = espressif32  # 最新版
  board = m5stack-atoms3
  framework = arduino
  lib_deps =
      m5stack/M5Unified  # 最新版
      m5stack/M5Atomic-EchoBase
  build_flags =
      -DBOARD_HAS_PSRAM
      -mfix-esp32-psram-cache-issue
      -DARDUINO_USB_MODE=1
      -DARDUINO_USB_CDC_ON_BOOT=1
      -L$PROJECT_DIR/lib/aquestalk-esp32_s/src/esp32s3/
      -laquestalk_s
  ```

### 段階的動作確認
- [x] **Step 1**: M5Speaker基本テスト
  - [x] ビープ音（440Hz）が鳴る
  - [x] 音量調整が効く
  - [x] ノイズがない

- [x] **Step 2**: AquesTalk初期化テスト
  - [x] 初期化成功（戻り値0）
  - [x] エラーが出ない
  - [x] CAqTkPicoF_Init()でフレーム長160サンプル指定

- [x] **Step 3**: 音声合成テスト
  - [x] フレーム単位で音声データが生成される
  - [x] サイズ妥当（約1秒で8000サンプル = 16KB）
  - [x] CAqTkPicoF_SyntheFrame()が正常動作

- [x] **Step 4**: 音声再生テスト
  - [x] 「ko'nnichiwa」が聞こえる（ローマ字音声記号）
  - [x] 音質が聞き取れる
  - [x] ノイズ・歪みがない

### 成功判定
- [x] **最低限**: 「こんにちは」が一度でも聞こえる ✅
- [x] **理想的**: 安定して3回連続成功、音質実用レベル ✅

### Day 1完了結果
- [x] ✅ 成功 → デバイス側実装に進む
- **テスト結果**: 3/3回成功（100%成功率）
- **音質**: 実用レベル、聞き取り可能
- **実装完了内容**:
  - [x] ローマ字音声記号モードでの動作確認（Day 1初期目標）
  - [x] **漢字/ひらがな直接入力対応** ✅ NEW!
    - 辞書データ（aqdic_m_l.h、1.97MB）の組み込み
    - 辞書アクセス関数の実装（メモリマップド方式）
    - AqKanji2Roman-M エンジン統合
    - テスト成功: 「こんにちは」「買い物リスト」「牛乳を追加しました」
- **技術的発見**:
  - ATOMIC Echo Baseの有効化が必須（cfg.external_speaker.atomic_echo）
  - M5Unifiedは最新版が必要
  - 辞書アクセス関数はメモリマップド方式（ファイルI/O風ではない）
    - `aqdic_open()`: 辞書の先頭アドレスを返す（size_t型）
    - `aqdic_read(pos, size, buf)`: posは実メモリアドレス（オフセットではない）

---

## ✅ Phase 1A+: オンデバイスSTT + Chat（完了）

### 実装内容
- [x] **WhisperAPIClient実装** (2024-12-22)
  - [x] OpenAI Whisper API直接呼び出し
  - [x] multipart/form-data形式
  - [x] HTTPS通信（WiFiClientSecure）
  - [x] JSONレスポンスパース
  - [x] エラーハンドリング
- [x] **ChatAPIClient実装** (2024-12-22)
  - [x] OpenAI GPT-4o-mini統合
  - [x] Chat Completion API
  - [x] システムプロンプト設定
  - [x] 簡潔で自然な日本語応答
- [x] **統合実装**
  - [x] 録音 → Whisper STT → GPT-4o-mini Chat → AquesTalk TTS
  - [x] エコーモードから会話モードへ移行
  - [x] エラーハンドリング（WiFi再接続、API失敗）
- [x] **テスト**
  - [x] デバイステスト成功
  - [x] 音声認識精度確認
  - [x] 会話応答品質確認
  - [x] レイテンシ測定（約25秒）

### 成果
- ✅ 単体動作するAI会話デバイス完成
- ✅ コスト効率: 約$0.0007/回（約0.1円）
- ✅ ビルドサイズ: Flash 79.3%, RAM 15.1%
- ✅ AIおしゃべりデバイスのベースプラットフォーム確立

---

## ✅ Phase 1B+: Deepgram WebSocket STT + VAD（完了 2026-01-02）

### 実装内容
- [x] **VAD (Voice Activity Detection) 実装**
  - [x] RMS-based silence detection (threshold: 150)
  - [x] Silence duration monitoring (2000ms)
  - [x] Automatic recording stop
  - [x] Debug logging for RMS values
- [x] **AudioRecorder改修**
  - [x] Non-blocking recording (10ms chunk processing)
  - [x] Recording duration extension (5s → 10s max)
  - [x] `record()` method for chunk processing
  - [x] `shouldStopByVAD()` for VAD check
  - [x] `calculateRMS()` for RMS calculation
- [x] **DeepgramAPIClient実装**
  - [x] WebSocket connection to Deepgram API
  - [x] Real-time audio streaming (4096 samples/chunk)
  - [x] Callback-based result handling
  - [x] Multiple final results concatenation
- [x] **ArduinoWebsockets library patch**
  - [x] SSL/TLS support fix for ESP32
  - [x] `setInsecure()` method implementation
- [x] **テスト**
  - [x] VAD functional test (auto-stop after 2s silence)
  - [x] Deepgram STT accuracy test (98-100% confidence)
  - [x] End-to-end integration test

### 成果
- ✅ Recording: ~10 seconds (VAD auto-stop)
- ✅ STT: 12.8 seconds (28% faster than Whisper)
- ✅ **Time to first speech: 15.7 seconds** (37% faster than Phase 1A+)
- ✅ Recognition accuracy: 98-100% confidence
- ✅ Cost: ~$0.0007/interaction

---

## ✅ Phase 1B: ストリーミング最適化（完了 2026-01-01）

### 実装内容
- [x] **ChatAPIClient Streaming対応**
  - [x] OpenAI Streaming API integration (SSE)
  - [x] `chatStreaming()` method implementation
  - [x] Sentence-based callback (。！？)
  - [x] Incremental token accumulation
- [x] **Incremental TTS playback**
  - [x] Sentence-by-sentence TTS synthesis
  - [x] Parallel processing (LLM generation + TTS playback)
- [x] **TCP optimization**
  - [x] `setNoDelay(true)` for reduced latency
- [x] **テスト**
  - [x] First token arrival time measurement (2.0s)
  - [x] Time to first speech measurement (~13s)
  - [x] Streaming completion test

### 成果
- ✅ Response speed: 25 seconds → ~13 seconds
- ✅ User experience improvement: First speech starts earlier
- ✅ Streaming architecture established

---

## 🔵 Phase 1B (Original Plan): ストリーミング最適化（2026-01-01～）

### 目的
DAZI-AIの実装事例を参考に、レスポンス速度を最適化する（約25秒 → 10秒以下を目標）

### 参考実装
- **DAZI-AI**: https://github.com/zenhall/DAZI-AI
  - WebSocket + SSL/TLS通信
  - 非ブロッキング処理（`client.available()`でチェック）
  - バッファリング戦略（200ms単位のバッチ送信）
  - setNoDelay(true)でNagleアルゴリズム無効化
  - StaticJsonDocumentで動的割り当て最小化

### 現在の実装の問題点
1. **同期的HTTP通信**
   - `ChatAPIClient.cpp:111`で`http.POST()`がブロッキング
   - レスポンス全体を待ってから処理（`http.getString()`）
   - タイムアウト30秒設定

2. **ストリーミング非対応**
   - OpenAI Streaming APIを使用していない
   - 最初のトークン到着から再生開始できない

3. **TCP最適化なし**
   - Nagleアルゴリズムが有効（レイテンシ増加）

### 最適化戦略

#### Option 1: OpenAI Streaming API（推奨）
- [ ] **調査・設計**
  - [ ] OpenAI Streaming API仕様確認（SSE形式）
  - [ ] ESP32でのSSE受信実装方法調査
  - [ ] メモリ使用量見積もり

- [ ] **ChatAPIClient改修**
  - [ ] `stream: true`パラメータ追加
  - [ ] HTTPClient::getStreamPtr()でストリーム取得
  - [ ] SSE形式のパース実装（`data: {...}`）
  - [ ] `data: [DONE]`検出で終了

- [ ] **段階的TTS再生実装**
  - [ ] 文区切り検出（句点「。」で分割）
  - [ ] バッファリング戦略（最低文字数確保）
  - [ ] TTSキュー実装（再生中に次のチャンクを準備）

- [ ] **TCP最適化**
  - [ ] `secureClient.setNoDelay(true)`追加
  - [ ] タイムアウト調整（30秒 → 15秒）

- [ ] **テスト**
  - [ ] 初回トークン到着時間測定
  - [ ] 再生開始までの時間測定
  - [ ] 全体レイテンシ測定（目標: 10秒以下）
  - [ ] エラーケーステスト（接続断、途中エラー）

#### Option 2: WebSocket実装（将来検討）
- [ ] WebSocketライブラリ選定（ArduinoWebsockets等）
- [ ] プロトコル実装（RFC 6455準拠）
- [ ] マスキング処理実装
- [ ] ハートビート実装
- 注: OpenAI APIはWebSocket非対応のため、独自バックエンドが必要

### 期待される成果
- ⏱️ レスポンス速度: 25秒 → 10秒以下
- 🎯 ユーザー体験向上: 最初の音声が早く聞こえる
- 💡 技術的学習: ストリーミング処理の実装経験

### 作業スケジュール
- **Day 1**: 調査・設計、OpenAI Streaming API仕様確認
- **Day 2-3**: ChatAPIClient改修（ストリーミング受信）
- **Day 4-5**: 段階的TTS再生実装
- **Day 6**: TCP最適化、テスト
- **Day 7**: 統合テスト、レイテンシ測定

---

## 🟢 Week 1: デバイス側実装（Day 2-7）- 完了

### ATOM S3R ファームウェア
- [x] WiFi接続処理実装
  - [x] WiFi接続確認（IP取得成功: 192.168.10.33）
  - [x] 信号強度表示（-58 dBm）
- [x] 録音処理実装
  - [x] M5EchoBase録音機能（ステレオ→モノラル変換）
  - [x] バッファ管理
  - [x] 録音プレイバック機能（確認用）
  - [ ] 無音検出（オプション）
- [x] AquesTalk統合
  - [x] M5EchoBase対応（M5.Speaker→M5EchoBase移行）
  - [x] 音声合成（8kHz→16kHzアップサンプリング）
  - [x] ステレオ変換（I2S_CHANNEL_FMT_RIGHT_LEFT対応）
  - [x] 再生
  - [x] メモリ管理
- [x] 状態管理実装
  - [x] IDLE / RECORDING / PROCESSING / SPEAKING / ERROR
  - [x] LED表示（状態可視化）
- [x] ボタン制御
  - [x] 録音開始トリガー
  - [ ] キャンセル処理
- [x] 音声フィードバック
  - [x] ビープ音実装（正弦波生成）
  - [x] 起動音（C5-E5-G5上昇音階）
  - [x] 初期化開始音（C6）
  - [x] 録音開始/終了音（880Hz/440Hz×2）
  - [x] プレイバック開始音（880Hz）
  - [x] エラー音（220Hz×2）
- [x] HTTP通信実装
  - [x] 音声データPOST（Whisper API）
  - [x] レスポンス受信（JSON）
  - [x] エラーハンドリング

### テスト
- [x] 単体テスト（録音機能）
- [x] 単体テスト（TTS機能）
- [x] 単体テスト（ビープ音）
- [x] WiFi接続テスト（IP取得、信号強度確認）
- [x] HTTP通信テスト（Whisper API + GPT-4o-mini API）
- [x] 統合テスト（録音→Whisper→GPT-4o-mini→TTS）
- [x] エラーケーステスト（WiFi再接続、API失敗）

### 完了した技術課題
- [x] **M5EchoBase API移行** (2024-12-20)
  - M5.Speaker/M5.Mic → M5EchoBase統一
  - ES8311コーデック制約対応（8kHz非対応 → 16kHz標準化）
  - ステレオI2S対応（I2S_CHANNEL_FMT_RIGHT_LEFT）
  - 音声出力: 8kHz→16kHzアップサンプリング + モノラル→ステレオ変換
  - 音声入力: ステレオ録音 → L/R平均でモノラル化
- [x] **録音Guru Meditation Error対策**
  - M5.Mic API → M5EchoBase API移行で解決
  - PSRAM設定最適化（qio_opi mode）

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

- [x] 音声アクティビティ検出（VAD）で自動録音停止 ✅ Phase 1B+で実装
- [ ] **M5Unified Mic API移行検討**
  - [ ] 現状調査: M5EchoBase vs M5Unified Mic APIの機能比較
  - [ ] M5.Mic.record()の非ブロッキング録音実装検討（10msチャンク）
  - [ ] VAD互換性確認（RMS計算、raw PCMアクセス）
  - [ ] Atomic Echo Base対応確認（cfg.external_speaker.atomic_spk）
  - [ ] メリット: M5EchoBase依存削減、コード簡略化
  - 参考: Atom Echo S3Rプロジェクトで既にM5Unified移行成功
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
- 2024-12-20: M5EchoBase API移行完了、録音・TTS・ビープ音実装完了
- 2024-12-22: Phase 1A+ 完了（Whisper STT + GPT-4o-mini Chat統合、デバイステスト成功）
- 2026-01-01: Phase 1B完了（OpenAI Streaming API統合、インクリメンタルTTS再生）
- 2026-01-02: Phase 1B+完了（Deepgram WebSocket STT、VAD実装、非ブロッキング録音）
