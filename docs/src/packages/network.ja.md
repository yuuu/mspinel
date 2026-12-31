---
layout: doc
title: network
description: Wi-Fiへの接続、アクセスポイント、QEMUのEthernetを扱います。
---

```ruby
require "network"
```

実際のプログラム例は[ネットワークのガイド](../../guides/networking/)にあります。

## `Network::WiFi`

| メソッド | 説明 |
|---|---|
| `init(country = nil)` | Wi-Fiを起動します。Wi-Fiのないボードでは`false`を返します |
| `connect_timeout(ssid, password, auth, seconds = 60)` | ネットワークに接続します。アドレスを取得すると`true`、拒否されると`false`を返します |
| `disconnect` | 切断します |
| `link_connected?`、`dhcp_supplied?` | 接続の状態を返します |
| `ipv4_address`、`ipv4_netmask`、`ipv4_gateway` | アドレスを返します。なければ`nil`です |

`auth`には、`Network::WiFi::Auth`の`OPEN`、`WPA_TKIP_PSK`、`WPA2_AES_PSK`、`WPA2_MIXED_PSK`、`WPA3_PSK`のいずれかを渡します。時間切れになると、`connect_timeout`は`Network::ConnectTimeout`を発生させます。

## `Network::WiFi::AccessPoint`

| メソッド | 説明 |
|---|---|
| `start(ssid, password = nil, channel: 1, max_connections: 4)` | 8から63文字のパスワードを渡すとWPA2、省略すると暗号化なしで起動します |
| `stop`、`started?` | 停止します。起動しているかどうかを返します |
| `station_count` | 接続中の端末の数を返します |
| `ipv4_address`、`ipv4_netmask` | アドレスを返します |

`max_connections`の上限は、Pico 2 Wで8、ESP32-S3で10です。

## `Network::Ethernet`

QEMUのESP32-S3用です。`connect_timeout(seconds = 60)`、`link_connected?`、`dhcp_supplied?`と、同じアドレスのメソッドがあります。
