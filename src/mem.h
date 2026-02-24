#ifndef MEM_H
#define MEM_H

typedef struct {
    unsigned long total_kb;
    unsigned long free_kb;
    unsigned long available_kb;
    unsigned long used_kb;
    unsigned long buffers_kb;
    unsigned long cached_kb;
    unsigned long swap_total_kb;
    unsigned long swap_free_kb;
    unsigned long swap_used_kb;
    double        used_pct;
    double        swap_used_pct;
} MemStats;

int mem_update(MemStats *stats);

#endif /* MEM_H */
