---
layout: doc
title: network
description: Wi-Fi, an access point of the board's own, and QEMU's Ethernet.
---

```ruby
require "network"
```

See the [Networking guide](../../guides/networking/) for programs that use it.

## `Network::WiFi`

| Method | What it does |
|---|---|
| `init(country = nil)` | starts Wi-Fi; false on a board without it |
| `connect_timeout(ssid, password, auth, seconds = 60)` | joins a network: true with an address, false when refused |
| `disconnect` | leaves it |
| `link_connected?`, `dhcp_supplied?` | the link's state |
| `ipv4_address`, `ipv4_netmask`, `ipv4_gateway` | the addresses, or nil |

`auth` is one of `Network::WiFi::Auth::OPEN`, `WPA_TKIP_PSK`, `WPA2_AES_PSK`,
`WPA2_MIXED_PSK` and `WPA3_PSK`. `connect_timeout` raises
`Network::ConnectTimeout` when the time runs out.

## `Network::WiFi::AccessPoint`

| Method | What it does |
|---|---|
| `start(ssid, password = nil, channel: 1, max_connections: 4)` | WPA2 with a password of 8 to 63 characters, open without one |
| `stop`, `started?` | |
| `station_count` | how many have joined |
| `ipv4_address`, `ipv4_netmask` | the addresses |

`max_connections` goes up to 8 on a Pico 2 W and 10 on an ESP32-S3.

## `Network::Ethernet`

For QEMU's ESP32-S3: `connect_timeout(seconds = 60)`, `link_connected?`,
`dhcp_supplied?` and the same addresses.
