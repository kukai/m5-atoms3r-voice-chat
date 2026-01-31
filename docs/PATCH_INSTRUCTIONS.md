# ArduinoWebsockets ライブラリパッチ手順

ArduinoWebsockets v0.5.4にはESP32でのSSL証明書検証に関するバグがあります。Deepgram WebSocket接続を使用するには、以下のパッチを適用してください。

## パッチが必要な理由

ArduinoWebsocketsライブラリは、CA証明書が指定されていない場合でもSSL検証を試み、接続に失敗します。`setInsecure()`メソッドを追加することで、証明書検証をスキップできるようになります。

## パッチ適用手順

### 1. 初回ビルドを実行

```bash
pio run
```

これにより`.pio/libdeps/`ディレクトリにライブラリがダウンロードされます。

### 2. ファイル1: websockets_client.cpp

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

### 3. ファイル2: esp32_tcp.hpp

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

- **パッチ適用タイミング**: 初回ビルド後、`.pio/libdeps/`ディレクトリにライブラリがダウンロードされてから適用
- **再適用が必要な場合**: `pio pkg update`実行後、または`.pio`ディレクトリ削除後
- **セキュリティ**: `setInsecure()`は証明書検証をスキップします。本番環境では適切なCA証明書の設定を検討してください

## 参考

- [ArduinoWebsockets GitHub](https://github.com/gilmaimon/ArduinoWebsockets)
- [ESP32 WiFiClientSecure](https://github.com/espressif/arduino-esp32/tree/master/libraries/WiFiClientSecure)
