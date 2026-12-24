# As much of a broker as one client needs: it sends every PUBLISH back
require "socket"
require "task"

def read_packet(io)
  type = io.getbyte or return nil
  size = 0
  shift = 0
  loop do
    byte = io.getbyte
    size |= (byte & 0x7f) << shift
    shift += 7
    break if byte < 0x80
  end
  [type, size.zero? ? "".b : io.read(size)]
end

server = TCPServer.new("127.0.0.1", 1883)
Task::Queue.new(:ready).push("the broker listens")
io = server.accept
pings = 0
while (packet = read_packet(io))
  type, body = packet
  case type >> 4
  when 1 then io.write("\x20\x02\x00\x00".b) # CONNECT, CONNACK
  when 8 then io.write("\x90\x03".b + body.byteslice(0, 2) + "\x01".b) # SUBSCRIBE, SUBACK
  when 12                                                       # PINGREQ, PINGRESP
    pings += 1
    io.write("\xd0\x00".b)
  when 3                                                        # PUBLISH
    size = body.getbyte(0) * 256 + body.getbyte(1)
    topic = body.byteslice(0, size + 2)
    rest = body.byteslice(size + 2, body.bytesize)
    if type & 6 != 0
      io.write("\x40\x02".b + rest.byteslice(0, 2)) # PUBACK
      rest = rest.byteslice(2, rest.bytesize)
    end
    out = topic + rest
    n = out.bytesize
    io.write([0x30, (n & 0x7f) | 0x80, n >> 7].pack("C*") + out)
  when 14 then break # DISCONNECT
  end
end
io.close
exit(pings.positive? ? 0 : 1)
