# ArduinoWebsockets ライブラリパッチ手順

ArduinoWebsockets v0.5.4にはESP32でのSSL証明書検証に関するバグがあります。Deepgram WebSocket接続を使用するには、`setInsecure()`メソッドの追加パッチが必要です。

## 自動パッチ（通常はこちら）

ビルド時に `scripts/patch_websockets.py` が自動実行され、パッチが適用されます。**手動での対応は不要です。**

```bash
pio run
```

ビルドログに以下のように表示されれば成功です：

```
Applying ArduinoWebsockets patches...
  [PATCHED] websockets_client.cpp
  [PATCHED] esp32_tcp.hpp
```

2回目以降のビルドでは `[OK] already patched` と表示されます。

`pio pkg update` や `.pio` ディレクトリ削除後も、次回ビルド時に自動で再適用されます。

## 手動パッチ（自動パッチが失敗した場合）

ライブラリのバージョンアップ等でコードが変わり、自動パッチが失敗する場合があります。ビルドログに `[WARN]` が表示された場合は、以下の手順で手動パッチを適用してください。

### パッチが必要な理由

ArduinoWebsocketsライブラリは、CA証明書が指定されていない場合でもSSL検証を試み、接続に失敗します。`setInsecure()`メソッドを追加することで、証明書検証をスキップできるようになります。

### 1. ファイル1: websockets_client.cpp

**ファイルパス**: `.pio/libdeps/m5stack-atoms3/ArduinoWebsockets/src/websockets_client.cpp`

227行目付近の`#elif defined(ESP32)`ブロック内に`setInsecure()`呼び出しを追加：

```cpp
#elif defined(ESP32)
    if(this->_optional_ssl_ca_cert) {
        client->setCACert(this->_optional_ssl_ca_cert);
    } else {
        client->setInsecure();  // ← この行を追加
    }
```

### 2. ファイル2: esp32_tcp.hpp

**ファイルパス**: `.pio/libdeps/m5stack-atoms3/ArduinoWebsockets/src/tiny_websockets/network/esp32/esp32_tcp.hpp`

`SecuredEsp32TcpClient`クラスに`setInsecure()`メソッドを追加：

```cpp
class SecuredEsp32TcpClient : public GenericEspTcpClient<WiFiClientSecure> {
public:
    void setCACert(const char* ca_cert) {
        this->client.setCACert(ca_cert);
    }

    void setCertificate(const char* client_ca) {
        this->client.setCertificate(client_ca);
    }

    void setPrivateKey(const char* private_key) {
        this->client.setPrivateKey(private_key);
    }

    void setInsecure() {  // ← このメソッドを追加
        this->client.setInsecure();
    }
};
```

## 注意事項

- **セキュリティ**: `setInsecure()`は証明書検証をスキップします。本番環境では適切なCA証明書の設定を検討してください

## 参考

- [ArduinoWebsockets GitHub](https://github.com/gilmaimon/ArduinoWebsockets)
- [ESP32 WiFiClientSecure](https://github.com/espressif/arduino-esp32/tree/master/libraries/WiFiClientSecure)
