#define _GNU_SOURCE
#include "cpu.h"

#include <stdio.h>
#include <string.h>

/* Raw counters from /proc/stat */
typedef struct {
    unsigned long long user, nice, system, idle, iowait, irq, softirq, steal;
} CpuRaw;

static CpuRaw g_prev[MAX_CORES + 1]; /* [0]=total, [1..]=per-core */
static int    g_initialized = 0;

static unsigned long long raw_total(const CpuRaw *r) {
    return r->user + r->nice + r->system + r->idle
         + r->iowait + r->irq + r->softirq + r->steal;
}

static unsigned long long raw_work(const CpuRaw *r) {
    /* Everything except idle and iowait */
    return r->user + r->nice + r->system + r->irq + r->softirq + r->steal;
}

static int parse_cpu_line(const char *line, CpuRaw *out) {
    return sscanf(line, "%*s %llu %llu %llu %llu %llu %llu %llu %llu",
                  &out->user, &out->nice, &out->system, &out->idle,
                  &out->iowait, &out->irq, &out->softirq, &out->steal) == 8;
}

int cpu_update(CpuStats *stats) {
    FILE *f = fopen("/proc/stat", "r");
    if (!f) return -1;

    char   line[256];
    CpuRaw curr[MAX_CORES + 1];
    int    ncores = 0;

    memset(curr, 0, sizeof(curr));

    while (fgets(line, sizeof(line), f)) {
        if (strncmp(line, "cpu", 3) != 0) break;   /* done with cpu lines */
        if (line[3] == ' ') {
            parse_cpu_line(line, &curr[0]);          /* aggregate */
        } else if (ncores < MAX_CORES) {
            parse_cpu_line(line, &curr[ncores + 1]); /* per-core  */
            ncores++;
        }
    }
    fclose(f);

    stats->num_cores = ncores;

    if (g_initialized) {
        /* Aggregate */
        unsigned long long dt = raw_total(&curr[0]) - raw_total(&g_prev[0]);
        unsigned long long dw = raw_work(&curr[0])  - raw_work(&g_prev[0]);
        stats->total_usage = dt > 0 ? (double)dw / dt * 100.0 : 0.0;

        /* Per-core */
        for (int i = 0; i < ncores; i++) {
            dt = raw_total(&curr[i+1]) - raw_total(&g_prev[i+1]);
            dw = raw_work(&curr[i+1])  - raw_work(&g_prev[i+1]);
            stats->usage[i] = dt > 0 ? (double)dw / dt * 100.0 : 0.0;
        }
    } else {
        memset(stats->usage, 0, sizeof(stats->usage));
        stats->total_usage = 0.0;
        g_initialized = 1;
    }

    memcpy(g_prev, curr, sizeof(g_prev));
    return 0;
}
