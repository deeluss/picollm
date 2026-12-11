/* PicoLLM Silver: the app on the TI-84 Plus Silver Edition (first Flash App page).
 *
 * 96x64 screen: a 3x5 font in 4x6 cells gives a 7-pixel title bar and 9 rows of 24
 * characters.  Drawing goes to plotSScreen and the OS copies it to the LCD.
 *
 * RAM: the app takes SE_BLOCK bytes of user memory at $9D95 (InsertMem) for the engine's
 * caches and its own stack; the solution text lives in saveSScreen and this page's
 * variables in appBackupScreen (crt_app.asm PAGE_BSS). */
#include <stdint.h>
#include <string.h>

#include "engine_se.h"
#include "cls_se.h"
#include "flash.h"
#include "input.h"
#include "keys.h"
#include "charset.h"
#include "font35.h"

#pragma string name PicoSlvr

/* OS glue (os_se.asm, far0.asm) */
void lcd_update(void);
uint16_t mem_free(void);
int ram_insert(uint16_t n);
void ram_delete(uint16_t n);
void run_on_stack(void (*fn)(void), void *top);
void cpu_fast(int on);
void far_install(void);
/* on the engine page */
int se_find_model(void);
void se_platform_init(void);
uint8_t *se_calc_ram(void);

#define BASE   0x9D95u
#define STACK_TOP ((void *)(BASE + SE_BLOCK))
#define SCR    ((uint8_t *)0x9340)      /* plotSScreen */
#define OUT    ((char *)0x86EC)         /* saveSScreen: the solution text */
#define OUTMAX 760
#define COLS   24
#define ROWS   9
#define MAXIN  150
#define ANY    (-1)

static const char *const topic_name[SE_NTOPIC] = {
    "Linear equations", "Inequalities", "Systems (2 eq)", "Slope & lines", "Expand",
    "Factoring", "Quadratics", "Exponents & logs", "Functions",
    "Pythagorean thm", "Area & perimeter", "Volume & surface", "Distance & midpt",
    "Angles & polygons", "Similar figures",
    "Right-tri trig", "Unit circle", "Sequences", "Law sin/cos", "Vectors",
    "Limits", "Derivatives", "Integrals", "Tangent lines",
    "Mean/median/mode", "Std dev & z", "Probability"};
static const char *const topic_hint[SE_NTOPIC] = {
    "3x-7=11", "2x+5<13", "2x+y=7,x-y=2", "(1,2),(3,8)", "(x+3)(x-5)",
    "x^2+5x+6", "x^2-5x+6=0", "2^x=32", "f(x)=2x+1,f(3)",
    "a=3,b=4", "circle r=5", "cylinder r=2,h=5", "(1,2),(4,6)",
    "hexagon interior", "3:5, side 12",
    "opp 3, hyp 5, sin", "sin(150)", "3,7,11,... 20th", "a=7,A=40,B=60",
    "<3,4>+<1,-2>", "lim x->2 (x^2-4)/(x-2)", "d/dx x^3+2x", "int 2x+3 dx",
    "y=x^2 at x=3", "2,4,4,5,7", "mean 70, sd 5, x=80", "P(2 heads in 3)"};

static char input[MAXIN + 1], stripped[MAXIN + 1];
static int in_len, have_cls, out_len, prefill_n, prefill_total, stopped;
static keystate ks;

/* ---- drawing ------------------------------------------------------------------------ */
static void clr(void) { memset(SCR, 0, 768); }

/* (written plainly: zsdcc miscompiled the obvious nested loop with uint8_t counters) */
static void glyph(uint8_t x, uint8_t y, uint8_t c) {
    const uint8_t *g;
    uint8_t *row;
    int i, r;
    if (c >= 0x80 && c <= 0x89) g = font35 + 3 * (95 + c - 0x80);
    else if (c >= 32 && c < 127) g = font35 + 3 * (c - 32);
    else g = font35 + 3 * ('?' - 32);
    for (i = 0; i < 3; i++) {
        int xx = x + i;
        uint8_t mask = (uint8_t)(0x80 >> (xx & 7)), b = g[i];
        row = SCR + y * 12 + (xx >> 3);
        for (r = 0; r < 5; r++) {
            if (b & 1) *row |= mask;
            b >>= 1;
            row += 12;
        }
    }
}

static void puts_xy(uint8_t x, uint8_t y, const char *s) {
    while (*s && x <= 92) {
        glyph(x, y, (uint8_t)*s++);
        x += 4;
    }
}

static void row_text(uint8_t row, const char *s) { puts_xy(0, (uint8_t)(8 + 6 * row), s); }

static void invert(uint8_t y0, uint8_t y1) {
    uint8_t y, b;
    for (y = y0; y <= y1; y++)
        for (b = 0; b < 12; b++) SCR[y * 12 + b] ^= 0xFF;
}

static void title(const char *s) {
    clr();
    puts_xy(1, 1, s);
    invert(0, 6);
}

static void hilite(uint8_t row) { invert((uint8_t)(7 + 6 * row), (uint8_t)(13 + 6 * row)); }

static uint8_t wait_key(void) {
    uint8_t k;
    lcd_update();
    while (!(k = os_GetCSC())) {
    }
    return k;
}

static void message(const char *t, const char *l1, const char *l2, const char *l3) {
    title(t);
    row_text(1, l1);
    row_text(2, l2);
    row_text(3, l3);
    row_text(8, "press any key");
    wait_key();
}

/* ---- menus -------------------------------------------------------------------------- */
/* returns the chosen index or -1 (CLEAR) */
static int list_menu(const char *t, const char *const *items, int n, int sel) {
    int top = 0;
    for (;;) {
        int i;
        uint8_t k;
        if (sel < top) top = sel;
        if (sel >= top + ROWS) top = sel - ROWS + 1;
        title(t);
        for (i = 0; i < ROWS && top + i < n; i++) row_text((uint8_t)i, items[top + i]);
        hilite((uint8_t)(sel - top));
        k = wait_key();
        if (k == sk_Clear) return -1;
        if (k == sk_Enter || k == sk_2nd) return sel;
        if (k == sk_Up) sel = sel ? sel - 1 : n - 1;
        if (k == sk_Down) sel = sel < n - 1 ? sel + 1 : 0;
        {   /* number keys pick directly (their key codes are not in order) */
            static const uint8_t num[9] = {sk_1, sk_2, sk_3, sk_4, sk_5, sk_6, sk_7, sk_8, sk_9};
            for (i = 0; i < 9 && top + i < n; i++)
                if (k == num[i]) return top + i;
        }
    }
}

/* ---- the problem editor ------------------------------------------------------------- */
/* MATH: every symbol the model knows plus common words, 4 to a row (arrows, ENTER) */
static const char *const symbols[] = {
    "=", ",", "(", ")",        "+", "-", "*", "/",
    "^", ".", "<", ">",        "\x87", "\x88", "\x86", "\x85",
    "\x80", "\x83(", "\x84", "\x81",   "\x82", "!", "%", "|",
    ":", "?", "'", "\x89",     "^2", "x=", "y=", "f(x)=",
    "log(", "ln(", "sin(", "cos(",     "tan(", "inf", "deg ", "mean=",
    "sd=", "opp=", "adj=", "hyp=",     "ncr ", "npr ", "P(", "space"};
#define NSYM ((int)(sizeof symbols / sizeof symbols[0]))

static const char *symbol_picker(int start) {
    int sel = start, top = 0;
    for (;;) {
        int r, c;
        uint8_t k;
        if (sel / 4 < top) top = sel / 4;
        if (sel / 4 >= top + 8) top = sel / 4 - 7;
        title("Symbols");
        for (r = 0; r < 8 && (top + r) * 4 < NSYM; r++)
            for (c = 0; c < 4 && (top + r) * 4 + c < NSYM; c++)
                puts_xy((uint8_t)(1 + 24 * c), (uint8_t)(8 + 6 * r), symbols[(top + r) * 4 + c]);
        r = sel / 4 - top;
        c = sel % 4;
        {   /* highlight the chosen cell */
            uint8_t y, x;
            for (y = (uint8_t)(7 + 6 * r); y <= (uint8_t)(13 + 6 * r); y++)
                for (x = (uint8_t)(24 * c); x < (uint8_t)(24 * c + 24); x++)
                    SCR[y * 12 + (x >> 3)] ^= (uint8_t)(0x80 >> (x & 7));
        }
        row_text(8, "arrows+ENTER  CLEAR=back");
        k = wait_key();
        if (k == sk_Clear || k == sk_Math) return 0;
        if (k == sk_Enter || k == sk_2nd) return symbols[sel][0] == 's' && symbols[sel][1] == 'p' ? " " : symbols[sel];
        if (k == sk_Left && sel > 0) sel--;
        if (k == sk_Right && sel < NSYM - 1) sel++;
        if (k == sk_Up) sel = sel >= 4 ? sel - 4 : sel;
        if (k == sk_Down) sel = sel + 4 < NSYM ? sel + 4 : sel;
    }
}

static void ins(const char *t) {
    while (*t && in_len < MAXIN) {
        if (se_char_ok((uint8_t)*t)) input[in_len++] = *t;
        t++;
    }
    input[in_len] = 0;
}

/* wrap text into rows of COLS starting at screen row r0, at most nrows; returns rows used */
static int draw_wrapped(const char *s, int len, int r0, int nrows, int skip) {
    int row = 0, col = 0, i;
    char line[COLS + 1];
    for (i = 0; i <= len; i++) {
        char c = i < len ? s[i] : '\n';
        if (c != '\n') line[col++] = c;
        if (c == '\n' || col == COLS) {
            line[col] = 0;
            if (row >= skip && row - skip < nrows) row_text((uint8_t)(r0 + row - skip), line);
            row++;
            col = 0;
        }
    }
    return row;
}

/* 1 = solve, 0 = back */
static int edit_problem(int topic) {
    key_reset(&ks, 1);
    for (;;) {
        uint8_t k;
        const char *t;
        int rows;
        title(topic == ANY ? "Ask anything" : topic_name[topic]);
        rows = draw_wrapped(input, in_len, 0, 6, 0);
        if (rows > 6) rows = 6;
        /* cursor */
        {
            int r = in_len / COLS, c = in_len % COLS;
            if (r < 6) {
                uint8_t x = (uint8_t)(4 * c), y = (uint8_t)(8 + 6 * r + 5), i;
                for (i = 0; i < 3; i++) SCR[y * 12 + ((x + i) >> 3)] |= (uint8_t)(0x80 >> ((x + i) & 7));
            }
        }
        if (!in_len) row_text(1, topic == ANY ? "type any problem" : topic_hint[topic]);
        row_text(7, ks.mode == M_2ND ? "[2nd]" : ks.mode == M_LOCK ? "[abc] ALPHA:123" : ks.mode == M_ALPHA ? "[a]" : "[123] ALPHA:abc");
        row_text(8, "ENTER=solve  Y=:symbols");
        k = wait_key();
        if (k == sk_Enter) {
            if (in_len) return 1;
            continue;
        }
        if (k == sk_Clear) {
            if (!in_len) return 0;
            in_len = 0;
            input[0] = 0;
            continue;
        }
        if (k == sk_Del) {
            if (in_len) input[--in_len] = 0;
            continue;
        }
        if (k >= 0x31 && k <= 0x35) {     /* the top row (Y= ... GRAPH): symbols in any mode */
            const char *s = symbol_picker(0);
            if (s) ins(s);
            continue;
        }
        switch (key_text(k, &ks, &t)) {
            case K_TEXT: ins(t); break;
            case K_SYMBOLS:
            case K_SYMBOLS_CMP: {
                const char *s = symbol_picker(ks.mode == M_2ND ? 10 : 0);
                if (s) ins(s);
            } break;
        }
    }
}

/* ---- solving ------------------------------------------------------------------------ */
static void out_put(const char *s, int n) {
    while (n-- > 0 && out_len < OUTMAX) OUT[out_len++] = *s++;
}

static void draw_out(int scroll, const char *status) {
    int rows = draw_wrapped(OUT, out_len, 0, 0, 0);     /* count only */
    if (scroll < 0) scroll = rows > ROWS ? rows - ROWS : 0;
    title(status);
    draw_wrapped(OUT, out_len, 0, ROWS, scroll);
    lcd_update();
}

int se_emit(int ev, const char *text, int n, int aux) {
    uint8_t k = os_GetCSC();
    if (k == sk_Clear) {
        stopped = 1;
        return 1;
    }
    switch (ev) {
        case EV_PREFILL: {
            char s[COLS + 1];
            int pct = aux ? n * 100 / aux : 0;
            prefill_n = n;
            prefill_total = aux;
            strcpy(s, "Reading the problem ");
            s[20] = (char)('0' + pct / 10 % 10);
            s[21] = (char)('0' + pct % 10);
            s[22] = '%';
            s[23] = 0;
            if (pct >= 100) strcpy(s, "Thinking...");
            draw_out(-1, s);
            return 0;
        }
        case EV_TEXT:
        case EV_EXPR: out_put(text, n); break;
        case EV_RESULT:
            out_put("=", 1);
            out_put(text, n);
            break;
        default: break;
    }
    draw_out(-1, "Solving  (CLEAR stops)");
    return 0;
}

static void solve(int topic, const char *prompt) {
    int scroll = -1, rows;
    out_len = 0;
    stopped = 0;
    se_generate((uint8_t)topic, prompt);
    rows = draw_wrapped(OUT, out_len, 0, 0, 0);
    scroll = rows > ROWS ? rows - ROWS : 0;
    for (;;) {
        uint8_t k;
        draw_out(scroll, stopped ? "Stopped" : topic_name[topic]);
        k = wait_key();
        if (k == sk_Up && scroll > 0) scroll--;
        if (k == sk_Down && scroll < rows - ROWS) scroll++;
        if (k == sk_Clear || k == sk_Enter) return;
    }
}

/* Ask anything: confirm the classifier's guess (top 3) */
static int pick_topic(void) {
    int top[3], pct[3], i;
    const char *items[3];
    char lines[3][COLS + 1];
    title("Working out the topic");
    lcd_update();
    cls_top3(input, (uint16_t *)se_calc_ram(), top, pct);
    for (i = 0; i < 3; i++) {
        int p = pct[i];
        strncpy(lines[i], topic_name[top[i]], 18);
        lines[i][18] = 0;
        {
            int l = (int)strlen(lines[i]);
            lines[i][l++] = ' ';
            if (p >= 100) lines[i][l++] = '1';
            if (p >= 10) lines[i][l++] = (char)('0' + p / 10 % 10);
            lines[i][l++] = (char)('0' + p % 10);
            lines[i][l++] = '%';
            lines[i][l] = 0;
        }
        items[i] = lines[i];
    }
    i = list_menu("Topic?", items, 3, 0);
    return i < 0 ? -1 : top[i];
}

static void run_topic(int topic) {
    in_len = 0;
    input[0] = 0;
    for (;;) {
        int t = topic;
        if (!edit_problem(topic)) return;
        if (topic == ANY) {
            t = pick_topic();
            if (t < 0) continue;
            cls_strip(input, stripped, sizeof stripped);
            solve(t, stripped);
        } else {
            solve(t, input);
        }
    }
}

static void about(void) {
    title("PicoLLM Silver");
    row_text(0, "A tiny language model");
    row_text(1, "that solves math step");
    row_text(2, "by step, with exact");
    row_text(3, "arithmetic from its own");
    row_text(4, "calculator tool.");
    row_text(6, "Slow on purpose: about");
    row_text(7, "3 s a token at 15 MHz.");
    row_text(8, "github.com/deeluss/picollm");
    wait_key();
}

static const char *const menu[4] = {"1 Ask anything", "2 Choose a topic", "3 About", "  Quit"};

static void app(void) {
    int sel = 0, r;
    title("PicoLLM Silver");
    row_text(1, "Loading...");
    lcd_update();
    far_install();
    se_platform_init();
    r = se_find_model();
    if (r) {
        message("Model not found", "Send PSIL0-PSIL4 to", "Archive with TI Connect.", "");
        return;
    }
    if (se_init()) {
        message("Model damaged", "Send PSIL0-PSIL4 again.", "", "");
        return;
    }
    have_cls = cls_init() == 0;
    for (;;) {
        sel = list_menu("PicoLLM Silver", menu, 4, sel);
        if (sel < 0 || sel == 3) return;
        if (sel == 0) {
            if (!have_cls) {
                message("Ask anything", "Send PICOC to Archive", "to use Ask anything.", "");
                continue;
            }
            run_topic(ANY);
        } else if (sel == 1) {
            int t = 0;
            for (;;) {
                t = list_menu("Choose a topic", topic_name, SE_NTOPIC, t);
                if (t < 0) break;
                run_topic(t);
            }
        } else {
            about();
        }
    }
}

int main(void) {
    cpu_fast(1);
    if (!ram_insert(SE_BLOCK)) {
        char need[COLS + 1];
        uint16_t kb = (uint16_t)((SE_BLOCK + 1023u) / 1024u);
        strcpy(need, "PicoLLM Silver needs");
        title("Not enough RAM");
        row_text(1, need);
        need[0] = (char)('0' + kb / 10);
        need[1] = (char)('0' + kb % 10);
        strcpy(need + 2, " KB of free RAM.");
        row_text(2, need);
        row_text(3, "Archive or delete");
        row_text(4, "programs and lists.");
        row_text(8, "press any key");
        wait_key();
        return 0;
    }
    run_on_stack(app, STACK_TOP);
    ram_delete(SE_BLOCK);
    return 0;
}
