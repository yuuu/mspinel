---
layout: doc
title: mbedtls
description: Digests, ciphers and keys, on the ESP32-S3.
---

```ruby
require "mbedtls"

digest = MbedTLS::Digest.new(:sha256)
digest.update("hello")
puts digest.finish.unpack1("H*")
```

The interface is PicoRuby's. Results are binary Strings. On the RP2350 a
program that requires it does not build.

| Class | What it is |
|---|---|
| `MbedTLS::Digest.new(:sha256)` | SHA-256, or SHA-1 with `:sha1` |
| `MbedTLS::HMAC.new(key, "sha256")` | HMAC |
| `MbedTLS::CMAC.new(key, "aes")` | CMAC |
| `MbedTLS::Cipher.new("AES-128-CBC")` | AES in CBC and GCM, with 128, 192 or 256 bits |
| `MbedTLS::PKey::RSA`, `MbedTLS::PKey::EC` | keys: `new(pem)`, `generate`, `sign`, `verify`, `public_key`, `to_pem` |
