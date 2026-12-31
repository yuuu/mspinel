---
layout: doc
title: ssl_socket
description: TLS 1.2 clients, on the ESP32-S3.
---

```ruby
require "ssl_socket"

ssl = SSLSocket.open("example.com", 443)
ssl.write("GET / HTTP/1.0\r\nHost: example.com\r\n\r\n")
puts ssl.gets
ssl.close
```

On the RP2350 a program that requires it does not build. The
[Networking guide](../../guides/networking/#tls) explains how certificates are
checked.

## `SSLSocket`

`SSLSocket.open(host, port, context = SSLContext.new)`, or
`SSLSocket.new(tcp_socket, context)` followed by `hostname=` and `connect`.

| Method | What it does |
|---|---|
| `write`, `puts`, `print` | send |
| `gets`, `read`, `readpartial`, `eof?` | receive |
| `timeout=` | how many seconds a call may wait |
| `ssl_version`, `cipher`, `verify_result` | about the session |
| `close` | ends the session, and frees its 20 KB or so |

## `SSLContext`

| Method | What it does |
|---|---|
| `verify_mode=` | `VERIFY_PEER` (the default) or `VERIFY_NONE` |
| `set_ca_pem(pem)` | root certificates of your own |
| `set_cert_pem(pem)`, `set_key_pem(pem)` | a client certificate and its key |
