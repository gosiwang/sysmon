#define _GNU_SOURCE
#include "net.h"

#include <stdio.h>
#include <string.h>
#include <time.h>

static struct timespec g_prev_time  = {0};
static int             g_initialized = 0;

int net_update(NetStats *stats) {
    FILE *f = fopen("/proc/net/dev", "r");
    if (!f) return -1;

    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);

    double elapsed = (now.tv_sec  - g_prev_time.tv_sec)
                   + (now.tv_nsec - g_prev_time.tv_nsec) * 1e-9;
    if (elapsed < 0.05) elapsed = 1.0;

    char line[256];
    fgets(line, sizeof(line), f); /* header row 1 */
    fgets(line, sizeof(line), f); /* header row 2 */

    while (fgets(line, sizeof(line), f)) {
        char               iface[IFACE_NAME_LEN];
        unsigned long long rx, tx;

        /* Format: " name: rx_bytes ... tx_bytes ..." */
        if (sscanf(line, " %15[^:]: %llu %*u %*u %*u %*u %*u %*u %*u %llu",
                   iface, &rx, &tx) != 3) continue;

        if (strcmp(iface, "lo") == 0) continue; /* skip loopback */

        /* Find existing or create new entry */
        NetIface *entry = NULL;
        for (int i = 0; i < stats->count; i++) {
            if (strcmp(stats->ifaces[i].name, iface) == 0) {
                entry = &stats->ifaces[i];
                break;
            }
        }
        if (!entry && stats->count < MAX_IFACES) {
            entry = &stats->ifaces[stats->count++];
            strncpy(entry->name, iface, IFACE_NAME_LEN - 1);
            entry->name[IFACE_NAME_LEN - 1] = '\0';
            entry->rx_bytes_prev = rx;
            entry->tx_bytes_prev = tx;
            entry->rx_kbps = 0.0;
            entry->tx_kbps = 0.0;
            continue; /* skip rate calc on first sighting */
        }

        if (entry && g_initialized) {
            entry->rx_kbps = (double)(rx - entry->rx_bytes_prev) / elapsed / 1024.0;
            entry->tx_kbps = (double)(tx - entry->tx_bytes_prev) / elapsed / 1024.0;
            if (entry->rx_kbps < 0) entry->rx_kbps = 0;
            if (entry->tx_kbps < 0) entry->tx_kbps = 0;
        }
        if (entry) {
            entry->rx_bytes_prev = rx;
            entry->tx_bytes_prev = tx;
        }
    }
    fclose(f);

    g_initialized = 1;
    g_prev_time   = now;
    return 0;
}
