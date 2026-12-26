# Net::MQTT over TCP, with a broker on the chip itself: tasks/broker.rb,
# a program of its own on the other end of lwIP's loopback.
require "net/mqtt"
require "task"

ready = Task::Queue.new(:ready)
broker = Task.new(:broker)
puts ready.pop

client = Net::MQTT::Client.new("127.0.0.1", 1883, client_id: "chip", keep_alive: 1)
client.connect
p client.connected?
client.subscribe("room/#", qos: 1)
client.publish("room/light", "on", qos: 1)
p client.receive(timeout: 2)
client.publish("room/text", "x" * 2000)
topic, payload = client.receive(timeout: 2)
p [topic, payload.bytesize]
p client.receive(timeout: 0.9) # a ping is sent meanwhile
client.disconnect
p client.connected?
p broker.value
