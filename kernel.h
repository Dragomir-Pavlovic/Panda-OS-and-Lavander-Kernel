#ifndef KERNEL_H
#define KERNEL_H

#include <stdint.h>

// Boje
#define COL_DESKTOP   0x003A6EA5
#define COL_WIN_BG    0x00D4D0C8
#define COL_TITLE_BG  0x00000080
#define COL_LAV_BG    0x000D0D0D
#define COL_LAV_PURP  0x00C060FF

// Global function for screen and window
extern uint32_t width, height;
extern int win_terminal_open;
extern int win_info_open;
extern int win_apps_open;

// Graphic and text (from gui.c)
void put_pixel(int x, int y, uint32_t color);
void draw_rect(int x, int y, int w, int h, uint32_t color);
void draw_3d_box(int x, int y, int w, int h, uint32_t bg);
void draw_text(int x, int y, const char* s, uint32_t color);
int str_eq(const char* a, const char* b);
void str_copy(char* dst, const char* src);

// Terminal (iz terminal.c)
void term_print(const char* msg);
void open_lavander_terminal();
void render_terminal_window();
void handle_terminal_key(char c);
void run_lavander_command(const char* cmd);

// Snake game (iz snake.c)
extern int game_snake_active;
void start_snake_game();
void update_snake_game();
void render_snake_game();
void handle_snake_key(char c);

// Calculator (calc.c)
extern int app_calc_term_active;
extern int win_calc_open;
void start_calc_term();
void handle_calc_term_key(char c);
void open_calc_window();
void render_calc_window();
void handle_calc_window_click(int x, int y);
void handle_calc_window_key(char c);

// PSFEP Planet Simulation (psfep.c)
extern int app_psfep_term_active;
extern int win_psfep_open;
void start_psfep_term();
void update_psfep();
void render_psfep_term();
void handle_psfep_term_key(char c);
void open_psfep_window();
void render_psfep_window();
void handle_psfep_window_click(int x, int y);
void handle_psfep_window_key(char c);

#endif

