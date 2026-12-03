/* This .c file is 'THE' file that runs kernel */

#include <stdint.h>

typedef struct {
    uint32_t flags, mem_lower, mem_upper, boot_device, cmdline, mods_count, mods_addr;
    uint32_t syms[4], mmap_length, mmap_addr, drives_length, drives_addr, config_table;
    uint32_t boot_loader_name, apm_table, vbe_control_info, vbe_mode_info;
    uint16_t vbe_mode, vbe_interface_seg, vbe_interface_off, vbe_interface_len;
    uint64_t framebuffer_addr;
    uint32_t framebuffer_pitch, framebuffer_width, framebuffer_height;
    uint8_t  framebuffer_bpp;
} __attribute__((packed)) multiboot_info_t;

uint8_t* fb;
uint32_t pitch, width, height;

// Colors for Panda OS & Lavander Terminal
#define COL_DESKTOP   0x003A6EA5
#define COL_WIN_BG    0x00D4D0C8
#define COL_TITLE_BG  0x00000080
#define COL_LAV_BG    0x000D0D0D  // black background Lavander terminal
#define COL_LAV_PURP  0x00C060FF  // magenta for Lavander terminal

// Windows stage
int win_terminal_open = 0;
int win_info_open = 0;
int win_apps_open = 0;

// text in lavander terminal
char term_lines[16][52];
int term_line_count = 0;
char input_buf[48];
int input_len = 0;

// Command History (iz fajla 2)
#define MAX_HISTORY 10
char cmd_history[MAX_HISTORY][48];
int cmd_history_count = 0;

// Pake / Snake Game State (iz fajla 7)
int game_snake_active = 0;
int snake_x = 15, snake_y = 8;
int food_x = 20, food_y = 8;
int snake_dir = 0; // 0=STOP, 1=LEFT, 2=RIGHT, 3=UP, 4=DOWN
int snake_score = 0;
int tail_x[100], tail_y[100];
int tail_len = 0;
uint32_t rng_seed = 12345;

// mouse coordinates
int mouse_x = 400, mouse_y = 300;
int mouse_left_prev = 0;

// 8x8 Bitmap font (Complete QWERTY: Upper letters, numbers & signs)
const uint8_t font8x8[128][8] = {
    [' ']  = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
    ['!']  = {0x18, 0x18, 0x18, 0x18, 0x18, 0x00, 0x18, 0x00},
    ['"']  = {0x66, 0x66, 0x24, 0x00, 0x00, 0x00, 0x00, 0x00},
    ['#']  = {0x36, 0x7F, 0x36, 0x36, 0x7F, 0x36, 0x00, 0x00},
    ['$']  = {0x18, 0x3E, 0x60, 0x3C, 0x06, 0x7C, 0x18, 0x00},
    ['%']  = {0x62, 0x64, 0x08, 0x10, 0x26, 0x46, 0x00, 0x00},
    ['&']  = {0x38, 0x6C, 0x38, 0x76, 0xDC, 0xCC, 0x76, 0x00},
    ['\''] = {0x18, 0x18, 0x30, 0x00, 0x00, 0x00, 0x00, 0x00},
    ['(']  = {0x0C, 0x18, 0x30, 0x30, 0x30, 0x18, 0x0C, 0x00},
    [')']  = {0x30, 0x18, 0x0C, 0x0C, 0x0C, 0x18, 0x30, 0x00},
    ['*']  = {0x00, 0x66, 0x3C, 0xFF, 0x3C, 0x66, 0x00, 0x00},
    ['+']  = {0x00, 0x18, 0x18, 0x7E, 0x18, 0x18, 0x00, 0x00},
    [',']  = {0x00, 0x00, 0x00, 0x00, 0x00, 0x18, 0x18, 0x30},
    ['-']  = {0x00, 0x00, 0x00, 0x7E, 0x00, 0x00, 0x00, 0x00},
    ['.']  = {0x00, 0x00, 0x00, 0x00, 0x00, 0x18, 0x18, 0x00},
    ['/']  = {0x06, 0x0C, 0x18, 0x30, 0x60, 0x40, 0x00, 0x00},
    ['0']  = {0x3C, 0x66, 0x6E, 0x76, 0x66, 0x66, 0x3C, 0x00},
    ['1']  = {0x18, 0x38, 0x18, 0x18, 0x18, 0x18, 0x7E, 0x00},
    ['2']  = {0x3C, 0x66, 0x06, 0x1C, 0x30, 0x60, 0x7E, 0x00},
    ['3']  = {0x3C, 0x66, 0x06, 0x1C, 0x06, 0x66, 0x3C, 0x00},
    ['4']  = {0x0C, 0x1C, 0x3C, 0x6C, 0x7E, 0x0C, 0x0C, 0x00},
    ['5']  = {0x7E, 0x60, 0x7C, 0x06, 0x06, 0x66, 0x3C, 0x00},
    ['6']  = {0x3C, 0x60, 0x7C, 0x66, 0x66, 0x66, 0x3C, 0x00},
    ['7']  = {0x7E, 0x66, 0x0C, 0x18, 0x18, 0x18, 0x18, 0x00},
    ['8']  = {0x3C, 0x66, 0x66, 0x3C, 0x66, 0x66, 0x3C, 0x00},
    ['9']  = {0x3C, 0x66, 0x66, 0x3E, 0x06, 0x0C, 0x38, 0x00},
    [':']  = {0x00, 0x18, 0x18, 0x00, 0x18, 0x18, 0x00, 0x00},
    [';']  = {0x00, 0x18, 0x18, 0x00, 0x18, 0x18, 0x30, 0x00},
    ['<']  = {0x0C, 0x18, 0x30, 0x60, 0x30, 0x18, 0x0C, 0x00},
    ['=']  = {0x00, 0x00, 0x7E, 0x00, 0x7E, 0x00, 0x00, 0x00},
    ['>']  = {0x60, 0x30, 0x18, 0x0C, 0x18, 0x30, 0x60, 0x00},
    ['?']  = {0x3C, 0x66, 0x0C, 0x18, 0x18, 0x00, 0x18, 0x00},
    ['@']  = {0x3C, 0x66, 0x6E, 0x6A, 0x6E, 0x60, 0x3C, 0x00},
    ['A']  = {0x18, 0x3C, 0x66, 0x66, 0x7E, 0x66, 0x66, 0x00},
    ['B']  = {0x7C, 0x66, 0x66, 0x7C, 0x66, 0x66, 0x7C, 0x00},
    ['C']  = {0x3C, 0x66, 0x60, 0x60, 0x60, 0x66, 0x3C, 0x00},
    ['D']  = {0x78, 0x6C, 0x66, 0x66, 0x66, 0x6C, 0x78, 0x00},
    ['E']  = {0x7E, 0x60, 0x60, 0x7C, 0x60, 0x60, 0x7E, 0x00},
    ['F']  = {0x7E, 0x60, 0x60, 0x7C, 0x60, 0x60, 0x60, 0x00},
    ['G']  = {0x3C, 0x66, 0x60, 0x6E, 0x66, 0x66, 0x3E, 0x00},
    ['H']  = {0x66, 0x66, 0x66, 0x7E, 0x66, 0x66, 0x66, 0x00},
    ['I']  = {0x3C, 0x18, 0x18, 0x18, 0x18, 0x18, 0x3C, 0x00},
    ['J']  = {0x1E, 0x0C, 0x0C, 0x0C, 0x6C, 0x6C, 0x38, 0x00},
    ['K']  = {0x66, 0x6C, 0x78, 0x70, 0x78, 0x6C, 0x66, 0x00},
    ['L']  = {0x60, 0x60, 0x60, 0x60, 0x60, 0x60, 0x7E, 0x00},
    ['M']  = {0x63, 0x77, 0x7F, 0x6B, 0x63, 0x63, 0x63, 0x00},
    ['N']  = {0x66, 0x76, 0x7E, 0x7E, 0x6E, 0x66, 0x66, 0x00},
    ['O']  = {0x3C, 0x66, 0x66, 0x66, 0x66, 0x66, 0x3C, 0x00},
    ['P']  = {0x7C, 0x66, 0x66, 0x7C, 0x60, 0x60, 0x60, 0x00},
    ['Q']  = {0x3C, 0x66, 0x66, 0x66, 0x6E, 0x3C, 0x0E, 0x00},
    ['R']  = {0x7C, 0x66, 0x66, 0x7C, 0x6C, 0x66, 0x66, 0x00},
    ['S']  = {0x3C, 0x66, 0x60, 0x3C, 0x06, 0x66, 0x3C, 0x00},
    ['T']  = {0x7E, 0x18, 0x18, 0x18, 0x18, 0x18, 0x18, 0x00},
    ['U']  = {0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x3C, 0x00},
    ['V']  = {0x66, 0x66, 0x66, 0x66, 0x66, 0x3C, 0x18, 0x00},
    ['W']  = {0x63, 0x63, 0x63, 0x6B, 0x7F, 0x77, 0x63, 0x00},
    ['X']  = {0x66, 0x66, 0x3C, 0x18, 0x3C, 0x66, 0x66, 0x00},
    ['Y']  = {0x66, 0x66, 0x66, 0x3C, 0x18, 0x18, 0x18, 0x00},
    ['Z']  = {0x7E, 0x06, 0x0C, 0x18, 0x30, 0x60, 0x7E, 0x00},
    ['[']  = {0x3C, 0x30, 0x30, 0x30, 0x30, 0x30, 0x3C, 0x00},
    ['\\'] = {0x60, 0x30, 0x18, 0x0C, 0x06, 0x02, 0x00, 0x00},
    [']']  = {0x3C, 0x0C, 0x0C, 0x0C, 0x0C, 0x0C, 0x3C, 0x00},
    ['^']  = {0x18, 0x3C, 0x66, 0x00, 0x00, 0x00, 0x00, 0x00},
    ['_']  = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x7E, 0x00},
    ['`']  = {0x30, 0x18, 0x0C, 0x00, 0x00, 0x00, 0x00, 0x00},
    ['{']  = {0x0E, 0x18, 0x18, 0x70, 0x18, 0x18, 0x0E, 0x00},
    ['|']  = {0x18, 0x18, 0x18, 0x18, 0x18, 0x18, 0x18, 0x00},
    ['}']  = {0x70, 0x18, 0x18, 0x0E, 0x18, 0x18, 0x70, 0x00},
    ['~']  = {0x00, 0x32, 0x4C, 0x00, 0x00, 0x00, 0x00, 0x00}
};

// I/O Port function
static inline void outb(uint16_t port, uint8_t val) {
    __asm__ volatile ("outb %0, %1" : : "a"(val), "Nd"(port));
}
static inline void outw(uint16_t port, uint16_t val) {
    __asm__ volatile ("outw %0, %1" : : "a"(val), "Nd"(port));
}
static inline uint8_t inb(uint16_t port) {
    uint8_t ret;
    __asm__ volatile ("inb %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}

// Simple PRNG for games
uint32_t krand() {
    rng_seed = rng_seed * 1103515245 + 12345;
    return (rng_seed / 65536) % 32768;
}

// String assist functions
int str_eq(const char* a, const char* b) {
    while (*a && *b) { if (*a++ != *b++) return 0; }
    return *a == *b;
}
void str_copy(char* dst, const char* src) {
    int i = 0;
    while (*src && i < 50) {
        *dst++ = *src++;
        i++;
    }
    *dst = 0;
}

void term_print(const char* msg) {
    if (term_line_count >= 15) {
        for (int i = 0; i < 14; i++) str_copy(term_lines[i], term_lines[i+1]);
        term_line_count = 14;
    }
    str_copy(term_lines[term_line_count++], msg);
}

// History logic (iz fajla 2)
void add_history(const char* cmd) {
    if (!cmd || cmd[0] == 0) return;
    if (cmd_history_count < MAX_HISTORY) {
        str_copy(cmd_history[cmd_history_count++], cmd);
        return;
    }
    for (int i = 0; i < MAX_HISTORY - 1; i++) {
        str_copy(cmd_history[i], cmd_history[i + 1]);
    }
    str_copy(cmd_history[MAX_HISTORY - 1], cmd);
}

void show_history() {
    if (cmd_history_count == 0) {
        term_print("COMMAND HISTORY IS EMPTY.");
        return;
    }
    term_print("--- RECENT COMMANDS ---");
    for (int i = 0; i < cmd_history_count; i++) {
        term_print(cmd_history[i]);
    }
}

// Graphic functions
void put_pixel(int x, int y, uint32_t color) {
    if (x < 0 || y < 0 || x >= (int)width || y >= (int)height) return;
    ((uint32_t*)(fb + y * pitch))[x] = color;
}
void draw_rect(int x, int y, int w, int h, uint32_t color) {
    for (int j = y; j < y + h; j++)
        for (int i = x; i < x + w; i++) put_pixel(i, j, color);
}
void draw_3d_box(int x, int y, int w, int h, uint32_t bg) {
    draw_rect(x, y, w, h, bg);
    draw_rect(x, y, w, 1, 0x00FFFFFF);
    draw_rect(x, y, 1, h, 0x00FFFFFF);
    draw_rect(x, y + h - 1, w, 1, 0x00404040);
    draw_rect(x + w - 1, y, 1, h, 0x00404040);
}
void draw_char(int x, int y, char c, uint32_t color) {
    if ((uint8_t)c >= 128) return;
    if (c >= 'a' && c <= 'z') c -= 32;
    for (int r = 0; r < 8; r++) {
        uint8_t line = font8x8[(uint8_t)c][r];
        for (int col = 0; col < 8; col++)
            if (line & (0x80 >> col)) put_pixel(x + col, y + r, color);
    }
}
void draw_text(int x, int y, const char* s, uint32_t color) {
    while (*s) { draw_char(x, y, *s++, color); x += 9; }
}

// Initialization PS/2 mouse
void mouse_init() {
    while (inb(0x64) & 2);
    outb(0x64, 0xA8);
    while (inb(0x64) & 2);
    outb(0x64, 0x20);
    while (!(inb(0x64) & 1));
    uint8_t status = (inb(0x60) | 2) & ~0x20;
    while (inb(0x64) & 2);
    outb(0x64, 0x60);
    while (inb(0x64) & 2);
    outb(0x60, status);
    while (inb(0x64) & 2);
    outb(0x64, 0xD4);
    while (inb(0x64) & 2);
    outb(0x60, 0xF4);
    while (!(inb(0x64) & 1));
    inb(0x60);
}

// Pake / Snake Game Logic (iz fajla 7)
void start_snake_game() {
    game_snake_active = 1;
    snake_x = 18;
    snake_y = 9;
    snake_dir = 2; // Start moving right
    snake_score = 0;
    tail_len = 0;
    food_x = (krand() % 34) + 1;
    food_y = (krand() % 16) + 1;
}

void update_snake_game() {
    if (!game_snake_active) return;

    if (tail_len > 0) {
        for (int k = tail_len - 1; k > 0; k--) {
            tail_x[k] = tail_x[k - 1];
            tail_y[k] = tail_y[k - 1];
        }
        tail_x[0] = snake_x;
        tail_y[0] = snake_y;
    }

    if (snake_dir == 1) snake_x--;
    if (snake_dir == 2) snake_x++;
if (snake_dir == 3) snake_y--;
if (snake_dir == 4) snake_y++;
// Border collision (36x18 grid inside terminal)
if (snake_x < 0 || snake_x >= 36 || snake_y < 0 || snake_y >= 18) {
game_snake_active = 0;
term_line_count = 0;
term_print("PAKE: GAME OVER!");
return;
}
// Self collision
for (int k = 0; k < tail_len; k++) {
if (tail_x[k] == snake_x && tail_y[k] == snake_y) {
game_snake_active = 0;
term_line_count = 0;
term_print("PAKE: GAME OVER!");
return;
}
}
// Eat food
if (snake_x == food_x && snake_y == food_y) {
snake_score += 10;
if (tail_len < 99) tail_len++;
food_x = (krand() % 34) + 1;
food_y = (krand() % 16) + 1;
}
}
// Executing commands in Lavander terminal (spojeno iz fajlova 1, 5, 6, 8)
void run_lavander_command(const char* cmd) {
if (str_eq(cmd, "HELP")) {
term_print("COMMANDS: SYSTEM, KTOP, FREE, MAN, HIST");
term_print("TOOLS: CALC, NOTES, PSFEP, CLS, HERBA");
term_print("GAMES: PAKE, SNAKE, TETRIS, BBTBS");
term_print("OTHER: ECHO, DATE, TIME, INFO, CLEAR, EXIT");
}
else if (str_eq(cmd, "CLEAR")) {
term_line_count = 0;
}
else if (str_eq(cmd, "SYSTEM")) {
term_print("LAVANDER KERNEL V1.0 - SANDBOX ACTIVE");
term_print("OS: PANDA OS | ARCH: X86 32-BIT");
term_print("SHELL: LAVANDER SHELL | STATUS: RUNNING");
}
else if (str_eq(cmd, "MAN")) {
term_print("=== LAVANDER KERNEL TUTORIAL ===");
term_print("1. TYPE COMMANDS IN UPPERCASE.");
term_print("2. 'HIST' SHOWS YOUR RECENT COMMANDS.");
term_print("3. 'PAKE' OR 'SNAKE' STARTS ARCADE GAME.");
term_print("4. 'KTOP' & 'FREE' SHOW SYSTEM SPECS.");
}
else if (str_eq(cmd, "HIST")) {
show_history();
}
else if (str_eq(cmd, "KTOP")) {
term_print("LAVANDER MONITOR (FASTFETCH MODE)");
term_print("CPU: X86 PROTECTED MODE | GUI: VESA FB");
term_print("PROCESSES: KERNEL, GUI, MOUSE, KBD");
}
else if (str_eq(cmd, "FREE")) {
term_print("MEMORY: PANDA OS 32-BIT RAM OK");
term_print("FRAMEBUFFER: MAPPED & ACTIVE");
}
else if (str_eq(cmd, "BBTBS")) {
term_line_count = 0;
term_print("LAVANDER TERMINAL - PANDA OS");
term_print("TYPE HELP FOR ASSISTANCE:");
}
else if (str_eq(cmd, "CALC")) {
term_print("POKRECEM CALCULATOR...");
}
else if (str_eq(cmd, "NOTES")) {
term_print("POKRECEM NOTES...");
}
else if (str_eq(cmd, "DATE")) {
term_print("DATE: 03-12-2026");
}
else if (str_eq(cmd, "TIME")) {
term_print("TIME: SYSTEM CLOCK ACTIVE");
}
else if (str_eq(cmd, "PAKE") || str_eq(cmd, "SNAKE")) {
start_snake_game();
}
else if (str_eq(cmd, "TETRIS")) {
term_print("POKRECEM TETRIS GAME...");
}
else if (str_eq(cmd, "GAMES")) {
term_print("AVAILABLE GAMES: PAKE, SNAKE, TETRIS");
}
else if (str_eq(cmd, "PSFEP")) {
term_print("STARTING PLANET SIMULATION (TOOL 1)...");
}
else if (str_eq(cmd, "CLS")) {
term_print("STARTING CELL LIFE SIM (TOOL 2)...");
}
else if (str_eq(cmd, "HERBA")) {
term_print("OPENING HERBAL BOOK (TOOL 3)...");
}
else if (cmd[0] == 'E' && cmd[1] == 'C' && cmd[2] == 'H' && cmd[3] == 'O' && cmd[4] == ' ') {
term_print(cmd + 5);
}
else if (str_eq(cmd, "INFO")) {
term_print("PROJECT: LAVANDER KERNEL - PANDA OS");
term_print("DEVELOPER: DRAGOMIR PAVLOVIC");
term_print("CONTACT: DRAGOMIRPAVLOVIC20@GMAIL.COM");
term_print("PURPOSE: SCIENTIFIC & EDUCATIONAL USE");
}
else if (str_eq(cmd, "PANIC")) {
term_print("!!! KERNEL PANIC TRIGGERED !!!");
term_print("SYSTEM HALTED FOR SAFETY.");
game_snake_active = 0;
}
else if (str_eq(cmd, "EXIT") || str_eq(cmd, "LEAVE")) {
term_line_count = 0;
game_snake_active = 0;
win_terminal_open = 0;
}
else if (cmd[0] != 0) {
term_print("INVALID COMMAND. TYPE 'HELP'.");
}
}
void open_lavander_terminal() {
win_terminal_open = 1;
game_snake_active = 0;
term_line_count = 0;
term_print("LAVANDER TERMINAL - PANDA OS");
run_lavander_command("SYSTEM");
term_print("TYPE HELP FOR ASSISTANCE:");
}
// Drawing all windows and dock
void render_screen() {
draw_rect(0, 0, width, height, COL_DESKTOP);
// 1. Window Info and Licence
if (win_info_open) {
draw_3d_box(60, 60, 380, 360, COL_WIN_BG);
draw_rect(63, 63, 374, 20, COL_TITLE_BG);
draw_text(70, 69, "INFO LICENCE FOR KERNEL AND OS", 0x00FFFFFF);
draw_3d_box(420, 65, 16, 16, 0x00C85050);
draw_text(424, 69, "X", 0x00FFFFFF);
draw_text(67, 100, "OS: PANDA OS 32-BIT X_86", 0x00000000);
draw_text(67, 120, "KERNEL: LAVANDER KERNEL", 0x00000000);
draw_text(67, 140, "AUTOR: DRAGOMIR PAVLOVIC", 0x00000000);
draw_text(67, 160, "LICENCE: OPEN SOURCE GNU 2.0", 0x00000000);
draw_text(67, 180, "GOAL AND MISSION:", 0x00000000);
draw_text(67, 200, "MY GOAL AND MISSION IS TO HELP AND", 0x00000000);
draw_text(67, 210, "EDUCATE YOUTH ON HOW TO USE OPERATING", 0x00000000);
draw_text(67, 220, "SYSTEM WITH OUT ANY FEAR OF BRAKING", 0x00000000);
draw_text(67, 230, "SOMETHING AND FEALING GUILTY. THIS WILL", 0x00000000);
draw_text(67, 240, "BE SMALL BUT USEFULL SCIENTIFICAL OS MADE", 0x00000000);
draw_text(67, 250, "TO BE DESTINCT FROM UNIX UNIX-LIKE ALSO", 0x00000000);
draw_text(67, 260, "AS WINDOWS AND MACHINTOSH OPERATING", 0x00000000);
draw_text(67, 270, "SYSTEMS THIS OS HAVE IMPLEMENTED", 0x00000000);
draw_text(67, 280, "SCIENTIFICAL TOOLS AS IT HAS ITS", 0x00000000);
draw_text(67, 290, "COMMUNICATION FIELD THAT HELPS", 0x00000000);
draw_text(67, 300, "KIDS TO LEARN HOW TO COMMUNICATE", 0x00000000);
draw_text(67, 310, "WITH MASHINE", 0x00000000);
draw_text(67, 340, "COPYLEFT (C) GNU 2.0 LICENCE", 0x00000000);
}
// 2. WINDOW: APPS MENU
if (win_apps_open) {
draw_3d_box(480, 260, 220, 220, COL_WIN_BG);
draw_rect(483, 263, 214, 20, COL_TITLE_BG);
draw_text(490, 269, "PROGRAMS", 0x00FFFFFF);
draw_3d_box(678, 265, 16, 16, 0x00C85050);
draw_text(682, 269, "X", 0x00FFFFFF);
draw_3d_box(495, 295, 190, 32, 0x00E0E0E0);
draw_text(510, 307, "1. LAVANDER TERMINAL", 0x006000A0);
draw_3d_box(495, 335, 190, 32, 0x00E0E0E0);
draw_text(510, 347, "2. CALCULATOR", 0x00000000);
draw_3d_box(495, 375, 190, 32, 0x00E0E0E0);
draw_text(510, 387, "3. NOTES", 0x00000000);
draw_3d_box(495, 415, 190, 32, 0x00E0E0E0);
draw_text(510, 427, "4. SNAKE GAME", 0x00000000);
}
// 3. WINDOW: LAVANDER TERMINAL
if (win_terminal_open) {
draw_3d_box(40, 250, 480, 290, COL_WIN_BG);
draw_rect(43, 253, 474, 20, 0x004B0082);
draw_text(50, 259, "LAVANDER TERMINAL", 0x00FFFFFF);
draw_3d_box(500, 255, 16, 16, 0x00C85050);
draw_text(504, 259, "X", 0x00FFFFFF);
draw_rect(46, 276, 468, 258, COL_LAV_BG);
if (game_snake_active) {
// Render Pake/Snake game inside terminal
draw_text(54, 282, "PAKE GAME | WASD = MOVE | Q = QUIT", COL_LAV_PURP);
int gx = 54, gy = 298, cell = 12;
// Game border
draw_rect(gx - 2, gy - 2, 36 * cell + 4, 2, COL_LAV_PURP);
draw_rect(gx - 2, gy + 18 * cell, 36 * cell + 4, 2, COL_LAV_PURP);
draw_rect(gx - 2, gy - 2, 2, 18 * cell + 4, COL_LAV_PURP);
draw_rect(gx + 36 * cell, gy - 2, 2, 18 * cell + 4, COL_LAV_PURP);
// Food
draw_rect(gx + food_x * cell, gy + food_y * cell, cell - 1, cell - 1, 0x00FF5050);
// Head
draw_rect(gx + snake_x * cell, gy + snake_y * cell, cell - 1, cell - 1, 0x0050FF50);
// Tail
for (int k = 0; k < tail_len; k++) {
draw_rect(gx + tail_x[k] * cell, gy + tail_y[k] * cell, cell - 1, cell - 1, COL_LAV_PURP);
}
} else {
for (int i = 0; i < term_line_count; i++) {
draw_text(54, 285 + i * 14, term_lines[i], COL_LAV_PURP);
}
draw_text(54, 512, "[CORE 16] >", COL_LAV_PURP);
draw_text(162, 512, input_buf, COL_LAV_PURP);
draw_rect(162 + input_len * 9, 519, 8, 2, COL_LAV_PURP);
}
}
// 4. 76x76 DOCK IN DOWN RIGHT ANGLE
int dock_size = 76, margin = 12;
int dx = width - dock_size - margin;
int dy = height - dock_size - margin;
draw_3d_box(dx, dy, dock_size, dock_size, 0x00C0C0C0);
int btn = 34;
int x1 = dx + 3, y1 = dy + 3;
int x2 = x1 + btn + 2, y2 = y1 + btn + 2;
// Gore levo: Apps
draw_3d_box(x1, y1, btn, btn, 0x00D4D0C8);
draw_rect(x1+9, y1+9, 6, 6, 0x00000080); draw_rect(x1+19, y1+9, 6, 6, 0x00000080);
draw_rect(x1+9, y1+19, 6, 6, 0x00000080); draw_rect(x1+19, y1+19, 6, 6, 0x00000080);
// Gore desno: Info
draw_3d_box(x2, y1, btn, btn, 0x00D4D0C8);
draw_rect(x2+15, y1+8, 4, 4, 0x00000080); draw_rect(x2+15, y1+15, 4, 11, 0x00000080);
// Dole levo: Gasenje
draw_3d_box(x1, y2, btn, btn, 0x00C85050);
draw_rect(x1+15, y2+8, 4, 18, 0x00FFFFFF);
// Down right: Lavander Terminal (magenta >_)
draw_3d_box(x2, y2, btn, btn, COL_LAV_BG);
for (int i = 0; i < 4; i++) {
draw_rect(x2+8+i, y2+12+i, 2, 2, COL_LAV_PURP);
draw_rect(x2+8+i, y2+18-i, 2, 2, COL_LAV_PURP);
}
draw_rect(x2+16, y2+19, 8, 2, COL_LAV_PURP);
// 5. Mouse cursor
for (int i = 0; i < 12; i++) {
draw_rect(mouse_x, mouse_y + i, 12 - i, 1, 0x00000000);
if (i > 0 && i < 10)
draw_rect(mouse_x + 1, mouse_y + i, 10 - i, 1, 0x00FFFFFF);
}
}
// Keyboard map
const char scancode_map[58] = {
0, 27, 49, 50, 51, 52, 53, 54, 55, 56, 57, 48, 45, 61, 8,
9, 81, 87, 69, 82, 84, 89, 85, 73, 79, 80, 91, 93, 10, 0,
65, 83, 68, 70, 71, 72, 74, 75, 76, 59, 39, 96, 0, 92,
90, 88, 67, 86, 66, 78, 77, 44, 46, 47, 0, 42, 0, 32
};
void handle_click(int x, int y) {
int dx = width - 76 - 12;
int dy = height - 76 - 12;
if (x >= dx + 3 && x <= dx + 37 && y >= dy + 3 && y <= dy + 37) {
win_apps_open = !win_apps_open;
} else if (x >= dx + 39 && x <= dx + 73 && y >= dy + 3 && y <= dy + 37) {
win_info_open = !win_info_open;
} else if (x >= dx + 3 && x <= dx + 37 && y >= dy + 39 && y <= dy + 73) {
outw(0x604, 0x2000);
} else if (x >= dx + 39 && x <= dx + 73 && y >= dy + 39 && y <= dy + 73) {
open_lavander_terminal();
}
if (win_info_open && x >= 420 && x <= 436 && y >= 65 && y <= 81) win_info_open = 0;
if (win_apps_open && x >= 678 && x <= 694 && y >= 265 && y <= 281) win_apps_open = 0;
if (win_terminal_open && x >= 500 && x <= 516 && y >= 255 && y <= 271) {
game_snake_active = 0;
win_terminal_open = 0;
}
if (win_apps_open && x >= 495 && x <= 685) {
if (y >= 295 && y <= 327) open_lavander_terminal();
else if (y >= 335 && y <= 367) { open_lavander_terminal(); run_lavander_command("CALC"); }
else if (y >= 375 && y <= 407) { open_lavander_terminal(); run_lavander_command("NOTES"); }
else if (y >= 415 && y <= 447) { open_lavander_terminal(); run_lavander_command("SNAKE"); }
}
}
void kernel_main(multiboot_info_t* mbi) {
fb = (uint8_t*)(uint32_t)mbi->framebuffer_addr;
pitch = mbi->framebuffer_pitch;
width = mbi->framebuffer_width;
height = mbi->framebuffer_height;
mouse_init();
render_screen();
uint8_t mouse_cycle = 0;
int8_t mouse_bytes[3];
uint32_t tick_counter = 0;
while (1) {
uint8_t status = inb(0x64);
if (status & 1) {
uint8_t data = inb(0x60);
if (status & 0x20) {
mouse_bytes[mouse_cycle++] = (int8_t)data;
if (mouse_cycle == 3) {
mouse_cycle = 0;
mouse_x += mouse_bytes[1];
mouse_y -= mouse_bytes[2];
if (mouse_x < 0) mouse_x = 0;
if (mouse_y < 0) mouse_y = 0;
if (mouse_x > (int)width - 12) mouse_x = width - 12;
if (mouse_y > (int)height - 12) mouse_y = height - 12;
int left = mouse_bytes[0] & 1;
if (left && !mouse_left_prev) handle_click(mouse_x, mouse_y);
mouse_left_prev = left;
render_screen();
}
} else {
if (!(data & 0x80) && data < 58 && win_terminal_open) {
char c = scancode_map[data];
if (game_snake_active) {
if (c == 'Q') {
game_snake_active = 0;
term_print("PAKE: EXITED.");
}
else if (c == 'A' && snake_dir != 2) snake_dir = 1;
else if (c == 'D' && snake_dir != 1) snake_dir = 2;
else if (c == 'W' && snake_dir != 4) snake_dir = 3;
else if (c == 'S' && snake_dir != 3) snake_dir = 4;
} else {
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
render_screen();
}
}
}
// Game tick timer for Pake/Snake
if (game_snake_active) {
tick_counter++;
if (tick_counter >= 3500000) {
tick_counter = 0;
update_snake_game();
render_screen();
}
}
}
}
