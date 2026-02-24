#define _GNU_SOURCE
#include "mem.h"

#include <stdio.h>
#include <string.h>

int mem_update(MemStats *stats) {
    FILE *f = fopen("/proc/meminfo", "r");
    if (!f) return -1;

    char          line[256];
    unsigned long val;

    memset(stats, 0, sizeof(*stats));

    while (fgets(line, sizeof(line), f)) {
        if      (sscanf(line, "MemTotal: %lu kB",     &val) == 1) stats->total_kb      = val;
        else if (sscanf(line, "MemFree: %lu kB",      &val) == 1) stats->free_kb        = val;
        else if (sscanf(line, "MemAvailable: %lu kB", &val) == 1) stats->available_kb   = val;
        else if (sscanf(line, "Buffers: %lu kB",      &val) == 1) stats->buffers_kb     = val;
        else if (sscanf(line, "Cached: %lu kB",       &val) == 1) stats->cached_kb      = val;
        else if (sscanf(line, "SwapTotal: %lu kB",    &val) == 1) stats->swap_total_kb  = val;
        else if (sscanf(line, "SwapFree: %lu kB",     &val) == 1) stats->swap_free_kb   = val;
    }
    fclose(f);

    stats->used_kb       = stats->total_kb - stats->available_kb;
    stats->swap_used_kb  = stats->swap_total_kb - stats->swap_free_kb;
    stats->used_pct      = stats->total_kb > 0
        ? (double)stats->used_kb / stats->total_kb * 100.0 : 0.0;
    stats->swap_used_pct = stats->swap_total_kb > 0
        ? (double)stats->swap_used_kb / stats->swap_total_kb * 100.0 : 0.0;

    return 0;
}
