# Wi-Fi on the Pico 2 W, with PicoRuby's interface (picoruby-network):
# Network::WiFi joins an access point, and once it has an address, Spinel's
# `require "socket"` (TCPSocket, TCPServer, UDPSocket, as in CRuby) talks
# over it. Network::WiFi::AccessPoint makes the board an access point of its
# own, for others to join (with or without joining a network itself). On a
# board without Wi-Fi, init answers false. The C half is network.c in this
# package.
module PicoNetwork
  ffi_func :rpspinel_err_name, [:int], :str
  ffi_func :rpspinel_net_ipv4, [:int, :int], :str
  ffi_func :rpspinel_net_up, [:int], :int
  ffi_func :rpspinel_net_dhcp_supplied, [:int], :int
  ffi_func :rpspinel_wifi_auth_open, [], :int
  ffi_func :rpspinel_wifi_auth_wpa_psk, [], :int
  ffi_func :rpspinel_wifi_auth_wpa2_psk, [], :int
  ffi_func :rpspinel_wifi_auth_wpa_wpa2_psk, [], :int
  ffi_func :rpspinel_wifi_auth_wpa3_psk, [], :int
  ffi_func :rpspinel_wifi_init, [:str], :int
  ffi_func :rpspinel_wifi_initialized, [], :int
  ffi_func :rpspinel_wifi_connect, [:str, :str, :int, :int], :int
  ffi_func :rpspinel_wifi_disconnect, [], :int
  ffi_func :rpspinel_wifi_link_status, [], :int
  ffi_func :rpspinel_wifi_start_ap, [:str, :str, :int, :int], :int
  ffi_func :rpspinel_wifi_stop_ap, [], :int
  ffi_func :rpspinel_wifi_ap_on, [], :int
  ffi_func :rpspinel_wifi_ap_stations, [], :int

  # network.c's interface numbers
  WIFI = 0
  WIFI_AP = 1

  def self.address(ifc, which)
    addr = PicoNetwork.rpspinel_net_ipv4(ifc, which)
    addr.empty? ? nil : addr
  end

  # connect's result: true with an address, false when the network refused
  # us, Network::ConnectTimeout when the time ran out
  def self.connected(rc, what)
    return true if rc == 0
    return false if rc == 1
    raise Network::ConnectTimeout, "#{what}: connection timeout" if rc == 2
    raise IOError, "#{what}: #{PicoNetwork.rpspinel_err_name(rc)}"
  end
end

module Network
  class ConnectTimeout < RuntimeError
  end

  class WiFi
    # the security to join a network with
    class Auth
      OPEN = PicoNetwork.rpspinel_wifi_auth_open
      WPA_TKIP_PSK = PicoNetwork.rpspinel_wifi_auth_wpa_psk
      WPA2_AES_PSK = PicoNetwork.rpspinel_wifi_auth_wpa2_psk
      WPA2_MIXED_PSK = PicoNetwork.rpspinel_wifi_auth_wpa_wpa2_psk
      WPA3_PSK = PicoNetwork.rpspinel_wifi_auth_wpa3_psk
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
      err = PicoNetwork.rpspinel_wifi_init(country)
      return true if err == 0
      puts "Network::WiFi.init failed: #{PicoNetwork.rpspinel_err_name(err)}"
      false
    end

    #: () -> bool
    def self.initialized?
      PicoNetwork.rpspinel_wifi_initialized != 0
    end

    # Joins ssid and waits up to timeout seconds for DHCP's address
    #: (String, String?, Integer, ?top) -> bool
    def self.connect_timeout(ssid, password, auth, timeout = 60)
      init unless initialized?
      rc = PicoNetwork.rpspinel_wifi_connect(ssid, password, auth, (timeout * 1000).to_i)
      PicoNetwork.connected(rc, "Wi-Fi #{ssid}")
    end

    # Leaves the network (an AccessPoint stays up)
    #: () -> bool
    def self.disconnect
      PicoNetwork.rpspinel_wifi_disconnect == 0
    end

    # connect_timeout turns the station on (beside an AccessPoint, if one is up)
    #: () -> bool
    def self.enable_sta_mode
      true
    end

    #: () -> Integer
    def self.tcpip_link_status
      PicoNetwork.rpspinel_wifi_link_status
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
    def self.ipv4_address = PicoNetwork.address(PicoNetwork::WIFI, 0)
    #: () -> String?
    def self.ipv4_netmask = PicoNetwork.address(PicoNetwork::WIFI, 1)
    #: () -> String?
    def self.ipv4_gateway = PicoNetwork.address(PicoNetwork::WIFI, 2)

    #: () -> bool
    def self.dhcp_supplied?
      PicoNetwork.rpspinel_net_dhcp_supplied(PicoNetwork::WIFI) != 0
    end

    # The chip as an access point: others join it and get an address from
    # its DHCP server (192.168.4.2 on); it is 192.168.4.1. It can run alone
    # or beside the station (connect_timeout), which then decides the
    # channel: there is one radio.
    class AccessPoint
      # password: 8 to 63 characters for WPA2, or nil for an open network.
      # channel: 1 to 13; max_connections: how many stations get an
      # address, 1 to 8. Answers true once it is up; raises ArgumentError for a setting it cannot take
      #: (String, ?String?, ?channel: Integer, ?max_connections: Integer) -> bool
      def self.start(ssid, password = nil, channel: 1, max_connections: 4)
        WiFi.init unless WiFi.initialized?
        pw = password.nil? ? "" : password
        if ssid.empty? || ssid.bytesize > 32
          raise ArgumentError, "Wi-Fi access point: the SSID must be 1 to 32 bytes"
        end
        if !pw.empty? && (pw.bytesize < 8 || pw.bytesize > 63)
          raise ArgumentError, "Wi-Fi access point: the password must be 8 to 63 characters, or nil"
        end
        raise ArgumentError, "Wi-Fi access point: channel 1 to 13" if channel < 1 || channel > 13
        if max_connections < 1 || max_connections > 8
          raise ArgumentError, "Wi-Fi access point: max_connections 1 to 8"
        end

        err = PicoNetwork.rpspinel_wifi_start_ap(ssid, pw, channel, max_connections)
        return true if err == 0
        raise IOError, "Wi-Fi access point #{ssid}: #{PicoNetwork.rpspinel_err_name(err)}"
      end

      #: () -> bool
      def self.stop
        PicoNetwork.rpspinel_wifi_stop_ap == 0
      end

      #: () -> bool
      def self.started?
        PicoNetwork.rpspinel_wifi_ap_on != 0
      end

      # how many stations have joined it
      #: () -> Integer
      def self.station_count
        PicoNetwork.rpspinel_wifi_ap_stations
      end

      #: () -> String?
      def self.ipv4_address = PicoNetwork.address(PicoNetwork::WIFI_AP, 0)
      #: () -> String?
      def self.ipv4_netmask = PicoNetwork.address(PicoNetwork::WIFI_AP, 1)
    end
  end
end
