/* All longer picoLLM text.  Not compiled into the calculator app: host/mktexts.c
 * packs it into the PICOT AppVar (archived, so it costs no RAM) and writes
 * ce/src/texts.h with the index of each table.  Edit text here, then run
 * python make_texts.py. */
#include "../src/charset.h"
#include "../src/ui.h"

#define PICO_NTOPIC 27
#define PI "\x80"
#define TH "\x81"
#define SG "\x82"
#define RT "\x83"
#define DG "\x84"
#define PM "\x85"

typedef struct { const char *name, *f; } fm_t;
typedef struct { const char *what, *k1, *k2, *note; } row_t;

static const char *const T_groups[7] = {"Ask anything", "Algebra", "Geometry", "Precalc & Trig",
                                      "Calculus", "Statistics", "Formula sheet"};
static const char *const T_group_subs[7] = {"type it your way", "9 topics", "6 topics", "5 topics",
                                          "4 topics", "3 topics", "reference"};
static const char *const T_group_caps[6] = {"", "ALGEBRA", "GEOMETRY", "PRECALC", "CALCULUS", "STATS"};
static const char *const T_topic_name[27] = {
    "Linear equations", "Inequalities", "Systems (2 eq)", "Slope & lines", "Expand",
    "Factoring", "Quadratics", "Exponents & logs", "Functions",
    "Pythagorean thm", "Area & perimeter", "Volume & surface", "Distance & midpt",
    "Angles & polygons", "Similar figures",
    "Right-tri trig", "Unit circle", "Sequences", "Law sin/cos", "Vectors",
    "Limits", "Derivatives", "Integrals", "Tangent lines",
    "Mean/median/mode", "Std dev & z", "Probability",
};
static const char *const T_topic_hint[27] = {
    "3x-7=11", "2x+5<13", "2x+y=7,x-y=2", "(1,2),(3,8)", "(x+3)(x-5)",
    "x^2+5x+6", "x^2-5x+6=0", "2^x=32", "f(x)=2x+1,f(3)",
    "a=3,b=4", "circle r=5", "cylinder r=2,h=5", "(1,2),(4,6)",
    "triangle 50,60", "3/5=x/20",
    "a=30,hyp=10,opp=?", "cos(135)", "2,5,8,a20", "a=5,b=7,c=60\x84,find side c", "|(3,4)|",
    "x=2,(x^2-4)/(x-2)", "3x^4-2x^2+5x", "3x^2+2x,0,2", "x^2-3x,x=2",
    "2,4,4,5,7", "x=85,mean=70,sd=10", "ncr 10,3",
};
static const char *const T_any_examples[] = {
    "derivative of 3x^4-2x^2", "factor x^2+5x+6", "solve 2x+5<13", "area of circle r=5",
    "distance between (1,2),(4,6)", "integrate 3x^2+2x,0,2", "mean of 2,4,4,5,7", "sin(30)",
};
static const char *const T_info[][2] = {
        {"parameters", "492,672"}, {"layers", "4 x 128 wide"}, {"attention", "4 heads, 1 kv"},
        {"context", "256 tokens"}, {"weights", "int8, 506 KB"}, {"topics", "27 + Ask anything"},
        {"word problems", "98% topic in top 3"}, {"PC test", "2,700/2,700 right"},
    };
static const fm_t T_f_alg[] = {
    {"slope", "m = (y2 - y1) / (x2 - x1)"},
    {"slope-intercept form", "y = mx + b"},
    {"point-slope form", "y - y1 = m(x - x1)"},
    {"quadratic formula", "x = (-b " PM " " RT "(b" G_SQ "-4ac)) / 2a"},
    {"discriminant b" G_SQ "-4ac", ">0: two roots  =0: one  <0: none"},
    {"vertex of ax" G_SQ "+bx+c", "x = -b/2a, then y = f(x)"},
    {"difference of squares", "a" G_SQ " - b" G_SQ " = (a + b)(a - b)"},
    {"perfect square", "(a + b)" G_SQ " = a" G_SQ " + 2ab + b" G_SQ},
    {"exponent rules", "a^m" G_DOT "a^n = a^(m+n)   (a^m)^n = a^mn"},
    {"negative and zero powers", "a^-n = 1/a^n     a^0 = 1"},
    {"logarithms", "log_b(x) = y  means  b^y = x"},
    {"change of base", "log_b(x) = ln(x) / ln(b)"},
    {"compound interest", "A = P(1 + r/n)^(nt)"},
    {"continuous growth", "A = Pe^(rt)"},
};
static const fm_t T_f_geo[] = {
    {"Pythagorean theorem", "a" G_SQ " + b" G_SQ " = c" G_SQ},
    {"distance", "d = " RT "((x2-x1)" G_SQ " + (y2-y1)" G_SQ ")"},
    {"midpoint", "((x1 + x2)/2, (y1 + y2)/2)"},
    {"rectangle, square", "A = lw   P = 2l + 2w   A = s" G_SQ},
    {"triangle", "A = bh/2    angles add to 180" DG},
    {"trapezoid, parallelogram", "A = (b1 + b2)h/2    A = bh"},
    {"circle", "A = " PI "r" G_SQ "    C = 2" PI "r = " PI "d"},
    {"prism, cylinder", "V = Bh    V = " PI "r" G_SQ "h"},
    {"cylinder surface", "SA = 2" PI "r" G_SQ " + 2" PI "rh"},
    {"cone, pyramid", "V = " PI "r" G_SQ "h/3    V = Bh/3"},
    {"sphere", "V = 4" PI "r" G_CUBE "/3    SA = 4" PI "r" G_SQ},
    {"polygon angles", "sum = (n - 2)180" DG "   each = sum/n"},
    {"arc length", "s = r" TH " (radians) = 2" PI "r" G_DOT DG "/360"},
    {"similar figures", "a/b = c/d   so   ad = bc"},
};
static const fm_t T_f_trig[] = {
    {"SOH CAH TOA", "sin=opp/hyp cos=adj/hyp tan=opp/adj"},
    {"Pythagorean identity", "sin" G_SQ TH " + cos" G_SQ TH " = 1"},
    {"tangent", "tan" TH " = sin" TH " / cos" TH},
    {"degrees and radians", "rad = deg" G_DOT PI "/180   180" DG " = " PI},
    {"unit circle 30" DG ", 45" DG ", 60" DG, "(" RT "3/2,1/2) (" RT "2/2," RT "2/2) (1/2," RT "3/2)"},
    {"positive in quadrant", "I all   II sin   III tan   IV cos"},
    {"law of sines", "a/sinA = b/sinB = c/sinC"},
    {"law of cosines", "c" G_SQ " = a" G_SQ " + b" G_SQ " - 2ab" G_DOT "cosC"},
    {"triangle area", "A = ab" G_DOT "sinC / 2"},
    {"vector length, dot", "|v| = " RT "(a" G_SQ "+b" G_SQ ")    u" G_DOT "v = ac + bd"},
    {"angle between vectors", "cos" TH " = u" G_DOT "v / (|u||v|)"},
    {"arithmetic sequence", "an = a1 + (n-1)d   Sn = n(a1+an)/2"},
    {"geometric sequence", "an = a1" G_DOT "r^(n-1)"},
    {"geometric sum", "Sn = a1(1 - r^n) / (1 - r)"},
};
static const fm_t T_f_calc[] = {
    {"power rule", "d/dx x^n = nx^(n-1)"},
    {"constant, sum", "(cf)' = cf'    (f + g)' = f' + g'"},
    {"product rule", "(fg)' = f'g + fg'"},
    {"quotient rule", "(f/g)' = (f'g - fg') / g" G_SQ},
    {"chain rule", "f(g(x))' = f'(g(x))" G_DOT "g'(x)"},
    {"trig", "(sin x)' = cos x   (cos x)' = -sin x"},
    {"e and ln", "(e^x)' = e^x     (ln x)' = 1/x"},
    {"tangent line at x = a", "y = f(a) + f'(a)(x - a)"},
    {"integral power rule", G_INT "x^n dx = x^(n+1)/(n+1) + C"},
    {"definite integral", G_INT " from a to b of f = F(b) - F(a)"},
    {"limit gives 0/0", "factor, cancel, then plug in"},
    {"limit at " G_INF, "compare the top and bottom degree"},
    {"motion", "v = s'(t)   a = v'(t)"},
    {"distance from velocity", "distance = " G_INT " v(t) dt"},
};
static const fm_t T_f_stat[] = {
    {"mean", G_XBAR " = " G_SUM "x / n"},
    {"median", "the middle value of the sorted list"},
    {"mode, range", "most common value      max - min"},
    {"sample standard deviation", "s = " RT "(" G_SUM "(x - " G_XBAR ")" G_SQ " / (n - 1))"},
    {"population standard deviation", SG " = " RT "(" G_SUM "(x - " G_MU ")" G_SQ " / n)"},
    {"z-score", "z = (x - " G_MU ") / " SG},
    {"normal curve", "68% within 1" SG "  95% 2" SG "  99.7% 3" SG},
    {"combinations", "nCr = n! / (r!(n - r)!)"},
    {"permutations", "nPr = n! / (n - r)!"},
    {"probability", "P = favorable / total"},
    {"independent events", "P(A and B) = P(A)" G_DOT "P(B)"},
    {"A or B", "P(A)+P(B)-P(A and B)"},
    {"binomial", "P(k) = nCk" G_DOT "p^k" G_DOT "(1-p)^(n-k)"},
    {"complement", "P(not A) = 1 - P(A)"},
};
static const char *const T_ftitles[5] = {"Algebra", "Geometry", "Trig & Precalc", "Calculus", "Statistics"};
static const char *const T_fsubs[5] = {"lines, quadratics, logs", "area, volume, angles",
                                        "triangles, vectors", "derivatives, integrals",
                                        "spread, z, probability"};
static const row_t T_h_typing[] = {
    {"=", "sto\x89", 0, 0},
    {"x", "X,T,\x81,n", 0, 0},
    {"a (b, c ...)", "alpha", "math", "page 6"},
    {"space", "alpha", "0", 0},
    {"< > \x87 \x88 | !", "math", 0, "picker"},
    {"delete", "del", 0, 0},
};
static const row_t T_h_mathkeys[] = {
    {"^2", "x^2", 0, 0},
    {"\x83(  root", "2nd", "x^2", 0},
    {"\x80  pi", "2nd", "^", 0},
    {"\x84  degrees", "2nd", "apps", 0},
    {"sin( cos( tan(", "sin", 0, "etc."},
    {"asin( acos(", "2nd", "sin", "etc."},
};
static const row_t T_h_graphkeys[] = {
    {"move around", "arrows", 0, 0},
    {"zoom in", "zoom", 0, "IN"},
    {"zoom out", "window", 0, "OUT"},
    {"reset view", "y=", 0, "FIT"},
    {"follow a curve", "trace", 0, G_UP G_DOWN " swap"},
    {"go back", "graph", 0, "or clear"},
};
static const char *const T_letters[27] = {"math", "apps", "prgm", "x-1", "sin", "cos", "tan", "^", "x^2",
                                            ",", "(", ")", G_DIV, "log", "7", "8", "9", G_TIMES, "ln",
                                            "4", "5", "6", "-", "sto\x89", "1", "2", "0"};
static const char *const T_hex[] = {"derivative of 3x^4", "factor x^2+5x+6", "solve 2x+5<13",
                                     "distance between (1,2),(4,6)", "mean of 2,4,4,5,7"};
static const char *const T_hnames[6] = {"typing", "math keys", "buttons", "graph", "ask", "letters"};

#define PI_ "\x80"
#define R_DG "*" PI_ "/180"
#define R_TODEG "*180/" PI_
static const char *const T_rules[] = {
    "J0", "", "a,b", "c", "\x83(A^2+B^2)",
    "J0", "", "a,c", "b", "\x83(B^2-A^2)",
    "J0", "", "b,c", "a", "\x83(B^2-A^2)",
    "K0", "^square", "#", "area", "A^2",
    "K0", "^square", "#", "perimeter", "4A",
    "K0", "^rectangle", "#", "area", "AB",
    "K0", "^rectangle", "#", "perimeter", "2(A+B)",
    "K0", "^triangle", "#", "area", "AB/2",
    "K0", "^parallelogram", "#", "area", "AB",
    "K0", "^trapezoid", "#", "area", "(A+B)C/2",
    "K0", "^circle r", "#", "area", PI_ "A^2",
    "K0", "^circle r", "#", "circumference", "2" PI_ "A",
    "K0", "^circle d", "#", "area", PI_ "(A/2)^2",
    "K0", "^circle d", "#", "circumference", PI_ "A",
    "L0", "^cylinder", "#", "v", PI_ "A^2B",
    "L0", "^cylinder", "#", "sa", "2" PI_ "A^2+2" PI_ "AB",
    "L0", "^sphere", "#", "v", "4" PI_ "A^3/3",
    "L0", "^sphere", "#", "sa", "4" PI_ "A^2",
    "L0", "^cone", "#", "v", PI_ "A^2B/3",
    "L0", "^cube", "#", "v", "A^3",
    "L0", "^cube", "#", "sa", "6A^2",
    "L0", "^prism", "#", "v", "ABC",
    "L0", "^prism", "#", "sa", "2(AB+AC+BC)",
    "L0", "^pyramid", "#", "v", "A^2B/3",
    "N0", "^supp", "#", "", "180-A",
    "N0", "^comp", "#", "", "90-A",
    "N0", "^triangle", "#", "", "180-A-B",
    "N0", "^arc", "#", "", "AB" R_DG,
    "N0", "^polygon", "#", "sum", "(A-2)*180",
    "N0", "^polygon", "#", "each", "(A-2)*180/A",
    "N0", "^polygon", "#", "exterior", "360/A",
    "P0", "", "opp,hyp", "a", "asin(A/B)" R_TODEG,
    "P0", "", "adj,hyp", "a", "acos(A/B)" R_TODEG,
    "P0", "", "opp,adj", "a", "atan(A/B)" R_TODEG,
    "P0", "", "a,hyp", "opp", "Bsin(A" R_DG ")",
    "P0", "", "a,adj", "opp", "Btan(A" R_DG ")",
    "P0", "", "a,hyp", "adj", "Bcos(A" R_DG ")",
    "P0", "", "a,opp", "adj", "B/tan(A" R_DG ")",
    "P0", "", "a,opp", "hyp", "B/sin(A" R_DG ")",
    "P0", "", "a,adj", "hyp", "B/cos(A" R_DG ")",
    "Q0", "^sin(", "#", "", "sin(A" R_DG ")",
    "Q0", "^cos(", "#", "", "cos(A" R_DG ")",
    "Q0", "^tan(", "#", "", "tan(A" R_DG ")",
    "Q0", "^rad", "#", "", "A" R_DG,
    "Q0", "^deg", "@3", "", "A" R_TODEG,
    "S0", "^area", "#", "area", "ABsin(C" R_DG ")/2",
    "S0", "find side b", "#", "b", "Csin(B" R_DG ")/sin(A" R_DG ")",
    "S0", "find side c", "#", "c", "\x83(A^2+B^2-2ABcos(C" R_DG "))",
    "S0", "find angle", "#", "c", "acos((A^2+B^2-C^2)/(2AB))" R_TODEG,
    "T0", "^dot", "#", "", "AC+BD",
    "T0", "^|", "#", "", "\x83(A^2+B^2)",
    "T1", "^angle", "#", "", "acos((AC+BD)/(\x83(A^2+B^2)\x83(C^2+D^2)))" R_TODEG,
    "Y4", "", "", "mean", "mean(L)",
    "Y4", "", "", "median", "med(L)",
    "Y4", "", "", "range", "max(L)-min(L)",
    "Z0", "", "x,mean,sd", "z", "(A-B)/C",
    "Z1", "", "x,mean,sd", "below", "phi((A-B)/C)",
    "Z4", "", "", "s", "sx(L)",
    "Z4", "", "", "\x82", "sig(L)",
    "[0", "^ncr", "#", "", "ncr(A,B)",
    "[0", "^npr", "#", "", "npr(A,B)",
    "[0", "!", "#", "", "A!",
    "[2", "^binomial", "n,p,k", "", "ncr(A,C)B^C(1-B)^(A-C)",
    "[0", "p(a or b)", "p(a),p(b),p(a and b)", "", "A+B-C",
    "[0", "independent,p(a and b)", "p(a),p(b)", "", "AB",
    "[0", "independent,p(a or b)", "p(a),p(b)", "", "A+B-AB",
};
static const char *const T_how[] = {
    " fails", " works",
    "x, y fail an equation", "x, y work in both equations",
    "point or slope is off", "goes through the point, slope ",
    "misses a given point", "both points are on the line",
    "not the same line", "same line as the equation",
    "values differ at test points", "same values at 3 test points",
    "not the turning point", "f(h)=k, symmetric around h",
    "it does have real roots", "discriminant < 0",
    "f(f^-1(x)) is not x", "f(f^-1(x)) = x at 3 points",
    "the formula gives ", "recomputed: ",
    "distance or midpoint is off", "recomputed d and the midpoint",
    "it does not blow up", "grows without bound",
    "it has a limit there", "blows up near x=",
    "numeric slope there is ", "numeric slope agrees: ",
    "numeric slopes differ", "numeric slopes agree at 3 points",
    "its derivative is not f", "its derivative gives back f",
    "recomputed stats differ", "recomputed mean, median, mode",
    "a root does not give 0", "both roots give 0, sum ok",
};

/* paragraphs and single lines (one table each, so each gets its own TX_ name) */
static const char *const T_set_on[] = {"When ON, the keys type letters as", "soon as you start, and alpha",
                                       "switches between ABC and 123.", "The title bar shows which is on."};
static const char *const T_set_off[] = {"When OFF: alpha = one letter,", "2nd alpha = lock (like the TI)."};
static const char *const T_btn_top[] = {"Each button sits right above a", "real key and names it:"};
static const char *const T_btn_bottom[] = {G_DOWN " from the last item enters the row",
                                           "\x89 moves along it, enter presses it", G_UP " leaves the row"};
static const char *const T_any_bottom[] = {"picoLLM shows its 3 best topic", "guesses. Pick one, press SOLVE."};
static const char *const T_misc[] = {
    "solve something!", "type letters first", "picoLLM will guess it",
    "STEPS: the solution one line at a time", "GRAPH: see it drawn", "reading the problem",
    "word problem: check it by hand", "step-by-step math, grades 9-12", "bottom of the screen",
    "Or use the arrows:", "alpha, then the key under it", "Type a question your own way:",
    "Alpha lock: SET on the home screen.", "what you get / key", "after an answer, GRAPH",
    "check failed: may be wrong", "no automatic test for this one", "NEXT: the answer",
};

#include "strip_phrases.inc"

/* the packing order (mktexts writes TX_<name> = index of the first string) */
#define N(a) (int)(sizeof(a) / sizeof(char *))
static const struct { const char *name; const char *const *s; int n; } TABLES[] = {
    {"GROUPS", T_groups, N(T_groups)},
    {"GROUP_SUBS", T_group_subs, N(T_group_subs)},
    {"GROUP_CAPS", T_group_caps, N(T_group_caps)},
    {"TOPIC_NAME", T_topic_name, N(T_topic_name)},
    {"TOPIC_HINT", T_topic_hint, N(T_topic_hint)},
    {"ANY_EX", T_any_examples, N(T_any_examples)},
    {"INFO", (const char *const *)T_info, N(T_info)},
    {"F_ALG", (const char *const *)T_f_alg, N(T_f_alg)},
    {"F_GEO", (const char *const *)T_f_geo, N(T_f_geo)},
    {"F_TRIG", (const char *const *)T_f_trig, N(T_f_trig)},
    {"F_CALC", (const char *const *)T_f_calc, N(T_f_calc)},
    {"F_STAT", (const char *const *)T_f_stat, N(T_f_stat)},
    {"F_TITLES", T_ftitles, N(T_ftitles)},
    {"F_SUBS", T_fsubs, N(T_fsubs)},
    {"H_TYPING", (const char *const *)T_h_typing, N(T_h_typing)},
    {"H_MATHKEYS", (const char *const *)T_h_mathkeys, N(T_h_mathkeys)},
    {"H_GRAPHKEYS", (const char *const *)T_h_graphkeys, N(T_h_graphkeys)},
    {"H_LETTERS", T_letters, N(T_letters)},
    {"H_EX", T_hex, N(T_hex)},
    {"H_NAMES", T_hnames, N(T_hnames)},
    {"RULES", T_rules, N(T_rules)},
    {"HOW", T_how, N(T_how)},
    {"SET_ON", T_set_on, N(T_set_on)},
    {"SET_OFF", T_set_off, N(T_set_off)},
    {"BTN_TOP", T_btn_top, N(T_btn_top)},
    {"BTN_BOTTOM", T_btn_bottom, N(T_btn_bottom)},
    {"ANY_BOTTOM", T_any_bottom, N(T_any_bottom)},
    {"MISC", T_misc, N(T_misc)},
    {"STRIP", T_strip, N(T_strip)},
    {"KNOWN", T_known, N(T_known)},
};

