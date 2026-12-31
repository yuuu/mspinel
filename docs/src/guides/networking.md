---
layout: doc
title: Networking
description: Wi-Fi, an access point of the board's own, sockets, MQTT and TLS.
---

Wi-Fi needs a Pico 2 W or a XIAO ESP32S3. Sockets are Spinel's own
`require "socket"` (`TCPSocket`, `TCPServer`, `UDPSocket`), as in CRuby, over
IPv4.

## Join a Wi-Fi network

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

Give `init` your country's two-letter code, which decides the channels
allowed. `connect_timeout` answers true once the board has an address and
false when the network refuses it. It raises `Network::ConnectTimeout` when
the time runs out.

## Be the access point

The board can also be an access point, so a PC or a phone joins it with no
router in between. The board is 192.168.4.1.

```ruby
Network::WiFi.init("JP")
Network::WiFi::AccessPoint.start("my-device", "my-password", channel: 6)
```

It can run beside the station: `connect_timeout` then joins a network too,
and the access point moves to that network's channel.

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

Nothing runs in the background. `receive` sends the keep-alive pings while it
waits, so a program that does other work should call it (or `ping`) more often
than every `keep_alive` seconds.

## TLS

TLS is on the ESP32-S3 only. On the RP2350 a program that requires
`ssl_socket` does not build, and the build names the package.

```ruby
require "ssl_socket"

ssl = SSLSocket.open("example.com", 443)
ssl.write("GET / HTTP/1.1\r\nHost: example.com\r\nConnection: close\r\n\r\n")
puts ssl.gets
ssl.close
```

The server is checked against ESP-IDF's bundle of root certificates, or the
ones given to `SSLContext#set_ca_pem`. Certificate dates are not checked.

> **Close each socket when done**
>
> A session takes about 20 KB, which the garbage collector does not free.
{: .callout}

For MQTT over TLS, pass `ssl: true` or an `ssl_context:` and require
`ssl_socket` as well. The `aws_iot` example connects to AWS IoT Core this way.

## Without a board

QEMU has no Wi-Fi, but it gives the ESP32-S3 an Ethernet. Call
`Network::Ethernet.connect_timeout` in place of the Wi-Fi calls, and the same
socket code runs there.
