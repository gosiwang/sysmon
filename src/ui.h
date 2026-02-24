#ifndef UI_H
#define UI_H

#include "cpu.h"
#include "mem.h"
#include "proc.h"
#include "net.h"

typedef struct {
    int    scroll_offset;
    SortBy sort_by;
} UIState;

int  ui_init(void);
void ui_draw(const CpuStats *cpu, const MemStats *mem,
             const ProcList *procs, const NetStats *net,
             const UIState *state);
void ui_cleanup(void);
int  ui_handle_key(int key, UIState *state, int max_scroll);

#endif /* UI_H */
