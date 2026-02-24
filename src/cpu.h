#ifndef CPU_H
#define CPU_H

#define MAX_CORES 16

typedef struct {
    int    num_cores;
    double usage[MAX_CORES]; /* per-core usage % */
    double total_usage;      /* overall average   */
} CpuStats;

int cpu_update(CpuStats *stats);

#endif /* CPU_H */
