#include "kernel.h"

char term_lines[16][52];
int term_line_count = 0;
char input_buf[48];
int input_len = 0;

#define MAX_HISTORY 10
char cmd_history[MAX_HISTORY][48];
int cmd_history_count = 0;

void term_print(const char* msg) {
    if (term_line_count >= 15) {
        for (int i = 0; i < 14; i++) str_copy(term_lines[i], term_lines[i+1]);
        term_line_count = 14;
    }
    str_copy(term_lines[term_line_count++], msg);
}

void add_history(const char* cmd) {
    if (!cmd || cmd[0] == 0) return;
    if (cmd_history_count < MAX_HISTORY) {
        str_copy(cmd_history[cmd_history_count++], cmd);
        return;
    }
    for (int i = 0; i < MAX_HISTORY - 1; i++) str_copy(cmd_history[i], cmd_history[i + 1]);
    str_copy(cmd_history[MAX_HISTORY - 1], cmd);
}

void show_history() {
    if (cmd_history_count == 0) {
        term_print("COMMAND HISTORY IS EMPTY.");
        return;
    }
    term_print("--- RECENT COMMANDS ---");
    for (int i = 0; i < cmd_history_count; i++) term_print(cmd_history[i]);
}

void run_lavander_command(const char* cmd) {
    if (str_eq(cmd, "HELP")) {
        term_print("COMMANDS: SYSTEM, KTOP, FREE, MAN, HIST");
        term_print("TOOLS: CALC, NOTES, PSFEP, CLS, HERBA");
        term_print("GAMES: PAKE, SNAKE, TETRIS, BBTBS");
        term_print("OTHER: ECHO, DATE, TIME, INFO, CLEAR, EXIT");
    }
    else if (str_eq(cmd, "CLEAR")) { term_line_count = 0; }
    else if (str_eq(cmd, "SYSTEM")) {
        term_print("LAVANDER KERNEL V1.0 - SANDBOX ACTIVE");
        term_print("OS: PANDA OS | ARCH: X86 32-BIT");
        term_print("SHELL: LAVANDER SHELL | STATUS: RUNNING");
    }
    else if (str_eq(cmd, "MAN")) {
        term_print("=== LAVANDER KERNEL TUTORIAL ===");
        term_print("1. TYPE COMMANDS IN UPPERCASE.");
        term_print("2. 'HIST' SHOWS YOUR RECENT COMMANDS.");
        term_print("3. 'CALC' & 'PSFEP' START TOOLS.");
    }
    else if (str_eq(cmd, "HIST")) { show_history(); }
    else if (str_eq(cmd, "KTOP")) {
        term_print("LAVANDER MONITOR (FASTFETCH MODE)");
        term_print("CPU: X86 PROTECTED MODE | GUI: VESA FB");
    }
    else if (str_eq(cmd, "FREE")) {
        term_print("MEMORY: PANDA OS 32-BIT RAM OK");
        term_print("FRAMEBUFFER: MAPPED & ACTIVE");
    }
    else if (str_eq(cmd, "DATE")) { term_print("DATE: 03-12-2026"); }
    else if (str_eq(cmd, "TIME")) { term_print("TIME: SYSTEM CLOCK ACTIVE"); }
    else if (str_eq(cmd, "CALC")) { start_calc_term(); }
    else if (str_eq(cmd, "PSFEP")) { start_psfep_term(); }
    else if (str_eq(cmd, "PAKE") || str_eq(cmd, "SNAKE")) { start_snake_game(); }
    else if (cmd[0] == 'E' && cmd[1] == 'C' && cmd[2] == 'H' && cmd[3] == 'O' && cmd[4] == ' ') {
        term_print(cmd + 5);
    }
    else if (str_eq(cmd, "INFO")) {
        term_print("PROJECT: LAVANDER KERNEL - PANDA OS");
        term_print("DEVELOPER: DRAGOMIR PAVLOVIC");
    }
    else if (str_eq(cmd, "EXIT") || str_eq(cmd, "LEAVE")) {
        term_line_count = 0;
        game_snake_active = 0;
        app_calc_term_active = 0;
        app_psfep_term_active = 0;
        win_terminal_open = 0;
    }
    else if (cmd[0] != 0) {
        term_print("INVALID COMMAND. TYPE 'HELP'.");
    }
}

void open_lavander_terminal() {
    win_terminal_open = 1;
    game_snake_active = 0;
    app_calc_term_active = 0;
    app_psfep_term_active = 0;
    term_line_count = 0;
    term_print("LAVANDER TERMINAL - PANDA OS");
    run_lavander_command("SYSTEM");
    term_print("TYPE HELP FOR ASSISTANCE:");
}

void handle_terminal_key(char c) {
    if (game_snake_active) {
        handle_snake_key(c);
        return;
    }
    if (app_calc_term_active) {
        handle_calc_term_key(c);
        return;
    }
    if (app_psfep_term_active) {
        handle_psfep_term_key(c);
        return;
    }

    if (c == '\n') {
        input_buf[input_len] = 0;
        term_print(input_buf);
        add_history(input_buf);
        run_lavander_command(input_buf);
        input_len = 0;
        input_buf[0] = 0;
    } else if (c == '\b' && input_len > 0) {
        input_buf[--input_len] = 0;
    } else if (c >= ' ' && input_len < 38) {
        input_buf[input_len++] = c;
        input_buf[input_len] = 0;
    }
}

void render_terminal_window() {
    if (!win_terminal_open) return;

    draw_3d_box(40, 250, 480, 290, COL_WIN_BG);
    draw_rect(43, 253, 474, 20, 0x004B0082);
    draw_text(50, 259, "LAVANDER TERMINAL", 0x00FFFFFF);
    draw_3d_box(500, 255, 16, 16, 0x00C85050);
    draw_text(504, 259, "X", 0x00FFFFFF);
    draw_rect(46, 276, 468, 258, COL_LAV_BG);

    if (game_snake_active) {
        render_snake_game();
    } else if (app_psfep_term_active) {
        render_psfep_term();
    } else {
        for (int i = 0; i < term_line_count; i++) {
            draw_text(54, 285 + i * 14, term_lines[i], COL_LAV_PURP);
        }
        draw_text(54, 512, app_calc_term_active ? "CALC >" : "[CORE 16] >", COL_LAV_PURP);
        draw_text(162, 512, input_buf, COL_LAV_PURP);
        draw_rect(162 + input_len * 9, 519, 8, 2, COL_LAV_PURP);
    }
}

