/* picoLLM -- a tiny step-by-step math model for the TI-84 Plus CE.
 *
 * Home: Ask anything, or a topic group -> topic.  ASK -> THINKING -> ANSWER
 * (-> GRAPH).  HELP and INFO screens hold the key guide and the model stats.
 * Files (archived AppVars): PICOM + PICOW0..7 (model), PICOC (topic classifier). */
#include <fileioc.h>
#include <graphx.h>
#include <stdint.h>
#include <string.h>
#include <time.h>

#include "charset.h"
#include "classify.h"
#include "engine.h"
#include "graph.h"
#include "input.h"
#include "keys.h"
#include "ui.h"

#define ANY -1   /* "Ask anything" pseudo-topic */

/* ---- topics -------------------------------------------------------------------------- */
static const char *const groups[6] = {"Ask anything", "Algebra", "Geometry", "Precalc & Trig",
                                      "Calculus", "Statistics"};
static const char *const group_caps[6] = {"", "ALGEBRA", "GEOMETRY", "PRECALC", "CALCULUS", "STATS"};
static const uint8_t group_first[6] = {0, 9, 15, 20, 24, 27};
static const char *const topic_name[PICO_NTOPIC] = {
    "Linear equations", "Inequalities", "Systems (2 eq)", "Slope & lines", "Expand",
    "Factoring", "Quadratics", "Exponents & logs", "Functions",
    "Pythagorean thm", "Area & perimeter", "Volume & surface", "Distance & midpt",
    "Angles & polygons", "Similar figures",
    "Right-tri trig", "Unit circle", "Sequences", "Law sin/cos", "Vectors",
    "Limits", "Derivatives", "Integrals", "Tangent lines",
    "Mean/median/mode", "Std dev & z", "Probability",
};
static const char *const topic_hint[PICO_NTOPIC] = {
    "3x-7=11", "2x+5<13", "2x+y=7,x-y=2", "(1,2),(3,8)", "(x+3)(x-5)",
    "x^2+5x+6", "x^2-5x+6=0", "2^x=32", "f(x)=2x+1,f(3)",
    "a=3,b=4", "circle r=5", "cylinder r=2,h=5", "(1,2),(4,6)",
    "triangle 50,60", "3/5=x/20",
    "a=30,hyp=10,opp=?", "cos(135)", "2,5,8,a20", "a=5,b=7,c=60\x84,find side c", "|(3,4)|",
    "x=2,(x^2-4)/(x-2)", "3x^4-2x^2+5x", "3x^2+2x,0,2", "x^2-3x,x=2",
    "2,4,4,5,7", "x=85,mean=70,sd=10", "ncr 10,3",
};
static const char *const any_examples[] = {
    "derivative of 3x^4-2x^2", "factor x^2+5x+6", "solve 2x+5<13", "area of circle r=5",
    "distance between (1,2),(4,6)", "integrate 3x^2+2x,0,2", "mean of 2,4,4,5,7", "sin(30)",
};
#define N_ANY_EX 8

static int have_classifier;
static unsigned long last_tenths;     /* seconds per token of the last solve, x10 */

/* ---- generic numbered list --------------------------------------------------------------- */
/* returns item index, or -1 back, or 100+slot for other buttons */
static int list_menu(const char *left, const char *right, const char *const *items, int n, int sel,
                     const char *const *hints, const char *b2, const char *b3, const char *b4,
                     const char *back) {
    static const uint8_t nums[9] = {sk_1, sk_2, sk_3, sk_4, sk_5, sk_6, sk_7, sk_8, sk_9};
    int step = n > 6 ? 16 : 22;
    ui_focus_clear();
    for (;;) {
        int i, r;
        uint8_t k;
        ui_title(left, right);
        for (i = 0; i < n; i++) {
            char line[24];
            int y = 34 + i * step;
            line[0] = (char)('1' + i);
            line[1] = ' ';
            line[2] = ' ';
            strcpy(line + 3, items[i]);
            if (i == sel && ui_focused() < 0) {
                gfx_SetColor(C_INK);
                gfx_FillRectangle_NoClip(6, y - 4, 308, step - 4 > 14 ? 17 : 14);
                ui_bold(line, 14, y, C_LCD);
            } else {
                ui_text(line, 14, y, i == sel ? C_ACCENT : C_INK);
            }
        }
        if (hints) {
            ui_text("e.g.", 14, 192, C_DIM);
            ui_bold(hints[sel], 54, 192, C_INK);
        }
        ui_softkeys("OPEN", b2, b3, b4, back);
        k = ui_wait_key();
        r = ui_soft_handle(k);
        if (r == 0) return sel;
        if (r == 4) return -1;
        if (r >= 1 && r <= 3) return 100 + r;
        if (r == UI_EAT || r == UI_LEAVE) continue;
        switch (k) {
            case sk_Up: sel = sel ? sel - 1 : n - 1; break;
            case sk_Down:
                if (sel + 1 < n) sel++;
                else ui_focus_first();
                break;
            case sk_Enter: case sk_Right: return sel;
            case sk_Clear: case sk_Left: case sk_Mode: return -1;
            default:
                for (i = 0; i < 9 && i < n; i++)
                    if (k == nums[i]) return i;
        }
    }
}

/* ---- HELP and INFO -------------------------------------------------------------------- */
void help_screen(void);   /* help.c */

static void info_screen(void) {
    static const char *const rows[][2] = {
        {"parameters", "492,672"}, {"layers", "4 x 128 wide"}, {"attention", "4 heads, 1 kv"},
        {"vocabulary", "256 tokens"}, {"context", "256 tokens"}, {"weights", "int8, 506 KB"},
        {"topics", "27 + Ask anything"}, {"PC test", "2,698 / 2,700"},
    };
    int i, y = 32;
    char b[24];
    ui_title("INFO", "the model");
    for (i = 0; i < 8; i++, y += 17) {
        ui_text(rows[i][0], 12, y, C_DIM);
        ui_bold(rows[i][1], 130, y, C_INK);
    }
    ui_meter(130, y, 170, 4, 999, 1000);
    y += 12;
    ui_text("last speed", 12, y, C_DIM);
    if (last_tenths) {
        ui_tenths(b, last_tenths);
        strcat(b, " s/token");
        ui_bold(b, 130, y, C_INK);
    } else {
        ui_text("solve something!", 130, y, C_DIM);
    }
    ui_focus_clear();
    ui_softkeys(0, 0, 0, 0, "BACK");
    for (;;) {
        uint8_t k = ui_wait_key();
        if (ui_soft_handle(k) == 4 || k == sk_Clear || k == sk_Enter || k == sk_Mode) return;
    }
}

/* ---- settings (saved in the PICOSET AppVar) --------------------------------------------------- */
static uint8_t set_alpha_lock;

static void settings_load(void) {
    uint8_t h = ti_Open("PICOSET", "r"), b[4] = {0, 0, 0, 0};
    if (!h) return;
    ti_Read(b, 1, 4, h);
    ti_Close(h);
    if (b[0] == 1) set_alpha_lock = b[1] ? 1 : 0;
}

static void settings_save(void) {
    uint8_t h = ti_Open("PICOSET", "w"), b[4];
    if (!h) return;
    b[0] = 1;
    b[1] = set_alpha_lock;
    b[2] = b[3] = 0;
    ti_Write(b, 1, 4, h);
    ti_Close(h);
}

static void settings_screen(void) {
    ui_focus_clear();
    for (;;) {
        uint8_t k;
        int r;
        ui_title("SETTINGS", 0);
        gfx_SetColor(C_INK);
        gfx_FillRectangle_NoClip(6, 34, 308, 44);
        ui_bold("1  Alpha lock", 14, 40, C_LCD);
        ui_text("type letters first", 38, 56, C_FAINT);
        /* the switch */
        gfx_SetColor(C_LCD);
        gfx_FillRectangle_NoClip(246, 42, 56, 20);
        gfx_SetColor(set_alpha_lock ? C_ACCENT : C_DIM);
        gfx_FillRectangle_NoClip(set_alpha_lock ? 276 : 248, 44, 24, 16);
        ui_bold(set_alpha_lock ? "ON" : "OFF", set_alpha_lock ? 252 : 274, 48, C_INK);
        ui_text("When ON, the keys type letters as", 12, 96, C_DIM);
        ui_text("soon as you start, and alpha", 12, 108, C_DIM);
        ui_text("switches between ABC and 123.", 12, 120, C_DIM);
        ui_text("The title bar shows which is on.", 12, 132, C_DIM);
        ui_text("When OFF: alpha = one letter,", 12, 152, C_DIM);
        ui_text("2nd alpha = lock (like the TI).", 12, 164, C_DIM);
        ui_softkeys("SWITCH", 0, 0, 0, "BACK");
        k = ui_wait_key();
        r = ui_soft_handle(k);
        if (r == 4 || k == sk_Clear || k == sk_Mode) return;
        if (r == 0 || k == sk_Enter || k == sk_1 || k == sk_Left || k == sk_Right) {
            set_alpha_lock = !set_alpha_lock;
            settings_save();
        }
    }
}

/* ---- symbol picker ------------------------------------------------------------------------- */
static const char *symb_picker(int start) {
    static const char *const sy[] = {"=", "<", ">", "\x87", "\x88", "\x80", "\x83(", "^", "\x84", "|",
                                     "!", "(", ")", ",", "\x81", "e", "?", ":"};
    static const char *const shown[] = {"=", "<", ">", "\x87", "\x88", "\x80", "\x83", "^", "\x84", "|",
                                        "!", "(", ")", ",", "\x81", "e", "?", ":"};
    const int n = 18;
    int sel = start;
    for (;;) {
        int i;
        uint8_t k;
        gfx_SetColor(C_INK);
        gfx_FillRectangle_NoClip(6, 112, 308, 70);
        gfx_SetColor(C_LCD);
        gfx_FillRectangle_NoClip(8, 114, 304, 66);
        ui_bold("SYMBOLS", 14, 119, C_INK);
        ui_text("arrows, enter", 202, 119, C_DIM);
        for (i = 0; i < n; i++) {
            int x = 20 + (i % 9) * 32, y = 138 + (i / 9) * 20;
            gfx_SetColor(i == sel ? C_INK : C_FAINT);
            if (i == sel) gfx_FillRectangle_NoClip(x - 6, y - 4, 20, 16);
            else gfx_Rectangle_NoClip(x - 6, y - 4, 20, 16);
            ui_bold(shown[i], x, y, i == sel ? C_LCD : C_INK);
        }
        k = ui_wait_key();
        if (k == sk_Left) sel = sel ? sel - 1 : n - 1;
        else if (k == sk_Right) sel = sel + 1 < n ? sel + 1 : 0;
        else if (k == sk_Up || k == sk_Down) sel = (sel + 9) % n;
        else if (k == sk_Enter || k == sk_Math) return sy[sel];
        else if (k == sk_Clear || k == sk_Mode) return 0;
    }
}

/* ---- ASK ------------------------------------------------------------------------------------- */
#define MAXIN 105
#define IN_X0 26
#define IN_COLS 35
static char input[MAXIN + 1];
static int in_len, in_cur;
static int any_ex;

static void ins(const char *s) {
    int n = (int)strlen(s), i;
    for (i = 0; i < n; i++)
        if (!pico_char_ok((uint8_t)s[i])) return;
    if (in_len + n > MAXIN) return;
    memmove(input + in_cur + n, input + in_cur, (size_t)(in_len - in_cur + 1));
    memcpy(input + in_cur, s, (size_t)n);
    in_len += n;
    in_cur += n;
}

static void set_input(const char *s) {
    in_len = in_cur = 0;
    input[0] = 0;
    ins(s);
}

static void draw_ask(int topic, const keystate *ks) {
    const char *mtxt = 0;
    int i, x = IN_X0, y = 34;
    char cnt[12];
    if (ks->mode == M_2ND) mtxt = "2ND";
    else if (ks->mode == M_ALPHA) mtxt = "alpha";
    else if (ks->lock_pref) mtxt = ks->mode == M_LOCK ? "ABC" : "123";
    else if (ks->mode == M_LOCK) mtxt = "A-LOCK";
    ui_title(topic == ANY ? "ASK ANYTHING" : "ASK", mtxt);
    if (!mtxt) {
        ui_num(cnt, (unsigned long)in_len);
        strcat(cnt, "/105");
        ui_text(cnt, 311 - ui_w(cnt), 7, C_FAINT);
    }
    ui_bold(">", 10, y, C_INK);
    for (i = 0; i <= in_len; i++) {
        int cur = i == in_cur && ui_focused() < 0;
        if (cur) {
            gfx_SetColor(C_INK);
            gfx_FillRectangle_NoClip(x, y - 1, 8, 10);
        }
        if (i < in_len) {
            gfx_SetTextFGColor(cur ? C_LCD : C_INK);
            gfx_SetTextXY(x, y);
            gfx_PrintChar(input[i]);
        }
        x += 8;
        if ((i + 1) % IN_COLS == 0) { x = IN_X0; y += 14; }
    }
    gfx_SetColor(C_FAINT);
    gfx_FillRectangle_NoClip(10, 168, 300, 1);
    ui_text(topic == ANY ? "anything" : topic_name[topic], 14, 176, C_DIM);
    ui_text("e.g.", 14, 192, C_DIM);
    ui_bold(topic == ANY ? any_examples[any_ex] : topic_hint[topic], 54, 192, C_INK);
    ui_softkeys("SEND", "EXAMPLE", 0, "HELP", "BACK");
}

/* returns 1 to solve, 0 to go back */
static int edit_problem(int topic) {
    keystate ks;
    key_reset(&ks, set_alpha_lock);
    ui_focus_clear();
    for (;;) {
        uint8_t k;
        int r;
        const char *t;
        draw_ask(topic, &ks);
        k = ui_wait_key();
        r = ui_soft_handle(k);
        if (r == 0) { if (in_len) return 1; continue; }
        if (r == 1) {
            if (topic == ANY) {
                set_input(any_examples[any_ex]);
                any_ex = (any_ex + 1) % N_ANY_EX;
            } else {
                set_input(topic_hint[topic]);
            }
            continue;
        }
        if (r == 3) { help_screen(); continue; }
        if (r == 4) return 0;
        if (r == UI_EAT || r == UI_LEAVE) continue;
        if (k == sk_Enter) { if (in_len) return 1; continue; }
        if (k == sk_Clear) {
            if (!in_len) return 0;
            set_input("");
            continue;
        }
        if (k == sk_Mode && ks.mode == M_2ND) return 0;
        if (k == sk_Left) { if (in_cur) in_cur--; continue; }
        if (k == sk_Right) { if (in_cur < in_len) in_cur++; continue; }
        if (k == sk_Up) { in_cur = in_cur >= IN_COLS ? in_cur - IN_COLS : 0; continue; }
        if (k == sk_Down) {
            if (in_cur + IN_COLS <= in_len) in_cur += IN_COLS;
            else ui_focus_first();
            continue;
        }
        if (k == sk_Del) {
            if (in_cur < in_len) {
                memmove(input + in_cur, input + in_cur + 1, (size_t)(in_len - in_cur));
                in_len--;
            } else if (in_cur) {
                in_cur--;
                in_len--;
                input[in_len] = 0;
            }
            continue;
        }
        switch (key_text(k, &ks, &t)) {
            case K_TEXT: ins(t); break;
            case K_SYMBOLS: { const char *s = symb_picker(0); if (s) ins(s); } break;
            case K_SYMBOLS_CMP: { const char *s = symb_picker(1); if (s) ins(s); } break;
        }
    }
}

/* ---- Ask anything: confirm the topic ------------------------------------------------------- */
static int pick_topic(void) {
    int top[3], pct[3], sel = 0;
    cls_top3(input, top, pct);
    ui_focus_clear();
    for (;;) {
        int i, r;
        uint8_t k;
        ui_title("TOPIC?", "Ask anything");
        ui_text(">", 10, 32, C_DIM);
        {
            char shown[37];
            strncpy(shown, input, 35);
            shown[35] = 0;
            ui_text(shown, 26, 32, C_DIM);
        }
        ui_bold("Looks like:", 12, 56, C_INK);
        for (i = 0; i < 3; i++) {
            char p[8];
            int y = 80 + i * 34;
            if (i == sel && ui_focused() < 0) {
                gfx_SetColor(C_INK);
                gfx_FillRectangle_NoClip(6, y - 6, 308, 28);
                ui_bold(topic_name[top[i]], 16, y, C_LCD);
            } else {
                ui_bold(topic_name[top[i]], 16, y, C_INK);
            }
            ui_meter(16, y + 12, 200, 4, pct[i], 100);
            ui_num(p, (unsigned long)pct[i]);
            strcat(p, "%");
            ui_text(p, 228, y + 8, i == sel && ui_focused() < 0 ? C_LCD : C_DIM);
        }
        ui_softkeys("SOLVE", 0, 0, 0, "BACK");
        k = ui_wait_key();
        r = ui_soft_handle(k);
        if (r == 0) return top[sel];
        if (r == 4) return -1;
        if (r == UI_EAT || r == UI_LEAVE) continue;
        if (k == sk_Up) sel = sel ? sel - 1 : 2;
        else if (k == sk_Down) { if (sel < 2) sel++; else ui_focus_first(); }
        else if (k == sk_Enter) return top[sel];
        else if (k == sk_1 || k == sk_2 || k == sk_3) return top[k == sk_1 ? 0 : k == sk_2 ? 1 : 2];
        else if (k == sk_Clear || k == sk_Mode) return -1;
    }
}

/* ---- THINKING / ANSWER ------------------------------------------------------------------ */
#define TX0 10
#define TX1 310
#define TY0 66
#define TY1 207
#define LH  12
#define SPARK 32

static int cx, cy, ntok, ncalls, stopped, in_ans, ans_len, cursor_on;
static char tail[5], ans[64];
static clock_t t_start, t_gen, t_last;
static uint16_t spark[SPARK];
static int nspark;
static const char *solve_text;   /* what the model actually sees */

static void cursor(int on) {
    gfx_SetColor(on ? C_INK : C_LCD);
    gfx_FillRectangle_NoClip(cx, cy - 1, 8, 10);
    cursor_on = on;
}

static void scroll_if_needed(int need) {
    while (cy + need > TY1) {
        gfx_SetClipRegion(0, TY0, 320, TY1);
        gfx_ShiftUp(LH);
        gfx_SetClipRegion(0, 0, 320, 240);
        cy -= LH;
    }
}

static void newline(void) {
    cx = TX0;
    cy += LH;
    scroll_if_needed(LH);
}

static void put_char(char c, uint8_t color) {
    memmove(tail, tail + 1, 4);
    tail[4] = c;
    if (in_ans) {
        if (c != '\n' && ans_len < (int)sizeof ans - 1) ans[ans_len++] = c;
        return;
    }
    if (c == '\n') { newline(); return; }
    if (cx + 8 > TX1) newline();
    gfx_SetTextFGColor(color);
    gfx_SetTextXY(cx, cy);
    gfx_PrintChar(c);
    cx += 8;
    if (!memcmp(tail, "ans: ", 5) && cx >= TX0 + 40) {
        gfx_SetColor(C_LCD);
        gfx_FillRectangle_NoClip(cx - 40, cy - 1, 40, 10);
        cx -= 40;
        in_ans = 1;
        ans_len = 0;
    }
}

static void draw_stats(void) {
    char b[16];
    unsigned long now = (unsigned long)clock();
    unsigned long el10 = (now - (unsigned long)t_start) * 10 / CLOCKS_PER_SEC;
    unsigned long per10 = ntok ? (now - (unsigned long)t_gen) * 10 / CLOCKS_PER_SEC / (unsigned long)ntok : 0;
    int ctx = pico_pos(), i, mx = 1;
    gfx_SetColor(C_PANEL);
    gfx_FillRectangle_NoClip(0, 38, 320, 24);
    ui_text("tok", 6, 41, C_DIM);   ui_num(b, (unsigned long)ntok);   ui_bold(b, 32, 41, C_INK);
    ui_text("tool", 64, 41, C_DIM); ui_num(b, (unsigned long)ncalls); ui_bold(b, 98, 41, C_INK);
    ui_text("s/t", 120, 41, C_DIM); ui_tenths(b, per10);              ui_bold(b, 148, 41, C_INK);
    ui_text("time", 186, 41, C_DIM);
    {
        unsigned long sec = el10 / 10;
        char *q;
        ui_num(b, sec / 60);
        q = b + strlen(b);
        *q++ = ':';
        *q++ = (char)('0' + sec % 60 / 10);
        *q++ = (char)('0' + sec % 10);
        *q = 0;
    }
    ui_bold(b, 222, 41, C_INK);
    ui_text("ctx", 6, 53, C_DIM);
    ui_meter(32, 55, 120, 4, ctx, PICO_CTX);
    ui_num(b, (unsigned long)ctx);
    strcat(b, "/256");
    ui_text(b, 158, 52, C_INK);
    for (i = 0; i < nspark; i++)
        if (spark[i] > mx) mx = spark[i];
    gfx_SetColor(C_FAINT);
    gfx_FillRectangle_NoClip(250, 49, 64, 11);
    gfx_SetColor(C_ACCENT);
    for (i = 0; i < nspark; i++) {
        int h = 1 + (int)((long)spark[i] * 10 / mx);
        gfx_FillRectangle_NoClip(250 + i * 2, 60 - h, 2, h);
    }
}

static void progress_blocks(int done, int total) {
    int i, filled = total ? 13 * done / total : 0;
    for (i = 0; i < 13; i++) {
        int x = 30 + i * 20;
        gfx_SetColor(C_INK);
        if (i < filled) {
            gfx_FillRectangle_NoClip(x, 110, 16, 10);
        } else {
            gfx_Rectangle_NoClip(x, 110, 16, 10);
            gfx_SetColor(C_LCD);
            gfx_FillRectangle_NoClip(x + 1, 111, 14, 8);
        }
    }
}

static int on_event(int ev, const char *text, int n, int aux) {
    int i;
    if (cursor_on) cursor(0);
    {
        uint8_t k = os_GetCSC();
        if (k == sk_Clear || ui_soft_index(k) == 0) { stopped = 1; return 1; }
    }
    switch (ev) {
        case EV_PREFILL:
            progress_blocks(n, aux);
            if (n == aux) {
                gfx_SetColor(C_LCD);
                gfx_FillRectangle_NoClip(0, TY0 - 4, 320, TY1 - TY0 + 4);
                t_gen = t_last = clock();
            }
            draw_stats();
            return 0;
        case EV_TEXT:
        case EV_EXPR: {
            clock_t now = clock();
            unsigned long ms = (unsigned long)(now - t_last) * 1000 / CLOCKS_PER_SEC;
            t_last = now;
            if (nspark == SPARK) { memmove(spark, spark + 1, sizeof spark - sizeof spark[0]); nspark--; }
            spark[nspark++] = (uint16_t)(ms > 60000 ? 60000 : ms);
            ntok++;
            for (i = 0; i < n; i++) put_char(text[i], ev == EV_TEXT ? C_INK : C_DIM);
            break;
        }
        case EV_RESULT:
            ncalls++;
            put_char('=', C_DIM);
            for (i = 0; i < n; i++) put_char(text[i], C_ACCENT);
            break;
        default: break;
    }
    draw_stats();
    if (!in_ans) cursor(1);
    return 0;
}

static void draw_answer_box(void) {
    int scale, w, h, lines, i;
    ans[ans_len] = 0;
    if (!ans_len) return;
    scale = ans_len * 16 <= 280 ? 2 : 1;
    lines = scale == 2 ? 1 : (ans_len + 34) / 35;
    w = (lines > 1 ? 35 : ans_len) * 8 * scale + 16;
    h = lines * 8 * scale + (lines - 1) * 4 + 12;
    if (cx != TX0) newline();
    cy += 4;
    scroll_if_needed(h + 2);
    gfx_SetColor(C_INK);
    gfx_Rectangle_NoClip(TX0, cy - 2, w, h);
    gfx_Rectangle_NoClip(TX0 + 1, cy - 1, w - 2, h - 2);
    if (scale == 2) {
        gfx_SetTextScale(2, 2);
        ui_bold(ans, TX0 + 8, cy + 4, C_INK);
        gfx_SetTextScale(1, 1);
        return;
    }
    for (i = 0; i < lines; i++) {
        char part[36];
        int len = ans_len - i * 35 < 35 ? ans_len - i * 35 : 35;
        memcpy(part, ans + i * 35, (size_t)len);
        part[len] = 0;
        ui_bold(part, TX0 + 8, cy + 4 + i * 12, C_INK);
    }
}

static void prompt_line(int y, uint8_t color) {
    int i, n = (int)strlen(solve_text);
    ui_text(">", 10, y, color);
    gfx_SetTextFGColor(color);
    gfx_SetTextXY(26, y);
    for (i = 0; i < n && i < 34; i++) gfx_PrintChar(solve_text[i]);
    if (n > 34) ui_text("..", 298, y, color);
}

static void answer_buttons(int can_graph) {
    ui_softkeys("NEW", "EDIT", "MENU", 0, can_graph ? "GRAPH" : 0);
}

/* returns 0 new problem, 1 edit, 2 menu */
static int solve_screen(int topic) {
    int can_graph = 0;
    ui_title("THINKING", 0);
    ui_title_right(topic_name[topic]);
    prompt_line(27, C_DIM);
    ui_text("reading the problem", 84, 92, C_DIM);
    ui_focus_clear();
    ui_softkeys("STOP", 0, 0, 0, 0);
    cx = TX0;
    cy = TY0;
    ntok = ncalls = stopped = in_ans = ans_len = cursor_on = nspark = 0;
    memset(tail, 0, sizeof tail);
    t_start = t_gen = t_last = clock();
    pico_generate((uint8_t)topic, solve_text, on_event);
    if (cursor_on) cursor(0);
    draw_stats();
    gfx_SetColor(C_INK);
    gfx_FillRectangle_NoClip(0, 0, 176, BAR_H);
    ui_bold(stopped ? "STOPPED" : "ANSWER", 8, 7, C_LCD);
    if (ntok) {
        unsigned long per10 = (unsigned long)(clock() - t_gen) * 10 / CLOCKS_PER_SEC / (unsigned long)ntok;
        if (per10) last_tenths = per10;
    }
    if (!stopped) {
        draw_answer_box();
        can_graph = graph_available(topic, solve_text, ans);
    }
    answer_buttons(can_graph);
    ui_focus_first();
    for (;;) {
        uint8_t k = ui_wait_key();
        int r = ui_soft_handle(k);
        if (r == 0) return 0;
        if (r == 1) return 1;
        if (r == 2 || k == sk_Clear || k == sk_Mode) return 2;
        if (r == 4 && can_graph) {
            graph_show(topic, solve_text, ans, topic_name[topic]);
            /* back from the graph: a short summary instead of re-running */
            ui_title("ANSWER", 0);
            ui_title_right(topic_name[topic]);
            prompt_line(27, C_DIM);
            draw_stats();
            cx = TX0;
            cy = TY0 + 8;
            draw_answer_box();
            ui_text("EDIT, then SEND, to see the steps", 14, cy + 34, C_DIM);
            answer_buttons(can_graph);
            ui_focus_first();
        }
        if (r == UI_LEAVE) ui_focus_first();
    }
}

/* ---- model loading ------------------------------------------------------------------ */
static const uint8_t *chunks[PICO_NCHUNK];

static const uint8_t *appvar(const char *name) {
    uint8_t h = ti_Open(name, "r");
    const uint8_t *p;
    if (!h) return 0;
    p = ti_GetDataPtr(h);
    ti_Close(h);
    return p;
}

static int load_model(void) {
    char name[8] = "PICOW0";
    const uint8_t *meta = appvar("PICOM");
    int i;
    if (!meta) return -1;
    for (i = 0; i < PICO_NCHUNK; i++) {
        name[5] = (char)('0' + i);
        if (!(chunks[i] = appvar(name))) return -1;
    }
    have_classifier = cls_init(appvar("PICOC")) == 0;
    /* KV cache lives in the unused second half of VRAM (8bpp mode) */
    return pico_init(meta, chunks, (uint8_t *)gfx_vram + 320 * 240);
}

static void message(const char *title, const char *l1, const char *l2, const char *l3) {
    ui_title(title, 0);
    ui_bold(l1, 10, 44, C_ERR);
    ui_text(l2, 10, 70, C_INK);
    ui_bold(l3, 10, 88, C_INK);
    ui_focus_clear();
    ui_softkeys(0, 0, 0, 0, "OK");
    ui_wait_key();
}

static void splash(void) {
    int x = (320 - (57 * 3 + 24)) / 2;
    gfx_FillScreen(C_LCD);
    gfx_SetColor(C_INK);
    gfx_FillRectangle_NoClip(0, 0, 320, 6);
    gfx_FillRectangle_NoClip(0, 234, 320, 6);
    ui_wordmark(x, 84, 3, C_INK, 1);
    ui_text("step-by-step math, grades 9-12", 40, 126, C_DIM);
    ui_text("press any key", 108, 190, C_ACCENT);
}

/* run one topic (or Ask anything): ASK -> (TOPIC?) -> THINKING -> ANSWER, until back */
static char stripped[MAXIN + 1];

static void run_topic(int topic) {
    set_input("");
    for (;;) {
        int t = topic, what;
        if (!edit_problem(topic)) return;
        if (topic == ANY) {
            t = pick_topic();
            if (t < 0) continue;
            cls_strip(input, stripped, sizeof stripped);
            solve_text = stripped;
        } else {
            solve_text = input;
        }
        what = solve_screen(t);
        if (what == 2) return;
        if (what == 0) set_input("");
        else in_cur = in_len;
    }
}

int main(void) {
    int g = 0, t;
    gfx_Begin();
    ui_init();
    settings_load();
    splash();
    if (load_model() != 0) {
        message("ERROR", "Model not found", "Send these AppVars to Archive:", "PICOM PICOW0-PICOW7 PICOC");
        gfx_End();
        return 0;
    }
    ui_wait_key();
    for (;;) {
        int r = list_menu(0, "HOME", groups, 6, g, 0, "HELP", "INFO", "SET", "QUIT");
        if (r < 0) break;
        if (r == 101) { help_screen(); continue; }
        if (r == 102) { info_screen(); continue; }
        if (r == 103) { settings_screen(); continue; }
        g = r;
        if (g == 0) {
            if (!have_classifier) {
                message("ASK ANYTHING", "PICOC not found", "Send PICOC.8xv to Archive to", "use Ask anything.");
                continue;
            }
            run_topic(ANY);
            continue;
        }
        t = 0;
        for (;;) {
            int first = group_first[g - 1], n = group_first[g] - first;
            r = list_menu(group_caps[g], "TOPIC", topic_name + first, n, t, topic_hint + first,
                          "HELP", 0, 0, "BACK");
            if (r < 0) break;
            if (r == 101) { help_screen(); continue; }
            t = r;
            run_topic(first + t);
        }
    }
    gfx_End();
    return 0;
}
