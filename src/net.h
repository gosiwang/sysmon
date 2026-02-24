#ifndef NET_H
#define NET_H

#define MAX_IFACES    8
#define IFACE_NAME_LEN 16

typedef struct {
    char               name[IFACE_NAME_LEN];
    double             rx_kbps;
    double             tx_kbps;
    unsigned long long rx_bytes_prev;
    unsigned long long tx_bytes_prev;
} NetIface;

typedef struct {
    NetIface ifaces[MAX_IFACES];
    int      count;
} NetStats;

int net_update(NetStats *stats);

#endif /* NET_H */
