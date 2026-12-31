---
layout: doc
title: ssl_socket
description: TLS 1.2のクライアントです。ESP32-S3で使えます。
---

```ruby
require "ssl_socket"

ssl = SSLSocket.open("example.com", 443)
ssl.write("GET / HTTP/1.0\r\nHost: example.com\r\n\r\n")
puts ssl.gets
ssl.close
```

RP2350では、このパッケージを使うプログラムはビルドできません。証明書の検証については、[ネットワークのガイド](../../guides/networking/#tls)で説明しています。

## `SSLSocket`

`SSLSocket.open(host, port, context = SSLContext.new)`で接続します。`SSLSocket.new(tcp_socket, context)`で作り、`hostname=`と`connect`を順に呼ぶこともできます。

| メソッド | 説明 |
|---|---|
| `write`、`puts`、`print` | 送信します |
| `gets`、`read`、`readpartial`、`eof?` | 受信します |
| `timeout=` | 1回の呼び出しで待つ秒数の上限を設定します |
| `ssl_version`、`cipher`、`verify_result` | セッションの情報を返します |
| `close` | セッションを終え、約20 KBのメモリを解放します |

## `SSLContext`

| メソッド | 説明 |
|---|---|
| `verify_mode=` | `VERIFY_PEER`（デフォルト）か`VERIFY_NONE`を指定します |
| `set_ca_pem(pem)` | 検証に使うルート証明書を指定します |
| `set_cert_pem(pem)`、`set_key_pem(pem)` | クライアント証明書と秘密鍵を指定します |
