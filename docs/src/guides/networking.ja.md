---
layout: doc
title: ネットワーク
description: Wi-Fi、アクセスポイント、ソケット、MQTT、TLSの使い方です。
---

Wi-Fiを使うには、Pico 2 WかXIAO ESP32S3が必要です。ソケットにはSpinelの`require "socket"`を使います。`TCPSocket`、`TCPServer`、`UDPSocket`をCRubyと同じように使えます。対応しているのはIPv4です。

## Wi-Fiに接続する

```ruby
require "network"
require "socket"

Network::WiFi.init("JP") or abort "this board has no Wi-Fi"
Network::WiFi.connect_timeout("my-ssid", "my-password", Network::WiFi::Auth::WPA2_AES_PSK, 30) or abort "refused"
puts Network::WiFi.ipv4_address

s = TCPSocket.new("example.com", 80)
s.write("HEAD / HTTP/1.1\r\nHost: example.com\r\nConnection: close\r\n\r\n")
puts s.gets
s.close
```

`init`には、使用する国の2文字コードを渡します。使えるチャンネルはこれで決まります。`connect_timeout`は、アドレスを取得すると`true`、接続を拒否されると`false`を返し、時間切れになると`Network::ConnectTimeout`を発生させます。

## アクセスポイントにする

ボード自身がアクセスポイントになることもできます。ルーターがなくても、PCやスマートフォンから直接つながります。ボードのアドレスは192.168.4.1です。

```ruby
Network::WiFi.init("JP")
Network::WiFi::AccessPoint.start("my-device", "my-password", channel: 6)
```

Wi-Fiへの接続と同時に使うこともできます。その場合、`connect_timeout`で接続したネットワークのチャンネルに、アクセスポイントも移ります。

## MQTT

```ruby
require "net/mqtt"

client = Net::MQTT::Client.new("broker.example.com", 1883, client_id: "device-1",
                               will_topic: "device-1/status", will_payload: "offline")
client.connect
client.publish("device-1/status", "online", retain: true)
client.subscribe("device-1/led", qos: 1)
loop do
  topic, payload = client.receive(timeout: 10)
  puts "#{topic}: #{payload}" if topic
end
```

バックグラウンドで動く処理はありません。キープアライブのpingは、`receive`が待っている間に送ります。ほかの処理もするプログラムでは、`keep_alive`の秒数より短い間隔で`receive`か`ping`を呼んでください。

## TLS

TLSはESP32-S3だけで使えます。RP2350では、`ssl_socket`を使うプログラムはビルドできず、原因のパッケージ名がエラーに表示されます。

```ruby
require "ssl_socket"

ssl = SSLSocket.open("example.com", 443)
ssl.write("GET / HTTP/1.1\r\nHost: example.com\r\nConnection: close\r\n\r\n")
puts ssl.gets
ssl.close
```

サーバーの証明書は、ESP-IDFに含まれるルート証明書か、`SSLContext#set_ca_pem`で渡した証明書で検証します。証明書の有効期限は確認しません。

> **使い終わったソケットは必ず閉じてください**
>
> 1つのセッションで約20 KBのメモリを使います。この領域はガベージコレクタでは解放されません。
{: .callout}

MQTTをTLSで使うときは、`ssl: true`か`ssl_context:`を渡し、`ssl_socket`も`require`します。`aws_iot`サンプルは、この方法でAWS IoT Coreに接続します。

## ボードなしで試す

QEMUではWi-Fiを使えませんが、ESP32-S3用のEthernetがあります。Wi-Fiの呼び出しを`Network::Ethernet.connect_timeout`に置き換えれば、同じソケットのコードを動かせます。
