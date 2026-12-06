#include "kernel.h"

typedef struct {
    uint32_t flags, mem_lower, mem_upper, boot_device, cmdline, mods_count, mods_addr;
    uint32_t syms[4], mmap_length, mmap_addr, drives_length, drives_addr, config_table;
    uint32_t boot_loader_name, apm_table, vbe_control_info, vbe_mode_info;
    uint16_t vbe_mode, vbe_interface_seg, vbe_interface_off, vbe_interface_len;
    uint64_t framebuffer_addr;
    uint32_t framebuffer_pitch, framebuffer_width, framebuffer_height;
    uint8_t  framebuffer_bpp;
} __attribute__((packed)) multiboot_info_t;

extern uint8_t* fb;
extern uint32_t pitch;

int win_terminal_open = 0;
int win_info_open = 0;
int win_apps_open = 0;

int mouse_x = 400, mouse_y = 300;
int mouse_left_prev = 0;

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

void render_screen() {
    draw_rect(0, 0, width, height, COL_DESKTOP);

    if (win_info_open) {
        draw_3d_box(60,  60, 380, 220, COL_WIN_BG);
        draw_rect(63,    63, 374, 20, COL_TITLE_BG);
        draw_text(70,    69, "INFO LICENCE FOR KERNEL AND OS", 0x00FFFFFF);
        draw_3d_box(420, 65, 16, 16, 0x00C85050);
        draw_text(424,   69, "X", 0x00FFFFFF);

        draw_text(67, 100, "OS: PANDA OS 32-BIT X_86", 0x00000000);
        draw_text(67, 120, "KERNEL: LAVANDER KERNEL", 0x00000000);
        draw_text(67, 140, "AUTOR: DRAGOMIR PAVLOVIC", 0x00000000);
        draw_text(67, 160, "LICENCE: OPEN SOURCE GNU 2.0", 0x00000000);
    }

    if (win_apps_open) {
        draw_3d_box(480, 260, 220, 220, COL_WIN_BG);
        draw_rect(483,   263, 214, 20, COL_TITLE_BG);
        draw_text(490,   269, "PROGRAMS", 0x00FFFFFF);
        draw_3d_box(678, 265, 16, 16, 0x00C85050);
        draw_text(682,   269, "X", 0x00FFFFFF);

        draw_3d_box(495, 295, 190, 32, 0x00E0E0E0);
        draw_text(510,   307, "LAVANDER TERMINAL", 0x006000A0);
        draw_3d_box(495, 335, 190, 32, 0x00E0E0E0);
        draw_text(510,   347, "CALCULATOR", 0x00000000);
        draw_3d_box(495, 375, 190, 32, 0x00E0E0E0);
        draw_text(510,   387, "NOTES", 0x00000000);
        draw_3d_box(495, 415, 190, 32, 0x00E0E0E0);
        draw_text(510,   427, "SNAKE GAME", 0x00000000);
	draw_3d_box(495, 455, 190, 32, 0x00000000);
	draw_text(510,   467, "PSFEP", 0x00E0E0E0);
    }

    render_terminal_window();

    int dock_size = 76, margin = 12;
    int dx = width - dock_size - margin;
    int dy = height - dock_size - margin;
    draw_3d_box(dx, dy, dock_size, dock_size, 0x00C0C0C0);

    int btn = 34;
    int x1 = dx + 3, y1 = dy + 3;
    int x2 = x1 + btn + 2, y2 = y1 + btn + 2;

    draw_3d_box(x1, y1, btn, btn, 0x00D4D0C8);
    draw_rect(x1+9, y1+9, 6, 6, 0x00000080); draw_rect(x1+19, y1+9, 6, 6, 0x00000080);
    draw_rect(x1+9, y1+19, 6, 6, 0x00000080); draw_rect(x1+19, y1+19, 6, 6, 0x00000080);

    draw_3d_box(x2, y1, btn, btn, 0x00D4D0C8);
    draw_rect(x2+15, y1+8, 4, 4, 0x00000080); draw_rect(x2+15, y1+15, 4, 11, 0x00000080);

    draw_3d_box(x1, y2, btn, btn, 0x00C85050);
    draw_rect(x1+15, y2+8, 4, 18, 0x00FFFFFF);

    draw_3d_box(x2, y2, btn, btn, COL_LAV_BG);
    for (int i = 0; i < 4; i++) {
        draw_rect(x2+8+i, y2+12+i, 2, 2, COL_LAV_PURP);
        draw_rect(x2+8+i, y2+18-i, 2, 2, COL_LAV_PURP);
    }
    draw_rect(x2+16, y2+19, 8, 2, COL_LAV_PURP);

    for (int i = 0; i < 12; i++) {
        draw_rect(mouse_x, mouse_y + i, 12 - i, 1, 0x00000000);
        if (i > 0 && i < 10) draw_rect(mouse_x + 1, mouse_y + i, 10 - i, 1, 0x00FFFFFF);
    }
}

const char scancode_map[58] = {
    0, 27, 49, 50, 51, 52, 53, 54, 55, 56, 57, 48, 45, 61, 8,
    9, 81, 87, 69, 82, 84, 89, 85, 73, 79, 80, 91, 93, 10, 0,
    65, 83, 68, 70, 71, 72, 74, 75, 76, 59, 39, 96, 0, 92,
    90, 88, 67, 86, 66, 78, 77, 44, 46, 47, 0, 42, 0, 32
};

void handle_click(int x, int y) {
    int dx = width - 76 - 12;
    int dy = height - 76 - 12;

    if (x >= dx + 3 && x <= dx + 37 && y >= dy + 3 && y <= dy + 37) win_apps_open = !win_apps_open;
    else if (x >= dx + 39 && x <= dx + 73 && y >= dy + 3 && y <= dy + 37) win_info_open = !win_info_open;
    else if (x >= dx + 3 && x <= dx + 37 && y >= dy + 39 && y <= dy + 73) outw(0x604, 0x2000);
    else if (x >= dx + 39 && x <= dx + 73 && y >= dy + 39 && y <= dy + 73) open_lavander_terminal();

    if (win_info_open && x >= 420 && x <= 436 && y >= 65 && y <= 81) win_info_open = 0;
    if (win_apps_open && x >= 678 && x <= 694 && y >= 265 && y <= 281) win_apps_open = 0;
    if (win_terminal_open && x >= 500 && x <= 516 && y >= 255 && y <= 271) {
        game_snake_active = 0;
        win_terminal_open = 0;
    }

    if (win_apps_open && x >= 495 && x <= 685) {
        if (y >= 295 && y <= 327) open_lavander_terminal();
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
                    handle_terminal_key(scancode_map[data]);
                    render_screen();
                }
            }
        }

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
