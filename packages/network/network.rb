# Network interfaces, with PicoRuby's interface (picoruby-network):
# Network::WiFi joins an access point, and once it has an address, Spinel's
# `require "socket"` (TCPSocket, TCPServer, UDPSocket, as in CRuby) talks
# over it. Network::WiFi::AccessPoint makes the board an access point of its
# own, for others to join (with or without joining a network itself).
# Network::Ethernet is a wired one. On a board without Wi-Fi, init answers
# false. The C half is network.c and each port's
# (include/mspinel_network.h, ports/).
module MspinelNetwork
  ffi_const :MSPINEL_NET_WIFI, 0
  ffi_const :MSPINEL_NET_WIFI_AP, 1
  ffi_const :MSPINEL_NET_ETHERNET, 2
  ffi_const :MSPINEL_NET_ADDRESS, 0
  ffi_const :MSPINEL_NET_NETMASK, 1
  ffi_const :MSPINEL_NET_GATEWAY, 2
  ffi_const :MSPINEL_WIFI_OPEN, 0
  ffi_const :MSPINEL_WIFI_WPA, 1
  ffi_const :MSPINEL_WIFI_WPA2, 2
  ffi_const :MSPINEL_WIFI_WPA_WPA2, 3
  ffi_const :MSPINEL_WIFI_WPA3, 4
  ffi_const :MSPINEL_NET_REFUSED, 1
  ffi_const :MSPINEL_NET_TIMED_OUT, 2
  ffi_func :mspinel_net_ipv4, [:int, :int], :str
  ffi_func :mspinel_net_up, [:int], :int
  ffi_func :mspinel_net_dhcp_supplied, [:int], :int
  ffi_func :mspinel_wifi_init, [:str], :int
  ffi_func :mspinel_wifi_initialized, [], :int
  ffi_func :mspinel_wifi_connect, [:str, :str, :int, :int], :int
  ffi_func :mspinel_wifi_disconnect, [], :int
  ffi_func :mspinel_wifi_link_status, [], :int
  ffi_func :mspinel_wifi_start_ap, [:str, :str, :int, :int], :int
  ffi_func :mspinel_wifi_ap_max, [], :int
  ffi_func :mspinel_wifi_stop_ap, [], :int
  ffi_func :mspinel_wifi_ap_on, [], :int
  ffi_func :mspinel_wifi_ap_stations, [], :int
  ffi_func :mspinel_eth_connect, [:int], :int
  ffi_func :mspinel_reason, [], :str

  # figure: MSPINEL_NET_ADDRESS, _NETMASK or _GATEWAY
  def self.address(interface, figure)
    addr = MspinelNetwork.mspinel_net_ipv4(interface, figure)
    addr.empty? ? nil : addr
  end

  # connect's result: true with an address, false when the network refused
  # us, Network::ConnectTimeout when the time ran out
  def self.connected(rc, what)
    return true if rc == 0
    return false if rc == MspinelNetwork::MSPINEL_NET_REFUSED
    raise Network::ConnectTimeout, "#{what}: connection timeout" if rc == MspinelNetwork::MSPINEL_NET_TIMED_OUT
    raise IOError, "#{what}: #{MspinelNetwork.mspinel_reason}"
  end
end

module Network
  class ConnectTimeout < RuntimeError
  end

  class WiFi
    # the security to join a network with (on an ESP32, the weakest it may
    # have)
    class Auth
      OPEN = MspinelNetwork::MSPINEL_WIFI_OPEN
      WPA_TKIP_PSK = MspinelNetwork::MSPINEL_WIFI_WPA
      WPA2_AES_PSK = MspinelNetwork::MSPINEL_WIFI_WPA2
      WPA2_MIXED_PSK = MspinelNetwork::MSPINEL_WIFI_WPA_WPA2
      WPA3_PSK = MspinelNetwork::MSPINEL_WIFI_WPA3
    end

    LINK_DOWN = 0
    LINK_NOIP = 2
    LINK_UP = 3
    LINK_NONET = 5

    # country: a two-letter code ("JP") for the channels allowed; without
    # one, those allowed everywhere. force: accepted for PicoRuby's sake and
    # ignored
    #: (?String?, ?force: bool) -> bool
    def self.init(country = nil, force: false)
      return true if initialized?
      err = MspinelNetwork.mspinel_wifi_init(country)
      return true if err == 0
      puts "Network::WiFi.init failed: #{MspinelNetwork.mspinel_reason}"
      false
    end

    #: () -> bool
    def self.initialized?
      MspinelNetwork.mspinel_wifi_initialized != 0
    end

    # Joins ssid and waits up to timeout seconds for DHCP's address
    #: (String, String?, Integer, ?top) -> bool
    def self.connect_timeout(ssid, password, auth, timeout = 60)
      init unless initialized?
      rc = MspinelNetwork.mspinel_wifi_connect(ssid, password, auth, (timeout * 1000).to_i)
      MspinelNetwork.connected(rc, "Wi-Fi #{ssid}")
    end

    # Leaves the network (an AccessPoint stays up)
    #: () -> bool
    def self.disconnect
      MspinelNetwork.mspinel_wifi_disconnect == 0
    end

    # connect_timeout turns the station on (beside an AccessPoint, if one is up)
    #: () -> bool
    def self.enable_sta_mode
      true
    end

    #: () -> Integer
    def self.tcpip_link_status
      MspinelNetwork.mspinel_wifi_link_status
    end

    #: () -> String
    def self.tcpip_link_status_name
      case tcpip_link_status
      when LINK_DOWN then "LINK_DOWN"
      when LINK_NOIP then "LINK_NOIP"
      when LINK_UP then "LINK_UP"
      when LINK_NONET then "LINK_NONET"
      else "UNKNOWN_STATUS"
      end
    end

    #: () -> bool
    def self.link_connected?
      tcpip_link_status == LINK_UP
    end

    #: () -> String?
    def self.ipv4_address = MspinelNetwork.address(MspinelNetwork::MSPINEL_NET_WIFI, MspinelNetwork::MSPINEL_NET_ADDRESS)
    #: () -> String?
    def self.ipv4_netmask = MspinelNetwork.address(MspinelNetwork::MSPINEL_NET_WIFI, MspinelNetwork::MSPINEL_NET_NETMASK)
    #: () -> String?
    def self.ipv4_gateway = MspinelNetwork.address(MspinelNetwork::MSPINEL_NET_WIFI, MspinelNetwork::MSPINEL_NET_GATEWAY)

    #: () -> bool
    def self.dhcp_supplied?
      MspinelNetwork.mspinel_net_dhcp_supplied(MspinelNetwork::MSPINEL_NET_WIFI) != 0
    end

    # The chip as an access point: others join it and get an address from
    # its DHCP server (192.168.4.2 on); it is 192.168.4.1. It can run alone
    # or beside the station (connect_timeout), which then decides the
    # channel: there is one radio.
    class AccessPoint
      # password: 8 to 63 characters for WPA2, or nil for an open network.
      # channel: 1 to 13; max_connections: how many stations get an
      # address, 1 to 8 on a Pico 2 W and 10 on an ESP32. Answers true once it is up; raises ArgumentError for a setting it cannot take
      #: (String, ?String?, ?channel: Integer, ?max_connections: Integer) -> bool
      def self.start(ssid, password = nil, channel: 1, max_connections: 4)
        pw = password.nil? ? "" : password
        if ssid.empty? || ssid.bytesize > 32
          raise ArgumentError, "Wi-Fi access point: the SSID must be 1 to 32 bytes"
        end
        if !pw.empty? && (pw.bytesize < 8 || pw.bytesize > 63)
          raise ArgumentError, "Wi-Fi access point: the password must be 8 to 63 characters, or nil"
        end
        raise ArgumentError, "Wi-Fi access point: channel 1 to 13" if channel < 1 || channel > 13
        WiFi.init unless WiFi.initialized?
        raise IOError, "Wi-Fi access point #{ssid}: Wi-Fi is not started" unless WiFi.initialized?
        max = MspinelNetwork.mspinel_wifi_ap_max
        if max_connections < 1 || max_connections > max
          raise ArgumentError, "Wi-Fi access point: max_connections 1 to #{max}"
        end

        err = MspinelNetwork.mspinel_wifi_start_ap(ssid, pw, channel, max_connections)
        return true if err == 0
        raise IOError, "Wi-Fi access point #{ssid}: #{MspinelNetwork.mspinel_reason}"
      end

      #: () -> bool
      def self.stop
        MspinelNetwork.mspinel_wifi_stop_ap == 0
      end

      #: () -> bool
      def self.started?
        MspinelNetwork.mspinel_wifi_ap_on != 0
      end

      # how many stations have joined it
      #: () -> Integer
      def self.station_count
        MspinelNetwork.mspinel_wifi_ap_stations
      end

      #: () -> String?
      def self.ipv4_address = MspinelNetwork.address(MspinelNetwork::MSPINEL_NET_WIFI_AP, MspinelNetwork::MSPINEL_NET_ADDRESS)
      #: () -> String?
      def self.ipv4_netmask = MspinelNetwork.address(MspinelNetwork::MSPINEL_NET_WIFI_AP, MspinelNetwork::MSPINEL_NET_NETMASK)
    end
  end

  # A wired interface. The only one so far is the one QEMU gives an ESP32
  # (OpenCores Ethernet, on its user-mode network), for running network
  # programs without a board.
  class Ethernet
    # Starts the interface and waits up to timeout seconds for an address
    #: (?top) -> bool
    def self.connect_timeout(timeout = 60)
      MspinelNetwork.connected(MspinelNetwork.mspinel_eth_connect((timeout * 1000).to_i), "Ethernet")
    end

    #: () -> bool
    def self.link_connected?
      MspinelNetwork.mspinel_net_up(MspinelNetwork::MSPINEL_NET_ETHERNET) != 0
    end

    #: () -> String?
    def self.ipv4_address = MspinelNetwork.address(MspinelNetwork::MSPINEL_NET_ETHERNET, MspinelNetwork::MSPINEL_NET_ADDRESS)
    #: () -> String?
    def self.ipv4_netmask = MspinelNetwork.address(MspinelNetwork::MSPINEL_NET_ETHERNET, MspinelNetwork::MSPINEL_NET_NETMASK)
    #: () -> String?
    def self.ipv4_gateway = MspinelNetwork.address(MspinelNetwork::MSPINEL_NET_ETHERNET, MspinelNetwork::MSPINEL_NET_GATEWAY)

    #: () -> bool
    def self.dhcp_supplied?
      MspinelNetwork.mspinel_net_dhcp_supplied(MspinelNetwork::MSPINEL_NET_ETHERNET) != 0
    end
  end
end
