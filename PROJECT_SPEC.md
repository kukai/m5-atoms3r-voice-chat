# 買い物リスト音声エージェント - プロジェクト仕様書

## 1. プロジェクト概要

### 目的
家族が毎日使える実用的な買い物リスト音声エージェントガジェットを開発する。
汎用ホームアシスタント開発の第1号プロジェクトとして、実生活への統合を最優先する。

### 目標
- **フェーズ1（2週間）**: 最小構成を動かす
- **フェーズ2（次の2週間）**: 家族に使ってもらいフィードバック収集・改善

### 重要原則
- ✅ 家族が実際に使う実用性を重視
- ✅ 最初から正しい方式で実装（並行開発しない）
- ✅ リスクの高い部分から検証
- ✅ 学習を重視（ゼロから構築）
- ✅ コスト効率（家庭用途として許容範囲内）

---

## 2. システムアーキテクチャ

### 全体構成

```
[ATOM S3R + ATOMIC Echo Base]
  ├─ マイク入力 (I2S, M5.Mic)
  ├─ 録音 → WAV/PCM
  │
  ↓ WiFi (HTTP POST)
  │
[バックエンドAPI (FastAPI)]
  ├─ Whisper API (STT)
  ├─ Claude API (LLM + Function Calling)
  ├─ DynamoDB (データ操作)
  │
  ↓ HTTP Response (JSON)
  {
    "text": "牛乳を追加しました",
    "action": "add_item",
    "success": true
  }
  │
[ATOM S3R]
  ├─ AquesTalk-ESP32 (テキスト→音声生成)
  └─ スピーカー出力 (I2S, M5.Speaker)

[Firebase Cloud Messaging] → スマホ通知 (非同期)
```

### アーキテクチャ方式

**カスケード型（STT → LLM → TTS）を採用**
- ストリーミング型は不採用
- コスト効率重視（月額約$4）
- レイテンシ1200-1500msで十分（家庭用途）

### デバイス別処理分担方針

| デバイス | 方式 | 理由 |
|---------|------|------|
| ATOM S3R | バックエンド集約型 | メモリ制限厳しい、APIキー管理リスク |
| M5Stack | ハイブリッド型も選択肢 | 十分なメモリ、ディスプレイあり |
| Raspberry Pi | デバイス側で全処理も可能 | フルLinux環境 |
| スマホ | デバイス側でAPI直接呼び出し | 十分なリソース |

**今回はATOM S3Rなのでバックエンド集約型**

---

## 3. 技術スタック

### ハードウェア
- **デバイス**: ATOM S3R (ESP32-S3)
- **オーディオ**: ATOMIC Echo Base (スピーカー・マイク一体型)
- **配置**: キッチン/冷蔵庫近く
- **電源**: 常時供給
- **ネットワーク**: WiFi

### デバイス側（ATOM S3R）
- **開発環境**: PlatformIO (Arduino Framework)
- **主要ライブラリ**:
  - `M5Unified` (ハードウェア抽象化)
  - `AquesTalk-ESP32` (組み込みTTS)
- **役割**:
  - 音声録音（M5.Mic）
  - HTTPリクエスト送信
  - テキストレスポンス受信
  - AquesTalkで音声合成
  - スピーカー再生（M5.Speaker）

### バックエンド
- **言語**: Python 3.11+
- **フレームワーク**: FastAPI
- **主要ライブラリ**:
  - `boto3` (DynamoDB操作)
  - `httpx` (外部API呼び出し)
  - `firebase-admin` (FCM通知)

### 外部サービス
- **STT**: OpenAI Whisper API
  - コスト: $0.006/分
  - フォーマット: 16kHz, 16bit, モノラル推奨
- **LLM**: Anthropic Claude API (Haiku 4.5)
  - コスト: $0.80/MTok入力, $4.00/MTok出力
  - Function Calling使用
- **データストア**: AWS DynamoDB
  - 無料枠: 25GB, 月間2億リクエスト
- **通知**: Firebase Cloud Messaging (FCM)
- **TTS**: AquesTalk-ESP32（デバイス内蔵、完全無料）

### 月間コスト試算

家族4人、1日平均10回使用 = 月300回想定

| 項目 | 単価 | 月間使用 | 月額 |
|------|------|----------|------|
| Whisper API | $0.006/分 | 300分 (1回1分) | $1.80 |
| Claude Haiku | $0.80/MTok | ~3MTok | $2.40 |
| TTS (AquesTalk) | 無料 | - | $0 |
| DynamoDB | 無料枠 | - | $0 |
| **合計** | | | **$4.20/月** |

---

## 4. 機能スコープ

### フェーズ1: 買い物リスト4機能

#### 1. 追加
- 音声例: 「牛乳」「牛乳を追加」「牛乳買って」
- 動作: DynamoDBに追加、スマホに通知
- 応答: 「牛乳を追加しました」

#### 2. リスト確認
- 音声例: 「リストを読んで」「何がある?」
- 動作: DynamoDBから取得、音声で読み上げ
- 応答: 「牛乳、卵、パンがあります」

#### 3. 削除
- 音声例: 「牛乳を削除」「牛乳買った」
- 動作: DynamoDBから削除
- 応答: 「牛乳を削除しました」

#### 4. 全削除
- 音声例: 「全部削除」「リストをクリア」
- 動作: DynamoDB全件削除
- 応答: 「リストをクリアしました」

### Claude Function Calling設計

```python
tools = [
    {
        "name": "add_item",
        "description": "買い物リストに商品を追加",
        "input_schema": {
            "type": "object",
            "properties": {
                "item": {
                    "type": "string",
                    "description": "商品名"
                }
            },
            "required": ["item"]
        }
    },
    {
        "name": "remove_item",
        "description": "買い物リストから商品を削除",
        "input_schema": {
            "type": "object",
            "properties": {
                "item": {
                    "type": "string",
                    "description": "商品名"
                }
            },
            "required": ["item"]
        }
    },
    {
        "name": "list_items",
        "description": "買い物リストの全商品を取得",
        "input_schema": {
            "type": "object",
            "properties": {}
        }
    },
    {
        "name": "clear_list",
        "description": "買い物リストを全削除",
        "input_schema": {
            "type": "object",
            "properties": {}
        }
    }
]
```

### DynamoDBテーブル設計

```
Table: shopping_list

Primary Key:
- PK: user_id (String) - ユーザーID
- SK: item_id (String) - アイテムID (ULID等)

Attributes:
- item_name (String) - 商品名
- added_at (Number) - 追加日時 (Unix timestamp)
- status (String) - ステータス ("active" | "completed")
```

---

## 5. 現在の状態

### 完了した作業
✅ プロジェクト方針決定
✅ アーキテクチャ設計確定
✅ 技術スタック選定
✅ TTS実装方式決定（AquesTalk-ESP32組み込み）
✅ 並行開発しない方針確定

### 未着手の作業
⏳ AquesTalk-ESP32動作確認（Day 1 最優先）
⏳ デバイス側実装
⏳ バックエンドAPI実装
⏳ DynamoDB設定
⏳ FCM設定
⏳ 統合テスト

### 現在のフェーズ
**Day 1準備中: AquesTalk-ESP32動作確認の事前調査**

---

## 6. バックエンドAPI設計（予定）

### エンドポイント

#### POST /api/voice
買い物リスト音声操作

**Request:**
```json
{
  "audio": "base64-encoded WAV/PCM data",
  "user_id": "user_12345",
  "sample_rate": 16000,
  "channels": 1
}
```

**Response:**
```json
{
  "success": true,
  "text": "牛乳を追加しました",
  "action": "add_item",
  "data": {
    "item": "牛乳"
  }
}
```

**エラーレスポンス:**
```json
{
  "success": false,
  "error": "STT_FAILED",
  "message": "音声認識に失敗しました"
}
```

### 処理フロー

```python
async def process_voice(audio_data: bytes, user_id: str):
    # 1. STT (Whisper)
    text = await whisper_transcribe(audio_data)
    
    # 2. LLM (Claude + Function Calling)
    response = await claude_process(text, user_id)
    
    # 3. Function実行
    result = await execute_function(response.tool_use, user_id)
    
    # 4. 応答テキスト生成
    reply_text = generate_reply(result)
    
    # 5. FCM通知（非同期）
    asyncio.create_task(send_notification(user_id, result))
    
    return {
        "success": True,
        "text": reply_text,
        "action": response.tool_use.name,
        "data": result
    }
```

---

## 7. ATOM S3R実装設計（予定）

### ファームウェア構造

```cpp
// main.cpp
#include <M5Unified.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <AquesTalk.h>

// 状態管理
enum State {
  IDLE,
  RECORDING,
  PROCESSING,
  SPEAKING,
  ERROR
};

State currentState = IDLE;

void setup() {
  M5.begin();
  setupWiFi();
  setupAquesTalk();
  M5.Speaker.begin();
  M5.Mic.begin();
}

void loop() {
  M5.update();
  
  switch(currentState) {
    case IDLE:
      // ボタン押下待ち or 音声検出待ち
      if (M5.BtnA.wasPressed()) {
        startRecording();
      }
      break;
      
    case RECORDING:
      // 録音中
      recordAudio();
      break;
      
    case PROCESSING:
      // バックエンド通信中
      // LEDで状態表示
      break;
      
    case SPEAKING:
      // AquesTalkで音声再生中
      break;
      
    case ERROR:
      // エラー表示・復帰
      break;
  }
}
```

### 録音処理

```cpp
void recordAudio() {
  static std::vector<int16_t> audioBuffer;
  
  if (M5.Mic.isEnabled()) {
    int16_t sample;
    M5.Mic.record(&sample, 1);
    audioBuffer.push_back(sample);
  }
  
  // 最大録音時間 or 無音検出で終了
  if (audioBuffer.size() > MAX_SAMPLES || detectSilence()) {
    currentState = PROCESSING;
    sendToBackend(audioBuffer);
    audioBuffer.clear();
  }
}
```

### バックエンド通信

```cpp
void sendToBackend(const std::vector<int16_t>& audio) {
  HTTPClient http;
  http.begin(BACKEND_URL);
  http.addHeader("Content-Type", "application/json");
  
  // JSONペイロード作成
  String payload = createPayload(audio);
  
  int httpCode = http.POST(payload);
  
  if (httpCode == HTTP_CODE_OK) {
    String response = http.getString();
    processResponse(response);
  } else {
    currentState = ERROR;
  }
  
  http.end();
}
```

### AquesTalk音声合成・再生

```cpp
void speak(const char* text) {
  currentState = SPEAKING;
  
  int size;
  uint8_t *wav = CAqTkPicoF_SyntheDa(text, 100, &size);
  
  if (wav != NULL) {
    uint8_t *pcm = wav + 44;  // WAVヘッダースキップ
    int pcm_size = size - 44;
    
    M5.Speaker.playRaw(
      (int16_t*)pcm,
      pcm_size / 2,
      8000,  // AquesTalkは8kHz
      false,
      1,
      0
    );
    
    while (M5.Speaker.isPlaying()) {
      delay(10);
    }
    
    CAqTkPicoF_FreeWave(wav);
  }
  
  currentState = IDLE;
}
```

---

## 8. 開発環境セットアップ手順（予定）

### PlatformIO

```bash
# VS Code拡張機能インストール
# PlatformIO IDE

# プロジェクト作成
pio init --board m5stack-atoms3

# ライブラリ追加
pio lib install "M5Unified"
# AquesTalk-ESP32 (調査結果により追加方法決定)
```

### platformio.ini

```ini
[env:atoms3]
platform = espressif32
board = m5stack-atoms3
framework = arduino

lib_deps = 
    m5stack/M5Unified@^0.1.16
    ; AquesTalk-ESP32 (要調査)

monitor_speed = 115200

build_flags = 
    -DBOARD_HAS_PSRAM
    -mfix-esp32-psram-cache-issue
```

### Python環境

```bash
# Python 3.11+ 推奨
python -m venv venv
source venv/bin/activate  # Windows: venv\Scripts\activate

# 依存関係インストール
pip install fastapi uvicorn boto3 httpx firebase-admin anthropic openai
```

### AWS DynamoDB

```bash
# AWS CLI設定
aws configure

# テーブル作成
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

### Firebase

```bash
# Firebase Admin SDK初期化
# serviceAccountKey.json をダウンロード
# プロジェクトに配置
```

---

## 9. テスト計画（予定）

### 単体テスト

#### デバイス側
- [ ] M5.Speaker動作確認（ビープ音）
- [ ] M5.Mic録音確認
- [ ] AquesTalk音声合成確認
- [ ] WiFi接続確認
- [ ] HTTP通信確認

#### バックエンド
- [ ] Whisper API呼び出し
- [ ] Claude API + Function Calling
- [ ] DynamoDB CRUD操作
- [ ] FCM通知送信

### 統合テスト

- [ ] 音声録音 → STT → LLM → 応答生成 → TTS → 再生
- [ ] 追加機能エンドツーエンド
- [ ] リスト確認機能
- [ ] 削除機能
- [ ] 全削除機能
- [ ] エラーハンドリング
- [ ] 連続使用（10回）

### 家族テスト（フェーズ2）

- [ ] 実際のキッチン配置
- [ ] 日常的な使用パターン
- [ ] フィードバック収集
- [ ] 改善点洗い出し

---

## 10. 参考資料

### 記事・ドキュメント
- [AquesTalk-ESP32実装記事](https://zenn.dev/aoya_uta/articles/44faca65380004)
- M5Unified公式ドキュメント
- ATOM S3R仕様書
- ATOMIC Echo Base仕様書

### API仕様
- [OpenAI Whisper API](https://platform.openai.com/docs/guides/speech-to-text)
- [Anthropic Claude API](https://docs.anthropic.com/claude/reference/messages_post)
- [AWS DynamoDB](https://docs.aws.amazon.com/dynamodb/)
- [Firebase Cloud Messaging](https://firebase.google.com/docs/cloud-messaging)

---

## 11. リスク管理

### 高リスク項目

#### リスク1: AquesTalk-ESP32が動作しない
- **確率**: 中
- **影響度**: 高
- **対策**: Day 1で最優先検証
- **代替案**: バックエンドTTSに切り替え（Google TTS等）

#### リスク2: メモリ不足
- **確率**: 低
- **影響度**: 中
- **対策**: PSRAM有効化、バッファサイズ調整
- **代替案**: 録音時間短縮、品質低下

#### リスク3: WiFi接続不安定
- **確率**: 低
- **影響度**: 中
- **対策**: リトライロジック実装
- **代替案**: エラーLED表示、オフラインモード

---

## 更新履歴

- 2024-12-12: 初版作成（プロジェクト方針確定）
