---
layout: doc
title: mbedtls
description: ハッシュ、暗号、鍵を扱います。ESP32-S3で使えます。
---

```ruby
require "mbedtls"

digest = MbedTLS::Digest.new(:sha256)
digest.update("hello")
puts digest.finish.unpack1("H*")
```

インターフェースはPicoRubyに合わせています。結果はバイナリ文字列で返ります。RP2350では、このパッケージを使うプログラムはビルドできません。

| クラス | 説明 |
|---|---|
| `MbedTLS::Digest.new(:sha256)` | SHA-256。`:sha1`を渡すとSHA-1 |
| `MbedTLS::HMAC.new(key, "sha256")` | HMAC |
| `MbedTLS::CMAC.new(key, "aes")` | CMAC |
| `MbedTLS::Cipher.new("AES-128-CBC")` | AESのCBCとGCM。鍵長は128、192、256ビット |
| `MbedTLS::PKey::RSA`、`MbedTLS::PKey::EC` | 鍵。`new(pem)`、`generate`、`sign`、`verify`、`public_key`、`to_pem`があります |
