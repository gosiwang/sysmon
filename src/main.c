#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <ncurses.h>

#include "cpu.h"
#include "mem.h"
#include "proc.h"
#include "net.h"
#include "ui.h"

static volatile int g_running = 1;

static void sig_handler(int sig) {
    (void)sig;
    g_running = 0;
}

int main(void) {
    signal(SIGINT,  sig_handler);
    signal(SIGTERM, sig_handler);

    if (ui_init() != 0) {
        fprintf(stderr, "Error: terminal does not support colors\n");
        return 1;
    }

    CpuStats  cpu   = {0};
    MemStats  mem   = {0};
    ProcList  procs = {0};
    NetStats  net   = {0};
    UIState   ui    = { .scroll_offset = 0, .sort_by = SORT_CPU };

    /* First pass — prime the CPU and net delta accumulators */
    cpu_update(&cpu);
    mem_update(&mem);
    net_update(&net);
    proc_update(&procs, mem.total_kb);

    while (g_running) {
        /* Collect fresh data */
        cpu_update(&cpu);
        mem_update(&mem);
        net_update(&net);
        proc_update(&procs, mem.total_kb);
        proc_sort(&procs, ui.sort_by);

        /* Render */
        ui_draw(&cpu, &mem, &procs, &net, &ui);

        /* Wait up to 1 s for a keypress (timeout set in ui_init) */
        int key = getch();
        if (key == ERR) continue; /* timeout — just refresh */

        int max_scroll = procs.count > 0 ? procs.count - 1 : 0;
        if (!ui_handle_key(key, &ui, max_scroll)) break;
    }

    ui_cleanup();
    return 0;
}
