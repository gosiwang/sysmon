#define _GNU_SOURCE
#include "ui.h"

#include <ncurses.h>
#include <string.h>
#include <stdio.h>
#include <time.h>

/* ── Color pair IDs ── */
#define CP_LOW      1   /* green  - low usage      */
#define CP_MED      2   /* yellow - medium usage   */
#define CP_HIGH     3   /* red    - high usage     */
#define CP_HEADER   4   /* cyan   - section labels */
#define CP_TITLE    5   /* black on cyan - topbar  */
#define CP_STATUSBAR 6  /* black on white - botbar */

#define BAR_W 22        /* characters wide for usage bars */

int ui_init(void) {
    initscr();
    cbreak();
    noecho();
    keypad(stdscr, TRUE);
    curs_set(0);
    timeout(1000);          /* 1-second non-blocking getch */

    if (!has_colors()) { endwin(); return -1; }
    start_color();
    use_default_colors();

    init_pair(CP_LOW,       COLOR_GREEN,  -1);
    init_pair(CP_MED,       COLOR_YELLOW, -1);
    init_pair(CP_HIGH,      COLOR_RED,    -1);
    init_pair(CP_HEADER,    COLOR_CYAN,   -1);
    init_pair(CP_TITLE,     COLOR_BLACK,  COLOR_CYAN);
    init_pair(CP_STATUSBAR, COLOR_BLACK,  COLOR_WHITE);
    return 0;
}

void ui_cleanup(void) { endwin(); }

/* ── Helpers ── */

static int color_for(double pct) {
    if (pct >= 80.0) return CP_HIGH;
    if (pct >= 50.0) return CP_MED;
    return CP_LOW;
}

/* Draw a [####....] bar of width BAR_W at (y, x), returns next x position */
static int draw_bar(int y, int x, double pct) {
    int filled = (int)(pct / 100.0 * BAR_W);
    if (filled < 0)    filled = 0;
    if (filled > BAR_W) filled = BAR_W;

    mvaddch(y, x++, '[');
    int cp = color_for(pct);
    attron(COLOR_PAIR(cp) | A_BOLD);
    for (int i = 0; i < filled;       i++) mvaddch(y, x + i, '|');
    attroff(COLOR_PAIR(cp) | A_BOLD);
    for (int i = filled; i < BAR_W; i++) mvaddch(y, x + i, '.');
    x += BAR_W;
    mvaddch(y, x++, ']');
    return x;
}

/* Format KB into human-readable string */
static void fmtkb(char *buf, size_t n, double kb) {
    if      (kb >= 1024.0 * 1024.0) snprintf(buf, n, "%.1fG", kb / 1024.0 / 1024.0);
    else if (kb >= 1024.0)           snprintf(buf, n, "%.1fM", kb / 1024.0);
    else                             snprintf(buf, n, "%.0fK", kb);
}

/* ── Main draw function ── */

void ui_draw(const CpuStats *cpu, const MemStats *mem,
             const ProcList *procs, const NetStats *net,
             const UIState *state) {
    int rows, cols;
    getmaxyx(stdscr, rows, cols);
    erase();

    int y = 0;

    /* ══ Title bar ══════════════════════════════════════════ */
    attron(COLOR_PAIR(CP_TITLE) | A_BOLD);
    mvhline(y, 0, ' ', cols);
    mvprintw(y, 2, "  sysmon v1.0  ");
    /* show current time on right */
    time_t t = time(NULL);
    struct tm *tm = localtime(&t);
    char tbuf[32];
    strftime(tbuf, sizeof(tbuf), "%Y-%m-%d %H:%M:%S", tm);
    mvprintw(y, cols - (int)strlen(tbuf) - 1, "%s", tbuf);
    attroff(COLOR_PAIR(CP_TITLE) | A_BOLD);
    y++;

    /* ══ CPU ═════════════════════════════════════════════════ */
    attron(COLOR_PAIR(CP_HEADER) | A_BOLD);
    mvprintw(y, 0, " CPU");
    attroff(COLOR_PAIR(CP_HEADER) | A_BOLD);

    /* Total */
    mvprintw(y, 6, "Total ");
    int nx = draw_bar(y, 12, cpu->total_usage);
    attron(COLOR_PAIR(color_for(cpu->total_usage)) | A_BOLD);
    mvprintw(y, nx + 1, "%5.1f%%", cpu->total_usage);
    attroff(COLOR_PAIR(color_for(cpu->total_usage)) | A_BOLD);
    y++;

    /* Per-core (two columns if wide enough) */
    int cols2 = (cols >= 90) ? 2 : 1;
    for (int i = 0; i < cpu->num_cores; i++) {
        int cx = (i % cols2) * (cols / cols2);
        int cy = y + (i / cols2);
        if (cy >= rows - 2) break;
        mvprintw(cy, cx,     " Core%-2d", i);
        int ex = draw_bar(cy, cx + 8, cpu->usage[i]);
        int cp = color_for(cpu->usage[i]);
        attron(COLOR_PAIR(cp) | A_BOLD);
        mvprintw(cy, ex + 1, "%5.1f%%", cpu->usage[i]);
        attroff(COLOR_PAIR(cp) | A_BOLD);
    }
    y += (cpu->num_cores + cols2 - 1) / cols2;

    /* ══ Memory ══════════════════════════════════════════════ */
    mvhline(y, 0, ACS_HLINE, cols); y++;
    attron(COLOR_PAIR(CP_HEADER) | A_BOLD);
    mvprintw(y, 0, " MEM");
    attroff(COLOR_PAIR(CP_HEADER) | A_BOLD);

    char u[12], tot[12];
    fmtkb(u,   sizeof(u),   (double)mem->used_kb);
    fmtkb(tot, sizeof(tot), (double)mem->total_kb);
    mvprintw(y, 6, "RAM   ");
    int ex = draw_bar(y, 12, mem->used_pct);
    mvprintw(y, ex + 1, "%s / %s (%4.1f%%)", u, tot, mem->used_pct);
    y++;

    if (mem->swap_total_kb > 0) {
        char su[12], stot[12];
        fmtkb(su,   sizeof(su),   (double)mem->swap_used_kb);
        fmtkb(stot, sizeof(stot), (double)mem->swap_total_kb);
        mvprintw(y, 6, "SWAP  ");
        ex = draw_bar(y, 12, mem->swap_used_pct);
        mvprintw(y, ex + 1, "%s / %s", su, stot);
        y++;
    }

    /* ══ Network ═════════════════════════════════════════════ */
    mvhline(y, 0, ACS_HLINE, cols); y++;
    attron(COLOR_PAIR(CP_HEADER) | A_BOLD);
    mvprintw(y, 0, " NET");
    attroff(COLOR_PAIR(CP_HEADER) | A_BOLD);

    if (net->count == 0) {
        mvprintw(y, 6, "No interfaces detected");
    } else {
        int ox = 6;
        for (int i = 0; i < net->count && ox < cols - 30; i++) {
            char rx[12], tx[12];
            fmtkb(rx, sizeof(rx), net->ifaces[i].rx_kbps);
            fmtkb(tx, sizeof(tx), net->ifaces[i].tx_kbps);
            mvprintw(y, ox, "[%s] ↓%s/s ↑%s/s",
                     net->ifaces[i].name, rx, tx);
            ox += 32;
        }
    }
    y++;

    /* ══ Process list ════════════════════════════════════════ */
    mvhline(y, 0, ACS_HLINE, cols); y++;

    /* Column header */
    attron(COLOR_PAIR(CP_HEADER) | A_BOLD);
    mvprintw(y, 0, " %-8s %-22s %6s %6s  %s",
             "PID", "NAME", "CPU%", "MEM%", "STATE");
    attroff(COLOR_PAIR(CP_HEADER) | A_BOLD);
    y++;

    int available = rows - y - 1;
    int start     = state->scroll_offset;

    for (int i = start; i < procs->count && (i - start) < available; i++) {
        const ProcEntry *e = &procs->entries[i];

        const char *st;
        switch (e->state) {
            case 'R': st = "Running";  break;
            case 'S': st = "Sleeping"; break;
            case 'D': st = "I/O Wait"; break;
            case 'Z': st = "Zombie";   break;
            case 'T': st = "Stopped";  break;
            default:  st = "Unknown";  break;
        }

        if (e->cpu_pct >= 5.0) attron(COLOR_PAIR(CP_HIGH) | A_BOLD);
        mvprintw(y, 0, " %-8d %-22.21s %6.1f %6.1f  %s",
                 e->pid, e->name, e->cpu_pct, e->mem_pct, st);
        if (e->cpu_pct >= 5.0) attroff(COLOR_PAIR(CP_HIGH) | A_BOLD);
        y++;
    }

    /* ══ Status bar ══════════════════════════════════════════ */
    const char *sort_label = (state->sort_by == SORT_CPU) ? "CPU" :
                             (state->sort_by == SORT_MEM) ? "MEM" : "PID";
    attron(COLOR_PAIR(CP_STATUSBAR));
    mvhline(rows - 1, 0, ' ', cols);
    mvprintw(rows - 1, 0,
             " [q]Quit [↑↓]Scroll [c]CPU [m]MEM [p]PID  "
             "Sort:%-3s  Procs:%d",
             sort_label, procs->count);
    attroff(COLOR_PAIR(CP_STATUSBAR));

    refresh();
}

/* ── Key handling ── */

int ui_handle_key(int key, UIState *state, int max_scroll) {
    switch (key) {
        case 'q': case 'Q': return 0;
        case KEY_UP:
            if (state->scroll_offset > 0) state->scroll_offset--;
            break;
        case KEY_DOWN:
            if (state->scroll_offset < max_scroll) state->scroll_offset++;
            break;
        case 'c': case 'C':
            state->sort_by = SORT_CPU; state->scroll_offset = 0; break;
        case 'm': case 'M':
            state->sort_by = SORT_MEM; state->scroll_offset = 0; break;
        case 'p': case 'P':
            state->sort_by = SORT_PID; state->scroll_offset = 0; break;
    }
    return 1; /* continue */
}
