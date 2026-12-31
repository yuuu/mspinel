---
layout: doc
title: net/mqtt
description: QoS 0と1に対応したMQTT 3.1.1クライアントです。
---

```ruby
require "net/mqtt"

client = Net::MQTT::Client.new("broker.example.com", 1883)
client.connect
client.subscribe("room/#")
topic, payload = client.receive(timeout: 5)
client.disconnect
```

先にネットワークへ接続しておく必要があります。手順は[ネットワークのガイド](../../guides/networking/)をご覧ください。

## `Net::MQTT::Client.new(host, port = 1883, ...)`

| オプション | 説明 |
|---|---|
| `client_id:`、`username:`、`password:` | クライアントの識別と認証 |
| `keep_alive: 60`、`clean_session: true` | セッションの設定 |
| `will_topic:`、`will_payload:`、`will_qos:`、`will_retain:` | 切断時に配信される遺言（Will）メッセージ |
| `ssl: false`、`ssl_context:` | TLSの設定。ESP32-S3で`require "ssl_socket"`とあわせて使います |

| メソッド | 説明 |
|---|---|
| `connect`、`disconnect`、`connected?` | 接続、切断、接続状態の確認をします |
| `publish(topic, payload, retain: false, qos: 0)` | メッセージを送ります。QoS 1ではブローカーの応答を待ちます |
| `subscribe(*topics, qos: 0)`、`unsubscribe(*topics)` | トピックを購読、または購読解除します |
| `receive(timeout: nil)` | `[topic, payload]`を返します。時間切れなら`nil`です |
| `ping` | pingを送ります |

ブローカーに接続を拒否されると、`Net::MQTT::ConnectionError`が発生します。
