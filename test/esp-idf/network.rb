# QEMU's Ethernet with its user-mode network: DHCP hands out 10.0.2.15
# behind the gateway 10.0.2.2, whose name server is at 10.0.2.3.
require "network"
require "socket"

p Network::Ethernet.link_connected?
p Network::Ethernet.ipv4_address
p Network::Ethernet.connect_timeout(30)
p Network::Ethernet.link_connected?
p Network::Ethernet.ipv4_address
p Network::Ethernet.ipv4_netmask
p Network::Ethernet.ipv4_gateway
p Network::Ethernet.dhcp_supplied?
p Network::Ethernet.connect_timeout(1)

# over the interface, not the loopback: QEMU answers for a port of the
# gateway that nobody listens on
begin
  TCPSocket.new("10.0.2.2", 9)
rescue SystemCallError => e
  puts e.class
end

p Network::WiFi.initialized?
p Network::WiFi.tcpip_link_status_name
p Network::WiFi.ipv4_address
