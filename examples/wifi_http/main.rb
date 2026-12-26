require "board"
require "led"
require "network"
require "socket"
require_relative "config"

# Joins Wi-Fi, fetches a page over plain HTTP, and then serves one itself:
# open the address it prints in a browser to switch the board's LED.
#
#
#   cp examples/wifi_http/config.example.rb examples/wifi_http/config.rb
#   bundle exec rake flash monitor PROJECT=examples/wifi_http BOARD=pico2_w # or xiao_esp32s3
Network::WiFi.init("JP") or abort "this board has no Wi-Fi"
Network::WiFi.connect_timeout(WIFI_SSID, WIFI_PASSWORD, Network::WiFi::Auth::WPA2_AES_PSK, 30) or
  abort "#{WIFI_SSID} refused the password"
puts "joined #{WIFI_SSID} as #{Network::WiFi.ipv4_address}"

s = TCPSocket.new("example.com", 80)
s.write("HEAD / HTTP/1.1\r\nHost: example.com\r\nConnection: close\r\n\r\n")
puts "example.com: #{s.gets}"
s.close

def answer(client)
  path = client.gets.to_s.split[1]
  while (line = client.gets) && line != "\r\n"
  end
  LED.write(path == "/on") if ["/on", "/off"].include?(path)
  body = "<!DOCTYPE html><title>#{Board::NAME}</title><p>The LED is #{LED.on? ? "on" : "off"}." \
         "<p><a href=/on>on</a> <a href=/off>off</a>"
  client.write("HTTP/1.1 200 OK\r\nContent-Type: text/html\r\nContent-Length: #{body.bytesize}\r\nConnection: close\r\n\r\n#{body}")
end

server = TCPServer.new("0.0.0.0", 80)
puts "serving http://#{Network::WiFi.ipv4_address}/"
loop do
  client = server.accept
  begin
    answer(client)
  rescue SystemCallError, IOError => e
    puts e.message
  ensure
    client.close
  end
end
