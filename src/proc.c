#define _GNU_SOURCE
#include "proc.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <unistd.h>
#include <ctype.h>
#include <time.h>

/* ── State for per-process CPU tracking ── */
typedef struct {
    pid_t         pid;
    unsigned long utime;
    unsigned long stime;
} ProcPrev;

static ProcPrev        g_prev[MAX_PROCS];
static int             g_prev_count   = 0;
static long            g_clock_ticks  = 0;
static struct timespec g_prev_time    = {0};
static int             g_time_inited  = 0;

/* ── Helpers ── */

static double get_elapsed(void) {
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    double s = (now.tv_sec  - g_prev_time.tv_sec)
             + (now.tv_nsec - g_prev_time.tv_nsec) * 1e-9;
    clock_gettime(CLOCK_MONOTONIC, &g_prev_time); /* update for next call */
    return (s > 0.05) ? s : 1.0;
}

static int find_prev(pid_t pid, unsigned long *u_out, unsigned long *s_out) {
    for (int i = 0; i < g_prev_count; i++) {
        if (g_prev[i].pid == pid) {
            *u_out = g_prev[i].utime;
            *s_out = g_prev[i].stime;
            return 1;
        }
    }
    return 0;
}

/* ── Public API ── */

int proc_update(ProcList *list, unsigned long mem_total_kb) {
    if (g_clock_ticks == 0)
        g_clock_ticks = sysconf(_SC_CLK_TCK) > 0 ? sysconf(_SC_CLK_TCK) : 100;

    double elapsed;
    if (!g_time_inited) {
        clock_gettime(CLOCK_MONOTONIC, &g_prev_time);
        g_time_inited = 1;
        elapsed = 1.0;
    } else {
        elapsed = get_elapsed();
    }

    DIR *dir = opendir("/proc");
    if (!dir) return -1;

    list->count = 0;

    /* Temp store for new prev values */
    ProcPrev new_prev[MAX_PROCS];
    int      new_count = 0;

    struct dirent *ent;
    while ((ent = readdir(dir)) != NULL && list->count < MAX_PROCS) {
        if (!isdigit((unsigned char)ent->d_name[0])) continue;
        pid_t pid = (pid_t)atoi(ent->d_name);

        char path[64];
        snprintf(path, sizeof(path), "/proc/%d/stat", pid);

        FILE *f = fopen(path, "r");
        if (!f) continue;

        char buf[512];
        if (!fgets(buf, sizeof(buf), f)) { fclose(f); continue; }
        fclose(f);

        /* Parse name (between first '(' and last ')') */
        char *ns = strchr(buf, '(');
        char *ne = strrchr(buf, ')');
        if (!ns || !ne || ne <= ns) continue;

        ProcEntry *e = &list->entries[list->count];
        size_t nl = (size_t)(ne - ns - 1);
        if (nl >= PROC_NAME_LEN) nl = PROC_NAME_LEN - 1;
        memset(e, 0, sizeof(*e));
        memcpy(e->name, ns + 1, nl);
        e->name[nl] = '\0';
        e->pid      = pid;

        /* Parse fields after ')' */
        char   state;
        unsigned long utime = 0, stime = 0, vsize = 0;
        long   rss = 0;
        int n = sscanf(ne + 2,
                       "%c "        /* state      */
                       "%*d "       /* ppid       */
                       "%*d "       /* pgrp       */
                       "%*d "       /* session    */
                       "%*d "       /* tty_nr     */
                       "%*d "       /* tpgid      */
                       "%*u "       /* flags      */
                       "%*lu "      /* minflt     */
                       "%*lu "      /* cminflt    */
                       "%*lu "      /* majflt     */
                       "%*lu "      /* cmajflt    */
                       "%lu "       /* utime      */
                       "%lu "       /* stime      */
                       "%*ld "      /* cutime     */
                       "%*ld "      /* cstime     */
                       "%*ld "      /* priority   */
                       "%*ld "      /* nice       */
                       "%*ld "      /* num_threads*/
                       "%*ld "      /* itrealvalue*/
                       "%*llu "     /* starttime  */
                       "%lu "       /* vsize      */
                       "%ld",       /* rss        */
                       &state, &utime, &stime, &vsize, &rss);
        if (n < 5) continue;

        e->state  = state;
        e->rss_kb = rss * (long)(sysconf(_SC_PAGESIZE) / 1024);
        e->mem_pct = mem_total_kb > 0
            ? (double)e->rss_kb / mem_total_kb * 100.0 : 0.0;

        /* CPU % */
        unsigned long prev_u = 0, prev_s = 0;
        if (find_prev(pid, &prev_u, &prev_s)) {
            unsigned long delta = (utime + stime) - (prev_u + prev_s);
            e->cpu_pct = (double)delta / g_clock_ticks / elapsed * 100.0;
            if (e->cpu_pct > 100.0) e->cpu_pct = 100.0;
        }

        /* Remember for next update */
        if (new_count < MAX_PROCS) {
            new_prev[new_count].pid   = pid;
            new_prev[new_count].utime = utime;
            new_prev[new_count].stime = stime;
            new_count++;
        }

        list->count++;
    }
    closedir(dir);

    memcpy(g_prev, new_prev, new_count * sizeof(ProcPrev));
    g_prev_count = new_count;
    return 0;
}

/* ── Sort helpers ── */

static int cmp_cpu(const void *a, const void *b) {
    double diff = ((const ProcEntry *)b)->cpu_pct - ((const ProcEntry *)a)->cpu_pct;
    return (diff > 0) - (diff < 0);
}
static int cmp_mem(const void *a, const void *b) {
    double diff = ((const ProcEntry *)b)->mem_pct - ((const ProcEntry *)a)->mem_pct;
    return (diff > 0) - (diff < 0);
}
static int cmp_pid(const void *a, const void *b) {
    return ((const ProcEntry *)a)->pid - ((const ProcEntry *)b)->pid;
}

void proc_sort(ProcList *list, SortBy by) {
    switch (by) {
        case SORT_CPU: qsort(list->entries, list->count, sizeof(ProcEntry), cmp_cpu); break;
        case SORT_MEM: qsort(list->entries, list->count, sizeof(ProcEntry), cmp_mem); break;
        case SORT_PID: qsort(list->entries, list->count, sizeof(ProcEntry), cmp_pid); break;
    }
}
