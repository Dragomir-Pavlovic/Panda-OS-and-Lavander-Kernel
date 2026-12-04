#include "kernel.h"

int app_calc_term_active = 0;
int win_calc_open = 0;

static char win_calc_input[32] = "";
static int win_calc_len = 0;
static char win_calc_result[32] = "0";

// Pomoćne funkcije umesto stdlib/stdio
static int is_space(char c) { return c == ' ' || c == '\t'; }
static int is_digit(char c) { return c >= '0' && c <= '9'; }

static double k_strtod(const char* s, const char** endptr) {
    while (is_space(*s)) s++;
    double res = 0.0, factor = 1.0;
    int neg = 0, has_digits = 0;
    if (*s == '-') { neg = 1; s++; }
    else if (*s == '+') { s++; }

    while (is_digit(*s)) {
        res = res * 10.0 + (*s - '0');
        s++; has_digits = 1;
    }
    if (*s == '.') {
        s++;
        while (is_digit(*s)) {
            factor *= 0.1;
            res += (*s - '0') * factor;
            s++; has_digits = 1;
        }
    }
    if (endptr) *endptr = has_digits ? s : (s - neg);
    return neg ? -res : res;
}

static void double_to_str(double val, char* buf) {
    int pos = 0;
    if (val < 0) { buf[pos++] = '-'; val = -val; }
    long long int_part = (long long)val;
    double frac = val - (double)int_part;

    char tmp[24];
    int t = 0;
    if (int_part == 0) tmp[t++] = '0';
    while (int_part > 0 && t < 20) {
        tmp[t++] = '0' + (int_part % 10);
        int_part /= 10;
    }
    while (t > 0) buf[pos++] = tmp[--t];

    int frac_int = (int)(frac * 10000 + 0.5);
    if (frac_int > 0) {
        buf[pos++] = '.';
        int div = 1000;
        for (int i = 0; i < 4 && frac_int > 0; i++) {
            buf[pos++] = '0' + (frac_int / div);
            frac_int %= div;
            div /= 10;
        }
    }
    buf[pos] = 0;
}

// Tvoj parser izraza
typedef struct {
    const char* current;
    int error;
    int div_zero;
} Parser;

static double parse_expr(Parser* p);

static double parse_factor(Parser* p) {
    while (is_space(*p->current)) p->current++;
    if (*p->current == '+' || *p->current == '-') {
        int neg = (*p->current == '-');
        p->current++;
        double v = parse_factor(p);
        return neg ? -v : v;
    }
    if (*p->current == '(') {
        p->current++;
        double v = parse_expr(p);
        while (is_space(*p->current)) p->current++;
        if (*p->current != ')') p->error = 1;
        else p->current++;
        return v;
    }
    const char* end;
    double v = k_strtod(p->current, &end);
    if (end == p->current) { p->error = 1; return 0.0; }
    p->current = end;
    return v;
}

static double parse_term(Parser* p) {
    double v = parse_factor(p);
    while (!p->error) {
        while (is_space(*p->current)) p->current++;
        char op = *p->current;
        if (op != '*' && op != '/') break;
        p->current++;
        double next = parse_factor(p);
        if (op == '*') v *= next;
        else if (next == 0.0) { p->div_zero = 1; p->error = 1; }
        else v /= next;
    }
    return v;
}

static double parse_expr(Parser* p) {
    double v = parse_term(p);
    while (!p->error) {
        while (is_space(*p->current)) p->current++;
        char op = *p->current;
        if (op != '+' && op != '-') break;
        p->current++;
        double next = parse_term(p);
        if (op == '+') v += next;
        else v -= next;
    }
    return v;
}

static void eval_to_string(const char* expr, char* out) {
    Parser p = { expr, 0, 0 };
    double res = parse_expr(&p);
    while (is_space(*p.current)) p.current++;
    if (p.div_zero) str_copy(out, "ERR: DIV BY 0");
    else if (p.error || *p.current != 0) str_copy(out, "ERR: BAD INPUT");
    else double_to_str(res, out);
}

// --- 1. TERMINAL MOD ---
static char term_calc_buf[40];
static int term_calc_len = 0;

void start_calc_term() {
    app_calc_term_active = 1;
    term_calc_len = 0;
    term_calc_buf[0] = 0;
    term_print("=== CALCULATOR (Q = EXIT) ===");
    term_print("ENTER EXPRESSION (E.G. 2+3*4):");
}

void handle_calc_term_key(char c) {
    if (c == 'Q') {
        app_calc_term_active = 0;
        term_print("CALCULATOR CLOSED.");
        return;
    }
    if (c == '\n') {
        term_calc_buf[term_calc_len] = 0;
        term_print(term_calc_buf);
        if (term_calc_len > 0) {
            char res[40];
            eval_to_string(term_calc_buf, res);
            term_print(res);
        }
        term_calc_len = 0;
        term_calc_buf[0] = 0;
    } else if (c == '\b' && term_calc_len > 0) {
        term_calc_buf[--term_calc_len] = 0;
    } else if (c >= ' ' && term_calc_len < 36) {
        term_calc_buf[term_calc_len++] = c;
        term_calc_buf[term_calc_len] = 0;
    }
}

// --- 2. GUI PROZOR MOD ---
void open_calc_window() {
    win_calc_open = 1;
    win_calc_len = 0;
    win_calc_input[0] = 0;
    str_copy(win_calc_result, "0");
}

void handle_calc_window_key(char c) {
    if (c == '\n' || c == '=') {
        win_calc_input[win_calc_len] = 0;
        if (win_calc_len > 0) eval_to_string(win_calc_input, win_calc_result);
    } else if (c == '\b' && win_calc_len > 0) {
        win_calc_input[--win_calc_len] = 0;
    } else if (c == 'C') {
        win_calc_len = 0;
        win_calc_input[0] = 0;
        str_copy(win_calc_result, "0");
    } else if (c >= ' ' && win_calc_len < 24) {
        win_calc_input[win_calc_len++] = c;
        win_calc_input[win_calc_len] = 0;
    }
}

void handle_calc_window_click(int x, int y) {
    if (!win_calc_open) return;
    // Dugme X za zatvaranje
    if (x >= 360 && x <= 376 && y >= 85 && y <= 101) { win_calc_open = 0; return; }

    // Mreza dugmica 4x4
    const char keys[4][4] = {
        {'7','8','9','/'},
        {'4','5','6','*'},
        {'1','2','3','-'},
        {'C','0','=','+'}
    };
    for (int r = 0; r < 4; r++) {
        for (int col = 0; col < 4; col++) {
            int bx = 175 + col * 48;
            int by = 175 + r * 36;
            if (x >= bx && x <= bx + 42 && y >= by && y <= by + 30) {
                handle_calc_window_key(keys[r][col]);
            }
        }
    }
}

void render_calc_window() {
    if (!win_calc_open) return;
    draw_3d_box(160, 80, 220, 250, COL_WIN_BG);
    draw_rect(163, 83, 214, 20, COL_TITLE_BG);
    draw_text(170, 89, "CALCULATOR", 0x00FFFFFF);
    draw_3d_box(360, 85, 16, 16, 0x00C85050);
    draw_text(364, 89, "X", 0x00FFFFFF);

    // Ekran kalkulatora
    draw_rect(175, 112, 190, 50, 0x00FFFFFF);
    draw_text(180, 118, win_calc_input, 0x00000000);
    draw_text(180, 140, win_calc_result, 0x00000080);

    const char* labels[4][4] = {
        {"7","8","9","/"},
        {"4","5","6","*"},
        {"1","2","3","-"},
        {"C","0","=","+"}
    };
    for (int r = 0; r < 4; r++) {
        for (int col = 0; col < 4; col++) {
            int bx = 175 + col * 48;
            int by = 175 + r * 36;
            draw_3d_box(bx, by, 42, 30, 0x00E0E0E0);
            draw_text(bx + 16, by + 11, labels[r][col], 0x00000000);
        }
    }
}
