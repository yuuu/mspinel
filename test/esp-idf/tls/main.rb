# beside: ../support/tls_server.rb
# TLS over QEMU's Ethernet with an OpenSSL server, and MQTT over it.
require "network"
require "ssl_socket"
require "net/mqtt"
require "memory"

SERVER = "10.0.2.2"

Network::Ethernet.connect_timeout(30)
s = TCPSocket.new(SERVER, 8000)
CA, OTHER_CA, CERT, KEY = s.read.split("\n\n")
s.close

def session(ctx, hostname: "test.server", timeout: 20)
  ssl = SSLSocket.new(TCPSocket.new(SERVER, 8443), ctx)
  ssl.hostname = hostname
  ssl.timeout = timeout
  ssl.connect
end

def trusting(ca)
  ctx = SSLContext.new
  ctx.set_ca_pem(ca)
  ctx
end

def ask(ssl, question)
  ssl.puts question
  ssl.gets
end

def refused(what)
  yield
  puts "#{what}: no error"
rescue SocketError, IOError => e
  puts "#{what}: #{e.class}: #{e.message}"
end

# how many of the next n bytes are what "send" gives, read in pieces
def received(ssl, n)
  good = 0
  while good < n
    piece = ssl.read([1600, n - good].min)
    break if piece != "0123456789abcdef" * (piece.bytesize / 16)
    good += piece.bytesize
  end
  good
end

# the server is verified, and does not know us
def verified
  ssl = session(trusting(CA))
  p ssl.ssl_version, ssl.verify_result, ssl.connected?
  p ask(ssl, "hello over TLS"), ask(ssl, "who"), ask(ssl, "name")
  ssl.puts "send 40000" # more than two records
  p [40_000, received(ssl, 40_000)]
  ssl.write("x" * 5000 + "\n")
  p ssl.gets.bytesize
  ssl.puts "bye"
  p ssl.eof?, ssl.gets
  ssl.close
  p ssl.closed?
end

def with_certificate
  ctx = trusting(CA)
  ctx.set_cert_pem(CERT)
  ctx.set_key_pem(KEY)
  ssl = session(ctx)
  p ask(ssl, "who")
  ssl.close
end

def unverified
  ctx = SSLContext.new
  ctx.verify_mode = SSLContext::VERIFY_NONE
  ssl = session(ctx, hostname: nil)
  p ask(ssl, "name")
  ssl.close
end

def failures
  refused("another CA") { session(trusting(OTHER_CA)) }
  refused("the wrong name") { session(trusting(CA), hostname: "other.server") }
  refused("no CA of ours") { session(SSLContext.new) }
  refused("no name") { session(trusting(CA), hostname: nil) }
  refused("not a certificate") { session(trusting("nonsense")) }
  ssl = session(trusting(CA))
  ssl.timeout = 0.3
  refused("silence") { ask(ssl, "silence") }
  ssl.close
  refused("closed") { ssl.puts "hello" }
  server = TCPServer.new("127.0.0.1", 4433)
  mute = SSLSocket.new(TCPSocket.new("127.0.0.1", 4433), trusting(CA))
  mute.hostname = "test.server"
  mute.timeout = 0.3
  refused("a server that says nothing") { mute.connect }
  mute.close
  server.close
end

# what a session took comes back
def leak
  free = 0
  5.times do |i|
    verify = session(trusting(CA))
    ask(verify, "again")
    verify.close
    begin
      session(trusting(OTHER_CA))
    rescue SocketError
      nil
    end
    GC.start
    free = Memory.heap[:free] if i == 1
  end
  puts "a session leaks: #{free - Memory.heap[:free]} bytes over 3 rounds" if free - Memory.heap[:free] > 8000
end

def mqtt
  client = Net::MQTT::Client.new(SERVER, 8883, client_id: "chip", ssl_context: trusting(CA))
  client.connect
  client.subscribe("room/#", qos: 1)
  client.publish("room/light", "on", qos: 1)
  p client.receive(timeout: 5)
  client.publish("room/text", "x" * 2000)
  topic, payload = client.receive(timeout: 5)
  p [topic, payload.bytesize]
  client.disconnect
end

verified
with_certificate
unverified
failures
leak
mqtt
