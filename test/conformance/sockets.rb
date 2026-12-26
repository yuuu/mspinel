# Spinel's sockets over lwIP's loopback, with no interface up and no package
# required.
require "socket"

server = TCPServer.new("127.0.0.1", 8080)
client = TCPSocket.new("127.0.0.1", 8080)
peer = server.accept
client.puts "hello over TCP"
p peer.gets
peer.write("x" * 5000)
peer.close
p client.read.bytesize
client.close

begin
  TCPSocket.new("127.0.0.1", 9)
rescue SystemCallError => e
  puts e.class
end

a = UDPSocket.new
a.bind("127.0.0.1", 5000)
b = UDPSocket.new
b.send("a datagram", 0, "127.0.0.1", 5000)
p a.recvfrom(100)[0]
p Socket.gethostname
p Addrinfo.tcp("127.0.0.1", 80).ip_address

p IO.select([a], nil, nil, 0.05)
b.send("another", 0, "127.0.0.1", 5000)
p IO.select([a], nil, nil, 1)[0].size
p IO.select([a], [b], nil, 0)[1].size
