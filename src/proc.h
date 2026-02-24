#ifndef PROC_H
#define PROC_H

#include <sys/types.h>

#define MAX_PROCS     256
#define PROC_NAME_LEN 24

typedef enum {
    SORT_CPU,
    SORT_MEM,
    SORT_PID
} SortBy;

typedef struct {
    pid_t  pid;
    char   name[PROC_NAME_LEN];
    char   state;
    double cpu_pct;
    double mem_pct;
    long   rss_kb;
} ProcEntry;

typedef struct {
    ProcEntry entries[MAX_PROCS];
    int       count;
} ProcList;

int  proc_update(ProcList *list, unsigned long mem_total_kb);
void proc_sort(ProcList *list, SortBy by);

#endif /* PROC_H */
