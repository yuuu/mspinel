# The other end of test/esp-idf/tls, next to QEMU: a TLS server of lines on
# port 8443, an MQTT broker over TLS on 8883 that sends every PUBLISH back,
# and on 8000, in the clear, the certificates it has just made for them, so
# that none is kept in the repository.
require "openssl"
require "socket"

SERIAL = (1..).each

def certificate(name, issuer: nil, issuer_key: nil, extensions: {})
  key = OpenSSL::PKey::EC.generate("prime256v1")
  cert = OpenSSL::X509::Certificate.new
  cert.version = 2
  cert.serial = SERIAL.next
  cert.subject = OpenSSL::X509::Name.parse("/CN=#{name}")
  cert.issuer = issuer ? issuer.subject : cert.subject
  cert.public_key = key
  cert.not_before = Time.now - 86_400
  cert.not_after = Time.now + 86_400
  factory = OpenSSL::X509::ExtensionFactory.new(issuer || cert, cert)
  extensions.each { |id, value| cert.add_extension(factory.create_extension(id, value, id == "basicConstraints")) }
  cert.sign(issuer_key || key, "SHA256")
  [cert, key]
end

ca, ca_key = certificate("test CA", extensions: { "basicConstraints" => "CA:TRUE" })
other_ca, = certificate("another CA", extensions: { "basicConstraints" => "CA:TRUE" })
cert, key = certificate("test.server", issuer: ca, issuer_key: ca_key,
                                       extensions: { "subjectAltName" => "DNS:test.server,IP:10.0.2.2" })
client, client_key = certificate("test client", issuer: ca, issuer_key: ca_key)
PEMS = [ca, other_ca, client, client_key].map(&:to_pem)

context = OpenSSL::SSL::SSLContext.new
context.add_certificate(cert, key)
context.cert_store = OpenSSL::X509::Store.new.tap { |s| s.add_cert(ca) }
context.verify_mode = OpenSSL::SSL::VERIFY_PEER # asked for, not required

# the name each client asked for (SNI)
NAMES = {}.compare_by_identity
context.servername_cb = lambda do |(socket, name)|
  NAMES[socket] = name
  nil
end

def serve(port, context = nil, &block)
  server = TCPServer.new("0.0.0.0", port)
  Thread.new do
    loop do
      Thread.new(server.accept) do |socket|
        if context
          socket = OpenSSL::SSL::SSLSocket.new(socket, context)
          socket.sync_close = true
          socket.accept
        end
        block.call(socket)
      rescue SystemCallError, IOError, OpenSSL::SSL::SSLError => e
        puts "#{port}: #{e.message}"
      ensure
        socket.close
      end
    end
  end
end

def lines(io)
  while (line = io.gets)
    case line.chomp
    when "who" then io.puts(io.peer_cert ? io.peer_cert.subject.to_s : "nobody")
    when "name" then io.puts(NAMES[io] || "none")
    when /\Asend (\d+)\z/ then io.write("0123456789abcdef" * ($1.to_i / 16))
    when "silence" then nil
    when "bye" then break
    else io.write(line)
    end
  end
end

def packet(io)
  type = io.getbyte or return
  size = shift = 0
  loop do
    byte = io.getbyte
    size |= (byte & 0x7f) << shift
    shift += 7
    break if byte < 0x80
  end
  [type, size, size.zero? ? "".b : io.read(size)]
end

def broker(io)
  while (type, size, body = packet(io))
    case type >> 4
    when 1 then io.write("\x20\x02\x00\x00".b)
    when 8 then io.write("\x90\x03".b + body.byteslice(0, 2) + "\x01".b)
    when 12 then io.write("\xd0\x00".b)
    when 14 then break
    when 3
      topic = body.unpack1("n")
      if type & 0x06 != 0 # QoS 1: acknowledged, and sent back with QoS 0
        io.write("\x40\x02".b + body.byteslice(2 + topic, 2))
        body = body.byteslice(0, 2 + topic) + body.byteslice((4 + topic)..)
        size -= 2
      end
      header = [0x30]
      loop do
        header << (size > 127 ? size & 0x7f | 0x80 : size)
        break if (size >>= 7).zero?
      end
      io.write(header.pack("C*") + body)
    end
  end
end

serve(8000) { |io| io.write(PEMS.join("\n")) }
serve(8443, context) { |io| lines(io) }
serve(8883, context) { |io| broker(io) }
$stdout.sync = true
puts "listening"
sleep
