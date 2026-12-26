# The network package's Ruby and common C (packages/network/network.c) over
# a radio that plays what each test scripts
# (packages/network/ports/host/network.c): how a connect ends.
require "network"
require_relative "support/assert"

module RadioStub
  ffi_func :stub_wifi_script, [:str], :void
  ffi_func :stub_wifi_fail_init, [], :void
  ffi_func :stub_wifi_joins, [], :int
  ffi_func :stub_wifi_leaves, [], :int
  ffi_func :stub_wifi_auth, [], :int
  ffi_func :stub_wifi_ssid, [], :str
  ffi_func :stub_wifi_password, [], :str
  ffi_func :stub_wifi_ap_arg, [:int], :int
end

WPA2 = Network::WiFi::Auth::WPA2_AES_PSK

# states: MSPINEL_STATION_*, one a look: 0 down, 1 joined, 2 up, 3 lost, 4 refused
def connect(states, timeout = 2, password: "password")
  RadioStub.stub_wifi_script(states)
  Network::WiFi.connect_timeout("home", password, WPA2, timeout)
end

test("init fails on a board without Wi-Fi, and a connect then raises") do
  RadioStub.stub_wifi_fail_init
  assert_equal false, Network::WiFi.init("JP")
  assert_equal false, Network::WiFi.initialized?
  assert_equal "LINK_NONET", Network::WiFi.tcpip_link_status_name
  RadioStub.stub_wifi_fail_init
  message = assert_raises(IOError) { connect("2") }
  assert_equal "Wi-Fi home: Wi-Fi is not started", message
end

test("init takes a country's two letters, and once is enough") do
  assert_equal false, Network::WiFi.init("Japan")
  assert_equal true, Network::WiFi.init("JP")
  assert_equal true, Network::WiFi.init
  assert Network::WiFi.initialized?
end

test("a connect waits for the address") do
  assert_equal true, connect("0112")
  assert_equal 1, RadioStub.stub_wifi_joins
  assert_equal ["home", "password", WPA2], [RadioStub.stub_wifi_ssid, RadioStub.stub_wifi_password, RadioStub.stub_wifi_auth]
  assert Network::WiFi.link_connected?
  assert_equal ["10.0.2.15", "255.255.255.0", "10.0.2.2"],
               [Network::WiFi.ipv4_address, Network::WiFi.ipv4_netmask, Network::WiFi.ipv4_gateway]
  assert Network::WiFi.dhcp_supplied?
end

test("a network that refuses us answers false at once") do
  assert_equal false, connect("014")
  assert_equal 1, RadioStub.stub_wifi_joins
  assert_equal nil, Network::WiFi.ipv4_address
end

test("one not heard or lost is joined again") do
  assert_equal true, connect("3132")
  assert_equal 3, RadioStub.stub_wifi_joins
end

test("the time running out raises, and gives the join up") do
  message = assert_raises(Network::ConnectTimeout) { connect("1", 0.1) }
  assert_equal "Wi-Fi home: connection timeout", message
  assert_equal 1, RadioStub.stub_wifi_leaves
  assert_equal "LINK_NOIP", Network::WiFi.tcpip_link_status_name
end

test("without a password the network is an open one") do
  assert_equal true, connect("2", password: nil)
  assert_equal ["", Network::WiFi::Auth::OPEN], [RadioStub.stub_wifi_password, RadioStub.stub_wifi_auth]
end

test("names and passwords too long are refused") do
  assert_raises(IOError) { Network::WiFi.connect_timeout("x" * 33, "password", WPA2, 1) }
  assert_raises(IOError) { Network::WiFi.connect_timeout("", "password", WPA2, 1) }
  assert_raises(IOError) { Network::WiFi.connect_timeout("home", "x" * 65, WPA2, 1) }
end

test("disconnect takes the address away") do
  connect("2")
  assert_equal true, Network::WiFi.disconnect
  assert_equal nil, Network::WiFi.ipv4_address
  assert_equal "LINK_DOWN", Network::WiFi.tcpip_link_status_name
end

test("an access point checks its settings before the C side sees them") do
  ap = Network::WiFi::AccessPoint
  assert_raises(ArgumentError) { ap.start("") }
  assert_raises(ArgumentError) { ap.start("ap", "short") }
  assert_raises(ArgumentError) { ap.start("ap", nil, channel: 14) }
  message = assert_raises(ArgumentError) { ap.start("ap", nil, max_connections: 9) }
  assert_equal "Wi-Fi access point: max_connections 1 to 8", message
  assert_equal false, ap.started?
  assert_equal true, ap.start("ap", "password", channel: 6, max_connections: 2)
  assert_equal [6, 2], [RadioStub.stub_wifi_ap_arg(0), RadioStub.stub_wifi_ap_arg(1)]
  assert ap.started? && !ap.ipv4_address.nil?
  assert_equal true, ap.stop
  assert_equal nil, ap.ipv4_address
end

test("a board without Ethernet says so") do
  message = assert_raises(IOError) { Network::Ethernet.connect_timeout(1) }
  assert_equal "Ethernet: the board has no Ethernet", message
  assert_equal nil, Network::Ethernet.ipv4_address
end

finish
