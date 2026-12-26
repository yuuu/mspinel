# A Pico 2 has no network of its own, and says so.
require "network"

p Network::WiFi.init
p Network::WiFi.tcpip_link_status_name
p Network::WiFi.ipv4_address
[-> { Network::WiFi.connect_timeout("home", "password", Network::WiFi::Auth::WPA2_AES_PSK, 1) },
 -> { Network::WiFi::AccessPoint.start("rpspinel", "password") },
 -> { Network::Ethernet.connect_timeout(1) }].each do |f|
  f.call
  puts "no error"
rescue IOError => e
  puts "IOError: #{e.message}"
end
