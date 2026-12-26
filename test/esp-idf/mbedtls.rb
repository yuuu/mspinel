# Mbed TLS with ESP-IDF's hardware SHA and AES, against values from OpenSSL
# and the RFCs.
require "mbedtls"

def hex(s) = s.unpack1("H*")

d = MbedTLS::Digest.new(:sha256)
d.update("ab")
d.update("c")
puts hex(d.finish)
d = MbedTLS::Digest.new(:sha1)
d.update("abc")
puts hex(d.finish)

h = MbedTLS::HMAC.new("key", "sha256")
h.update("The quick brown fox jumps over the lazy dog")
puts hex(h.digest)

key = "0123456789abcdef"
iv = "fedcba9876543210"
c = MbedTLS::Cipher.new("AES-128-CBC")
c.encrypt
c.key = key
c.iv = iv
enc = c.update("espinel on the ESP32-S3") + c.finish
puts hex(enc)
c = MbedTLS::Cipher.new("AES-128-CBC")
c.decrypt
c.key = key
c.iv = iv
puts c.update(enc) + c.finish

# RFC 4493's first example: the empty message
m = MbedTLS::CMAC.new(["2b7e151628aed2a6abf7158809cf4f3c"].pack("H*"), "aes")
puts hex(m.digest)

key = "0123456789abcdef0123456789abcdef"
iv = "0123456789ab"
c = MbedTLS::Cipher.new("AES-256-GCM")
c.encrypt
c.key = key
c.iv = iv
c.update_ad("header")
enc = c.update("x" * 100) + c.finish
tag = c.write_tag
puts "#{enc.bytesize} #{tag.bytesize}"
c = MbedTLS::Cipher.new("AES-256-GCM")
c.decrypt
c.key = key
c.iv = iv
c.update_ad("header")
dec = c.update(enc) + c.finish
puts dec == "x" * 100
puts c.check_tag(tag)
puts c.check_tag(tag.reverse)

c = MbedTLS::Cipher.new("AES-128-CBC")
c.decrypt
c.key = "0123456789abcdef"
c.iv = "fedcba9876543210"
c.update("0123456789abcdef")
begin
  c.finish
rescue RuntimeError => e
  puts e.message
end

k = MbedTLS::PKey::EC.generate
puts k.private?
puts k.to_pem.lines.first
pub = k.public_key
puts pub.private?
puts pub.to_pem.lines.first
sig = k.sign(MbedTLS::Digest.new(:sha256), "hello")
puts pub.verify(MbedTLS::Digest.new(:sha256), sig, "hello")
puts pub.verify(MbedTLS::Digest.new(:sha256), sig, "hellO")
begin
  MbedTLS::PKey::RSA.new(k.to_pem)
rescue MbedTLS::PKey::PKeyError => e
  puts e.message
end
begin
  MbedTLS::PKey::EC.new("not a key")
rescue MbedTLS::PKey::PKeyError => e
  puts e.message
end

def attempt
  yield
  puts "no error"
rescue RuntimeError, ArgumentError, MbedTLS::PKey::PKeyError => e
  puts "#{e.class}: #{e.message}"
end

# every way to cut the input gives one answer: SHA-256 of 200 bytes, around
# its 64-byte blocks
text = (0...200).map { |i| (i % 26 + 97).chr }.join
[1, 55, 56, 63, 64, 65, 128, 200].each do |n|
  d = MbedTLS::Digest.new(:sha256)
  i = 0
  while i < 200
    d.update(text.byteslice(i, n))
    i += n
  end
  puts hex(d.finish)
end
attempt { d.finish }
attempt { MbedTLS::Digest.new(:md5) }

# HMAC with a key longer than a block, and used again
h = MbedTLS::HMAC.new("k" * 100, "sha256")
h.update(text)
puts h.hexdigest
attempt { h.update("more") }
h.reset
h.update(text)
puts h.hexdigest

# RFC 4493's examples of 16, 40 and 64 bytes, cut in 7
message = ["6bc1bee22e409f96e93d7e117393172aae2d8a571e03ac9c9eb76fac45af8e51" \
           "30c81c46a35ce411e5fbc1191a0a52eff69f2445df4f9b17ad2b417be66c3710"].pack("H*")
[16, 40, 64].each do |n|
  i = 0
  while i < n
    m.update(message.byteslice(i, [7, n - i].min))
    i += 7
  end
  puts hex(m.digest)
end

# CBC a few bytes at a time, both ways, and a whole number of blocks
[33, 48].each do |n|
  [true, false].each do |encrypt|
    c = MbedTLS::Cipher.new("AES-256-CBC")
    encrypt ? c.encrypt : c.decrypt
    c.iv = "fedcba9876543210"
    c.key = key
    input = encrypt ? text.byteslice(0, n) : enc
    out = "".b
    i = 0
    while i < input.bytesize
      out << c.update(input.byteslice(i, 5))
      i += 5
    end
    out << c.finish
    enc = out if encrypt
    puts encrypt ? hex(out) : out
  end
end

# GCM against OpenSSL, in pieces
c = MbedTLS::Cipher.new("AES-128-GCM")
attempt { c.update("too soon") }
c.encrypt
attempt { c.key = "short" }
c.key = "0123456789abcdef"
c.iv = iv
c.update_ad("header")
puts hex(c.update("GCM in ") + c.update("two pieces") + c.finish)
attempt { c.update_ad("late") }
attempt { c.update("more") }
puts hex(c.write_tag)

# every way to cut GCM's input gives one answer, both ways
gcm = lambda do |encrypt, input, n|
  c = MbedTLS::Cipher.new("AES-256-GCM")
  encrypt ? c.encrypt : c.decrypt
  c.key = key
  c.iv = iv
  c.update_ad("header")
  out = "".b
  i = 0
  while i < input.bytesize
    out << c.update(input.byteslice(i, n))
    i += n
  end
  out << c.finish
  [out, c.write_tag]
end
whole, whole_tag = gcm.call(true, text, 200)
puts hex(whole[-8, 8] + whole_tag)
[1, 7, 16, 17, 33].each do |n|
  p [gcm.call(true, text, n) == [whole, whole_tag], gcm.call(false, whole, n) == [text.b, whole_tag]]
end

attempt { pub.sign(MbedTLS::Digest.new(:sha256), "hello") }
attempt { MbedTLS::PKey::EC.generate("secp1") }
p MbedTLS::PKey::EC.new(k.to_pem).to_pem == k.to_pem
