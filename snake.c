#include "kernel.h"

int game_snake_active = 0;
int snake_x = 15, snake_y = 8;
int food_x = 20, food_y = 8;
int snake_dir = 0;
int snake_score = 0;
int tail_x[100], tail_y[100];
int tail_len = 0;
uint32_t rng_seed = 12345;

uint32_t krand() {
    rng_seed = rng_seed * 1103515245 + 12345;
    return (rng_seed / 65536) % 32768;
}

void start_snake_game() {
    game_snake_active = 1;
    snake_x = 18;
    snake_y = 9;
    snake_dir = 2;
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

    if (snake_x < 0 || snake_x >= 36 || snake_y < 0 || snake_y >= 18) {
        game_snake_active = 0;
        term_print("PAKE: GAME OVER!");
        return;
    }

    for (int k = 0; k < tail_len; k++) {
        if (tail_x[k] == snake_x && tail_y[k] == snake_y) {
            game_snake_active = 0;
            term_print("PAKE: GAME OVER!");
            return;
        }
    }

    if (snake_x == food_x && snake_y == food_y) {
        snake_score += 10;
        if (tail_len < 99) tail_len++;
        food_x = (krand() % 34) + 1;
        food_y = (krand() % 16) + 1;
    }
}

void handle_snake_key(char c) {
    if (c == 'Q') {
        game_snake_active = 0;
        term_print("PAKE: EXITED.");
    }
    else if (c == 'A' && snake_dir != 2) snake_dir = 1;
    else if (c == 'D' && snake_dir != 1) snake_dir = 2;
    else if (c == 'W' && snake_dir != 4) snake_dir = 3;
    else if (c == 'S' && snake_dir != 3) snake_dir = 4;
}

void render_snake_game() {
    draw_text(54, 282, "PAKE GAME | WASD = MOVE | Q = QUIT", COL_LAV_PURP);
    int gx = 54, gy = 298, cell = 12;

    draw_rect(gx - 2, gy - 2, 36 * cell + 4, 2, COL_LAV_PURP);
    draw_rect(gx - 2, gy + 18 * cell, 36 * cell + 4, 2, COL_LAV_PURP);
    draw_rect(gx - 2, gy - 2, 2, 18 * cell + 4, COL_LAV_PURP);
    draw_rect(gx + 36 * cell, gy - 2, 2, 18 * cell + 4, COL_LAV_PURP);

    draw_rect(gx + food_x * cell, gy + food_y * cell, cell - 1, cell - 1, 0x00FF5050);
    draw_rect(gx + snake_x * cell, gy + snake_y * cell, cell - 1, cell - 1, 0x0050FF50);

    for (int k = 0; k < tail_len; k++) {
        draw_rect(gx + tail_x[k] * cell, gy + tail_y[k] * cell, cell - 1, cell - 1, COL_LAV_PURP);
    }
}

