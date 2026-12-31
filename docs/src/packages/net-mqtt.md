---
layout: doc
title: net/mqtt
description: An MQTT 3.1.1 client with QoS 0 and 1.
---

```ruby
require "net/mqtt"

client = Net::MQTT::Client.new("broker.example.com", 1883)
client.connect
client.subscribe("room/#")
topic, payload = client.receive(timeout: 5)
client.disconnect
```

It needs a network first. See the [Networking guide](../../guides/networking/).

## `Net::MQTT::Client.new(host, port = 1883, ...)`

| Option | What it sets |
|---|---|
| `client_id:`, `username:`, `password:` | who connects |
| `keep_alive: 60`, `clean_session: true` | the session |
| `will_topic:`, `will_payload:`, `will_qos:`, `will_retain:` | the last will |
| `ssl: false`, `ssl_context:` | TLS, with `require "ssl_socket"`, on the ESP32-S3 |

| Method | What it does |
|---|---|
| `connect`, `disconnect`, `connected?` | the session |
| `publish(topic, payload, retain: false, qos: 0)` | sends; at QoS 1 it waits for the broker's answer |
| `subscribe(*topics, qos: 0)`, `unsubscribe(*topics)` | |
| `receive(timeout: nil)` | `[topic, payload]`, or nil when the time ran out |
| `ping` | |

A broker that refuses the client raises `Net::MQTT::ConnectionError`.
