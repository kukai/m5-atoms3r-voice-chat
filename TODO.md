# TODO - M5Stack AI Voice Chat Device

## 現在のステータス

**Phase 1B+ 完了** - スタンドアロンAI会話デバイスとして動作中

---

## ✅ 完了したフェーズ

### Day 1: AquesTalk-ESP32動作確認（完了）
- [x] AquesTalk-ESP32の入手・配置
- [x] ATOMIC Echo BaseのM5Unified対応確認
- [x] ローマ字音声記号モードでの動作確認
- [x] 漢字/ひらがな直接入力対応（辞書組み込み）
- **成果**: 3/3回成功（100%成功率）

### Phase 1A+: オンデバイスSTT + Chat（完了 2024-12-22）
- [x] WhisperAPIClient実装（OpenAI Whisper API直接呼び出し）
- [x] ChatAPIClient実装（GPT-4o-mini統合）
- [x] 録音 → Whisper STT → GPT-4o-mini Chat → AquesTalk TTS
- **成果**: 単体動作するAI会話デバイス、コスト約$0.0007/回

### Phase 1B: ストリーミング最適化（完了 2026-01-01）
- [x] OpenAI Streaming API統合（SSE形式）
- [x] インクリメンタルTTS再生（文単位）
- [x] TCP最適化（`setNoDelay(true)`）
- **成果**: 応答速度25秒 → 13秒（48%改善）

### Phase 1B+: Deepgram WebSocket STT + VAD（完了 2026-01-02）
- [x] VAD（Voice Activity Detection）実装
- [x] 非ブロッキング録音（10msチャンク）
- [x] DeepgramAPIClient実装（WebSocket STT）
- [x] ArduinoWebsocketsライブラリパッチ適用
- **成果**: Time to first speech 15.7秒（37%改善）、認識精度98-100%

### デバイス側実装（完了）
- [x] WiFi接続処理
- [x] 録音処理（M5EchoBase、16kHz mono）
- [x] AquesTalk TTS統合
- [x] 状態管理（IDLE/RECORDING/PROCESSING/SPEAKING/ERROR）
- [x] LED表示・ビープ音フィードバック
- [x] ボタン制御（長押し録音、シングルクリックリプレイ、ダブルクリック音量、トリプルクリック履歴クリア）

---

## 🔵 オプション機能（将来検討）

- [ ] システムプロンプトカスタマイズ（キャラクター設定等）
- [ ] 用途特化版への転用（翻訳、ニュース読み上げ等）
- [ ] 複数ユーザー対応
- [ ] スマホアプリUI開発

---

## 📝 ドキュメント状況

- [x] README.md（プロジェクト概要・セットアップ手順）
- [x] ARCHITECTURE.md（システム設計）
- [x] CHANGELOG.md（変更履歴）
- [x] DECISIONS.md（技術的意思決定ログ）
- [x] CLAUDE.md（開発ガイド）

---

## 🔍 技術的発見・教訓

### AquesTalk-ESP32
- ATOMIC Echo Baseの有効化が必須（`cfg.external_speaker.atomic_echo`）
- M5Unifiedは最新版が必要
- 辞書アクセス関数はメモリマップド方式

### Deepgram WebSocket
- ArduinoWebsockets v0.5.4にはSSLバグあり → ライブラリパッチ必要
- 複数の`is_final:true`結果を返す → 連結処理が必要

### VAD
- RMS閾値150、2秒無音で自動停止が実用的
- 非ブロッキング録音（10msチャンク）でCPU負荷低減

---

## 更新履歴

- 2024-12-12: 初版作成
- 2024-12-20: M5EchoBase API移行完了
- 2024-12-22: Phase 1A+ 完了
- 2026-01-01: Phase 1B 完了
- 2026-01-02: Phase 1B+ 完了
- 2026-01-27: ドキュメント整理（公開準備）
