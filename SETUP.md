# AquesTalk-ESP32 セットアップガイド

このプロジェクトのTTS機能を動作させるには、AquesTalk-ESP32ライブラリのセットアップが必要です。

## ⚠️ 重要な注意事項

AquesTalk-ESP32は**商用ライブラリ**のため、このリポジトリには含まれていません。
以下の手順に従って、ユーザー自身でライブラリを入手・配置する必要があります。

## セットアップ手順

### 1. AquesTalk-ESP32の入手

#### 評価版（無料）の入手

1. [AQUEST公式サイト](https://www.a-quest.com/products/aquestalk_esp32.html)にアクセス
2. 「評価版ダウンロード」リンクを探す
3. ESP32-S3対応版をダウンロード
   - ファイル名: `aquestalk_esp32_s_vX.X.zip` (Xはバージョン番号)

#### 評価版の制限事項

- **音声制限**: 「ナ行、マ行」が「ヌ」に変換される
  - 例: 「牛乳」→「牛ヌュウ」、「納豆」→「ヌットウ」
- **用途制限**: 評価・開発目的のみ
- **商用利用**: ライセンス購入が必要

### 2. ライブラリの配置

ダウンロードしたファイルを以下のように配置します：

```
m5-atoms3r-shopping-list/
└── lib/
    └── aquestalk-esp32_s/        # ← ここに配置
        ├── src/
        │   ├── esp32/
        │   │   └── libaquestalk_s.a    # ESP32-S3用スタティックライブラリ
        │   ├── AquesTalkTTS.h          # ラッパークラスヘッダー
        │   ├── AquesTalkTTS.cpp        # ラッパークラス実装
        │   └── aqkanji2roman.h         # 漢字→ローマ字辞書データ
        └── README (オリジナルのREADME)
```

### 3. 配置確認

以下のコマンドで正しく配置されているか確認できます：

```bash
ls -l m5-atoms3r-shopping-list/lib/aquestalk-esp32_s/src/
```

以下のファイルが存在すれば正しく配置されています：
- ✅ `AquesTalkTTS.h`
- ✅ `AquesTalkTTS.cpp`
- ✅ `aqkanji2roman.h`
- ✅ `esp32/libaquestalk_s.a`

### 4. ビルドテスト

正しく配置できたら、ビルドしてみます：

```bash
cd m5-atoms3r-shopping-list
pio build
```

エラーが出なければセットアップ成功です！

## トラブルシューティング

### エラー: `AquesTalkTTS.h: No such file or directory`

**原因**: ライブラリが正しく配置されていません

**解決方法**:
1. `lib/aquestalk-esp32_s/` ディレクトリが存在するか確認
2. `src/AquesTalkTTS.h` が存在するか確認
3. パスが正確に一致しているか確認

### エラー: `undefined reference to 'CAqTkPicoF_...'`

**原因**: スタティックライブラリ `libaquestalk_s.a` が見つかりません

**解決方法**:
1. `lib/aquestalk-esp32_s/src/esp32/libaquestalk_s.a` が存在するか確認
2. **ESP32-S3用**のライブラリであることを確認（ESP32無印版ではない）
3. `platformio.ini` のbuild_flagsが正しいか確認：
   ```ini
   build_flags=
       -Llib/aquestalk-esp32_s/src/esp32/
       -laquestalk_s
   ```

### エラー: ビルドは成功するが、実行時にエラーコード501

**原因**: 辞書データが見つかりません

**解決方法**:
1. `aqkanji2roman.h` が配置されているか確認
2. このプロジェクトは**辞書データ埋め込み版**を想定しています
3. AquesTalkTTSラッパークラスが辞書データを正しくインクルードしているか確認

## 参考リンク

- [AQUEST公式サイト](https://www.a-quest.com/)
- [AquesTalk ESP32製品ページ](https://www.a-quest.com/products/aquestalk_esp32.html)
- [実装参考記事 (Zenn)](https://zenn.dev/aoya_uta/articles/44faca65380004)

## ライセンス購入について

評価版で動作確認後、実際に家族で使用する場合は商用ライセンスの購入を推奨します。

### 商用ライセンス価格（参考）

- **個人利用**: 詳細は公式サイト参照
- **法人利用**: 詳細は公式サイト参照

### 購入方法

[AQUEST公式サイト](https://www.a-quest.com/)のお問い合わせフォームから連絡してください。

---

## 次のステップ

ライブラリの配置が完了したら：

1. ビルド: `pio build`
2. アップロード: `pio run --target upload`
3. モニター: `pio device monitor`

Day 1のTTS動作確認テストを実行してください！
