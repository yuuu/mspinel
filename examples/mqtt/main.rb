require "led"
require "machine"
require "net/mqtt"
require "network"
require_relative "config"

# Talks to an MQTT broker over Wi-Fi: publishes the uptime every 10 seconds
# to <id>/uptime, and switches the board's LED on "on" and "off" from
# <id>/led.
#
#   docker run -p 1883:1883 eclipse-mosquitto mosquitto -c /mosquitto-no-auth.conf
#   cp examples/mqtt/config.example.rb examples/mqtt/config.rb
#   bundle exec rake flash monitor PROJECT=examples/mqtt BOARD=pico2_w # or xiao_esp32s3
Network::WiFi.init("JP") or abort "this board has no Wi-Fi"
Network::WiFi.connect_timeout(WIFI_SSID, WIFI_PASSWORD, Network::WiFi::Auth::WPA2_AES_PSK, 30) or
  abort "#{WIFI_SSID} refused the password"

id = "rpspinel-#{Machine.unique_id.downcase}"
client = Net::MQTT::Client.new(BROKER, 1883, client_id: id, will_topic: "#{id}/status", will_payload: "offline")
client.connect
client.publish("#{id}/status", "online", retain: true)
client.subscribe("#{id}/led", qos: 1)
puts "connected as #{id}"
loop do
  topic, payload = client.receive(timeout: 10)
  if topic
    puts "#{topic}: #{payload}"
    LED.write(payload == "on")
  else
    client.publish("#{id}/uptime", Process.clock_gettime(Process::CLOCK_MONOTONIC).to_i.to_s)
  end
end
