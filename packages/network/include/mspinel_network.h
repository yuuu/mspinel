/* The contract of the network package. network.rb binds the first part,
   which network.c has for every port, and some of the second, which each
   port (ports/<sdk>/network.c) implements. A call that fails answers below 0
   and leaves its reason, for a message, in mspinel_reason()
   (mspinel_err.h). Once an interface has an address the C library's sockets
   go over it; they need nothing from here. */
#ifndef MSPINEL_NETWORK_H
#define MSPINEL_NETWORK_H

/* the interfaces */
#define MSPINEL_NET_WIFI     0
#define MSPINEL_NET_WIFI_AP  1
#define MSPINEL_NET_ETHERNET 2

/* the figures of an address */
#define MSPINEL_NET_ADDRESS 0
#define MSPINEL_NET_NETMASK 1
#define MSPINEL_NET_GATEWAY 2

/* a network's security */
#define MSPINEL_WIFI_OPEN     0
#define MSPINEL_WIFI_WPA      1
#define MSPINEL_WIFI_WPA2     2
#define MSPINEL_WIFI_WPA_WPA2 3
#define MSPINEL_WIFI_WPA3     4

/* what a connect answers besides 0, an address: the network turned us down
   (a wrong password, say), or the time ran out */
#define MSPINEL_NET_REFUSED   1
#define MSPINEL_NET_TIMED_OUT 2

/* ---- network.c ---- */

/* Starts Wi-Fi, once for every program. country: the two letters of the
   country whose channels are allowed, or NULL for the driver's default. */
int mspinel_wifi_init(const char *country);
int mspinel_wifi_initialized(void);

/* Joins ssid and waits for DHCP's address. A network not heard, or lost
   while joining, is tried again until the time runs out. Without a password
   the network is an open one, whatever auth says. */
int mspinel_wifi_connect(const char *ssid, const char *password, int auth, int timeout_ms);

/* PicoRuby's link states: 0 down, 2 joined without an address, 3 up, 5 no
   Wi-Fi */
int mspinel_wifi_link_status(void);

/* Starts the wired interface and waits for DHCP's address. */
int mspinel_eth_connect(int timeout_ms);

/* a figure of the interface's address as text, "" while it has none */
const char *mspinel_net_ipv4(int interface, int figure);

/* ---- each port ---- */

/* Has the interface an address? */
int mspinel_net_up(int interface);
/* a figure of the address of an interface that is up */
void mspinel_net_address(int interface, int figure, unsigned char address[4]);
/* Did the address come from DHCP? 0 while there is none. */
int mspinel_net_dhcp_supplied(int interface);

int mspinel_wifi_port_init(const char *country);

/* Turns the station on if it is not, leaves the network it is in, and
   starts joining ssid (1 to 32 bytes; password 64 at most, "" for none);
   mspinel_wifi_station tells how it goes. */
int mspinel_wifi_join(const char *ssid, const char *password, int auth);

#define MSPINEL_STATION_DOWN    0 /* off, or not joined so far */
#define MSPINEL_STATION_JOINED  1 /* without an address yet */
#define MSPINEL_STATION_UP      2
#define MSPINEL_STATION_LOST    3 /* not found, or lost: join it again */
#define MSPINEL_STATION_REFUSED 4 /* another try will not change it */
int mspinel_wifi_station(void);

/* Gives up joining; the station stays on. */
void mspinel_wifi_leave(void);

/* Leaves the network and turns the station off; the access point, if on,
   stays up. 0 also when it was off. */
int mspinel_wifi_disconnect(void);

/* Starts the access point at 192.168.4.1, afresh when one is up, and its
   DHCP server for max_connections stations, up to mspinel_wifi_ap_max.
   password "" makes it open, 8 to 63 characters WPA2. channel 1 to 13; one
   radio serves both, so the network the station is in decides it. */
int mspinel_wifi_start_ap(const char *ssid, const char *password, int channel, int max_connections);
int mspinel_wifi_ap_max(void);
/* The station, if on, stays joined. */
int mspinel_wifi_stop_ap(void);
int mspinel_wifi_ap_on(void);
/* how many stations have joined it */
int mspinel_wifi_ap_stations(void);

/* Starts the wired interface; any call after the first that succeeds does
   nothing. */
int mspinel_eth_start(void);

#endif
