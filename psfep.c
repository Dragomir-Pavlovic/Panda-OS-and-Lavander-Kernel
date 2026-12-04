#include "kernel.h"

#define PI 3.14159265
#define TWO_PI 6.28318530
#define PLANET_COUNT 9

int app_psfep_term_active = 0;
int win_psfep_open = 0;

typedef struct {
    const char* name;
    double radius;
    double angle;
    double speed;
    char symbol;
    uint32_t color;
    const char* type;
    const char* dist;
    const char* temp;
} Planet;

static Planet planets[PLANET_COUNT] = {
    {"MERCURY", 18, 0.0, 0.050, 'o', 0x00A0A0A0, "TERRESTRIAL", "57.9M KM", "167 C"},
    {"VENUS",   28, 0.7, 0.038, 'O', 0x00E0C060, "TERRESTRIAL", "108.2M KM", "464 C"},
    {"EARTH",   40, 1.4, 0.030, '@', 0x0040A0FF, "TERRESTRIAL", "149.6M KM", "15 C"},
    {"MARS",    52, 2.1, 0.024, 'o', 0x00FF5040, "TERRESTRIAL", "227.9M KM", "-63 C"},
    {"JUPITER", 68, 2.8, 0.015, 'Q', 0x00FFA040, "GAS GIANT",   "778.5M KM", "-110 C"},
    {"SATURN",  84, 3.5, 0.011, 'S', 0x00F0D080, "GAS GIANT",   "1.43B KM",  "-140 C"},
    {"URANUS",  98, 4.1, 0.008, 'U', 0x0060FFFF, "ICE GIANT",   "2.87B KM",  "-195 C"},
    {"NEPTUNE", 112,4.8, 0.006, 'N', 0x004060FF, "ICE GIANT",   "4.50B KM",  "-200 C"},
    {"PLUTO",   124,5.5, 0.004, 'P', 0x00FFFFFF, "DWARF PLANET","5.90B KM",  "-225 C"}
};

static int selected_planet = 2; // Earth
static int psfep_paused = 0;

// Mathematic with out math.h
static double k_sin(double x) {
    while (x > PI) x -= TWO_PI;
    while (x < -PI) x += TWO_PI;
    double x2 = x * x;
    return x * (1.0 - x2 / 6.0 * (1.0 - x2 / 20.0 * (1.0 - x2 / 42.0)));
}

static double k_cos(double x) {
    return k_sin(x + PI / 2.0);
}

void update_psfep() {
    if ((!app_psfep_term_active && !win_psfep_open) || psfep_paused) return;
    for (int i = 0; i < PLANET_COUNT; i++) {
        planets[i].angle += planets[i].speed;
        if (planets[i].angle > TWO_PI) planets[i].angle -= TWO_PI;
    }
}

// 1. TERMINAL MODE
void start_psfep_term() {
    app_psfep_term_active = 1;
    psfep_paused = 0;
    selected_planet = 2;
}

void handle_psfep_term_key(char c) {
    if (c == 'Q') {
        app_psfep_term_active = 0;
        term_print("PSFEP CLOSED.");
    } else if (c == ' ') {
        psfep_paused = !psfep_paused;
    } else if (c == 'A') {
        selected_planet = (selected_planet - 1 + PLANET_COUNT) % PLANET_COUNT;
    } else if (c == 'D') {
        selected_planet = (selected_planet + 1) % PLANET_COUNT;
    }
}

void render_psfep_term() {
    draw_text(54, 282, "PSFEP | A/D: SELECT | SPACE: PAUSE | Q: QUIT", COL_LAV_PURP);
    int cx = 200, cy = 400;

    // Sun
    draw_rect(cx - 4, cy - 4, 8, 8, 0x00FFFF00);

    for (int i = 0; i < PLANET_COUNT; i++) {
        double r = planets[i].radius * 0.7;
        int px = cx + (int)(k_cos(planets[i].angle) * r);
        int py = cy + (int)(k_sin(planets[i].angle) * r * 0.6);

        if (i == selected_planet) {
            draw_rect(px - 3, py - 3, 7, 7, 0x00FFFFFF);
        }
        draw_rect(px - 2, py - 2, 5, 5, planets[i].color);
    }

    // Information on selected planet
    Planet* p = &planets[selected_planet];
    draw_text(330, 310, "SELECTED:", COL_LAV_PURP);
    draw_text(330, 326, p->name, 0x00FFFFFF);
    draw_text(330, 342, p->type, COL_LAV_PURP);
    draw_text(330, 358, p->dist, COL_LAV_PURP);
    draw_text(330, 374, p->temp, COL_LAV_PURP);
}

// 2. GUI WINDOW MODE
void open_psfep_window() {
    win_psfep_open = 1;
    psfep_paused = 0;
}

void handle_psfep_window_key(char c) {
    if (c == ' ') psfep_paused = !psfep_paused;
    else if (c == 'A') selected_planet = (selected_planet - 1 + PLANET_COUNT) % PLANET_COUNT;
    else if (c == 'D') selected_planet = (selected_planet + 1) % PLANET_COUNT;
}

void handle_psfep_window_click(int x, int y) {
    if (!win_psfep_open) return;
    // Closing window
    if (x >= 550 && x <= 566 && y >= 55 && y <= 71) { win_psfep_open = 0; return; }
    // click on button Prev / Next / Pause
    if (y >= 340 && y <= 365) {
        if (x >= 410 && x <= 455) selected_planet = (selected_planet - 1 + PLANET_COUNT) % PLANET_COUNT;
        else if (x >= 460 && x <= 505) selected_planet = (selected_planet + 1) % PLANET_COUNT;
        else if (x >= 510 && x <= 560) psfep_paused = !psfep_paused;
    }
}

void render_psfep_window() {
    if (!win_psfep_open) return;
    draw_3d_box(90, 50, 480, 330, COL_WIN_BG);
    draw_rect(93, 53, 474, 20, COL_TITLE_BG);
    draw_text(100, 59, "P.S.F.E.P. - SOLAR SYSTEM EXPLORER", 0x00FFFFFF);
    draw_3d_box(550, 55, 16, 16, 0x00C85050);
    draw_text(554, 59, "X", 0x00FFFFFF);

    // Universe (Black color left)
    draw_rect(100, 80, 300, 290, 0x00050510);
    int cx = 250, cy = 225;

    // Sun
    draw_rect(cx - 6, cy - 6, 12, 12, 0x00FFDD00);

    // Orbits and planest
    for (int i = 0; i < PLANET_COUNT; i++) {
        for (int deg = 0; deg < 360; deg += 15) {
            double rad = deg * PI / 180.0;
            int ox = cx + (int)(k_cos(rad) * planets[i].radius);
            int oy = cy + (int)(k_sin(rad) * planets[i].radius);
            put_pixel(ox, oy, 0x00253050);
        }

        int px = cx + (int)(k_cos(planets[i].angle) * planets[i].radius);
        int py = cy + (int)(k_sin(planets[i].angle) * planets[i].radius);

        if (i == selected_planet) {
            draw_rect(px - 4, py - 4, 9, 9, 0x00FFFFFF);
        }
        draw_rect(px - 3, py - 3, 7, 7, planets[i].color);
    }

    // Rigth panel with data
    Planet* p = &planets[selected_planet];
    draw_3d_box(408, 80, 154, 250, 0x00E8E8E8);
    draw_text(415, 90, "PLANET INFO:", 0x00000080);
    draw_text(415, 115, p->name, 0x00000000);
    draw_text(415, 140, "TYPE:", 0x00505050);
    draw_text(415, 155, p->type, 0x00000000);
    draw_text(415, 180, "DISTANCE:", 0x00505050);
    draw_text(415, 195, p->dist, 0x00000000);
    draw_text(415, 220, "AVG TEMP:", 0x00505050);
    draw_text(415, 235, p->temp, 0x00000000);

    // buttons for control
    draw_3d_box(410, 340, 45, 25, 0x00E0E0E0);
    draw_text(418, 348, "PREV", 0x00000000);
    draw_3d_box(460, 340, 45, 25, 0x00E0E0E0);
    draw_text(468, 348, "NEXT", 0x00000000);
    draw_3d_box(510, 340, 52, 25, 0x00E0E0E0);
    draw_text(514, 348, psfep_paused ? "PLAY" : "STOP", 0x00000000);
}

