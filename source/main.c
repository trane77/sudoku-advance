#include <tonc.h>
#include <stdio.h>
#include "sudoku.h"

// ---------------------------------------------------------------- settings
enum { MUSIC_OFF = 3 };
static int difficulty, limited = 1, music, palette, maxerr_idx = 2;  // maxerr = idx+1
static u32 frames;  // RNG seed: counts frames until the player hits PLAY

static const char *const DIFF_NAMES[] = { "EASY", "MEDIUM", "HARD" };
static const char *const LIMIT_NAMES[] = { "NO LIMIT", "MAX ERRORS" };
static const char *const MUSIC_NAMES[] = { "A-TYPE", "B-TYPE", "C-TYPE", "OFF" };
static const char *const PAL_NAMES[] = { "CLASSIC", "DMG", "OCEAN", "NIGHT" };
static const char *const NUM_NAMES[] = { "1", "2", "3", "4", "5", "6", "7", "8", "9" };

// ---------------------------------------------------------------- palettes
#define C(r, g, b) ((r) | ((g) << 5) | ((b) << 10))  // tonc RGB15 is a function, not const
typedef struct { COLOR bg, line, thick, given, user, cursor, hl, wrong; } Pal;
static const Pal PALS[] = {
    { C(31,31,31), C(20,20,20), C(0,0,0),    C(0,0,0),    C(4,8,24),  C(28,26,12), C(24,28,31), C(28,2,2) },
    { C(27,29,19), C(17,21,10), C(4,9,4),    C(4,9,4),    C(10,15,6), C(19,23,12), C(22,26,15), C(24,6,4) },
    { C(26,29,31), C(14,19,26), C(2,6,16),   C(2,6,16),   C(0,14,22), C(16,24,31), C(21,27,31), C(28,4,6) },
    { C(3,3,6),    C(8,8,12),   C(18,18,24), C(28,28,31), C(12,24,31), C(10,8,16), C(6,6,12),   C(31,8,8) },
};
#define P (PALS[palette])

// ---------------------------------------------------------------- music (PSG square ch2, ticked in VBlank)
// note byte = (octave-3)*12 + semitone; REST = 255. Pairs {note, length in ticks}.
enum { Cn, Cs, Dn, Ds, En, Fn, Fs, Gn, Gs, An, As, Bn, REST = 255 };
#define N(s, o, l) ((o) - 3) * 12 + (s), (l)
#define R(l) REST, (l)

static const u8 TUNE_A[] = {  // bouncy, C major
    N(En,5,1), N(Gn,5,1), N(Cn,6,1), N(Gn,5,1), N(An,5,1), N(Gn,5,1), N(En,5,1), N(Cn,5,1),
    N(Dn,5,1), N(Fn,5,1), N(An,5,1), N(Fn,5,1), N(Gn,5,2), N(Gn,4,2),
    N(En,5,1), N(Gn,5,1), N(Cn,6,1), N(Gn,5,1), N(An,5,1), N(Bn,5,1), N(Cn,6,1), N(An,5,1),
    N(Gn,5,1), N(Fn,5,1), N(En,5,1), N(Dn,5,1), N(Cn,5,3), R(1),
};
static const u8 TUNE_B[] = {  // waltz, A minor
    N(An,4,2), N(Cn,5,1), N(En,5,1), N(An,5,2), N(Gn,5,2), N(En,5,2), N(Cn,5,2),
    N(Fn,5,2), N(An,5,1), N(Gn,5,1), N(Fn,5,2), N(En,5,5), R(1),
    N(Dn,5,2), N(Fn,5,1), N(An,5,1), N(Dn,6,2), N(Cn,6,2), N(Bn,5,2), N(An,5,2),
    N(Gs,5,2), N(Bn,5,2), N(En,5,2), N(An,5,5), R(1),
};
static const u8 TUNE_C[] = {  // calm, G major
    N(Gn,4,2), N(Bn,4,2), N(Dn,5,4), N(Cn,5,2), N(Bn,4,2), N(An,4,4),
    N(Bn,4,2), N(Dn,5,2), N(Gn,5,4), N(Fs,5,4), N(Dn,5,4),
    N(En,5,2), N(Gn,5,2), N(En,5,4), N(Dn,5,2), N(Cn,5,2), N(Bn,4,4),
    N(An,4,2), N(Cn,5,2), N(Fs,4,2), N(An,4,2), N(Gn,4,6), R(2),
};
typedef struct { const u8 *d; u16 len; u8 speed; } Tune;  // speed = frames per tick
static const Tune TUNES[] = { { TUNE_A, sizeof TUNE_A, 9 }, { TUNE_B, sizeof TUNE_B, 10 }, { TUNE_C, sizeof TUNE_C, 12 } };

static const Tune *tune;
static int tune_pos, tune_left;

static void music_tick(void)
{
    if (!tune || --tune_left > 0) return;
    int n = tune->d[tune_pos], l = tune->d[tune_pos + 1];
    tune_pos = (tune_pos + 2) % tune->len;
    tune_left = l * tune->speed;
    if (n == REST) { REG_SND2CNT = 0; REG_SND2FREQ = SFREQ_RESET; return; }
    REG_SND2CNT = SSQR_ENV_BUILD(12, 0, 3) | SSQR_DUTY1_2;
    REG_SND2FREQ = SND_RATE(n % 12, n / 12 - 1) | SFREQ_RESET;  // SND_RATE oct 0 = octave 4
}

static void music_play(int i)
{
    tune = 0;  // ponytail: ISR reads these; null first so it never sees a half-set state
    REG_SND2CNT = 0; REG_SND2FREQ = SFREQ_RESET;
    tune_pos = 0; tune_left = 1;
    if (i != MUSIC_OFF) tune = &TUNES[i];
}

// ---------------------------------------------------------------- drawing helpers
static void text(int x, int y, COLOR c, const char *s) { tte_set_ink(c); tte_set_pos(x, y); tte_write(s); }

static void frame(void)
{
    VBlankIntrWait();
    key_poll();
    frames++;
}

// ---------------------------------------------------------------- menus
typedef struct { const char *label; const char *const *vals; int nvals; int *val; } Item;  // vals==NULL -> action

// Returns index of the action item chosen with A, or -1 on B.
static int menu(const char *title, const Item *it, int n)
{
    int cur = 0;
    for (;;) {
        m3_fill(P.bg);
        text(24, 16, P.given, title);
        for (int i = 0; i < n; i++) {
            int y = 48 + i * 18;
            COLOR c = i == cur ? P.user : P.line;
            if (i == cur) text(16, y, c, ">");
            text(28, y, c, it[i].label);
            if (it[i].vals) {
                char buf[32];
                siprintf(buf, "< %s >", it[i].vals[*it[i].val]);
                text(120, y, c, buf);
            }
        }
        text(16, 144, P.line, "A select  B back");

        for (;;) {
            frame();
            u32 k = key_repeat(KEY_DIR) | key_hit(KEY_A | KEY_B | KEY_START);
            if (!k) continue;
            if (k & KEY_UP) cur = (cur + n - 1) % n;
            if (k & KEY_DOWN) cur = (cur + 1) % n;
            const Item *x = &it[cur];
            if (x->vals && (k & (KEY_LEFT | KEY_RIGHT))) {
                *x->val = (*x->val + (k & KEY_RIGHT ? 1 : x->nvals - 1)) % x->nvals;
                if (x->val == &music) music_play(music);  // preview, like picking a tune on Tetris
            }
            if ((k & (KEY_A | KEY_START)) && !x->vals) return cur;
            if (k & KEY_B) return -1;
            break;
        }
    }
}

// ---------------------------------------------------------------- game
#define BX 4
#define BY 4
#define CS 16  // cell size

static Board board;
static u8 grid[81];
static int cur, sel = 1, errors;

static void draw_board(void)
{
    for (int i = 0; i < 81; i++) {
        int x = BX + (i % 9) * CS, y = BY + (i / 9) * CS, v = grid[i];
        COLOR bg = i == cur ? P.cursor : (v && v == sel ? P.hl : P.bg);
        m3_rect(x + 1, y + 1, x + CS, y + CS, bg);
        if (v) {
            char s[2] = { '0' + v, 0 };
            text(x + 6, y + 3, board.puz[i] ? P.given : v == board.sol[i] ? P.user : P.wrong, s);
        }
    }
    for (int k = 0; k <= 9; k++) {
        COLOR c = k % 3 ? P.line : P.thick;
        int o = k * CS, w = k % 3 ? 1 : 2;
        m3_rect(BX + o - (w == 2), BY - 1, BX + o + 1, BY + 9 * CS + 1, c);  // vertical
        m3_rect(BX - 1, BY + o - (w == 2), BX + 9 * CS + 1, BY + o + 1, c);  // horizontal
    }
}

static void draw_panel(const char *msg)
{
    char buf[32];
    m3_rect(152, 0, 240, 160, P.bg);
    text(160, 8, P.given, DIFF_NAMES[difficulty]);
    if (limited) siprintf(buf, "ERR %d/%d", errors, maxerr_idx + 1);
    else siprintf(buf, "ERR %d", errors);
    text(160, 26, errors ? P.wrong : P.line, buf);
    text(160, 50, P.line, "DIGIT");
    m3_rect(196, 46, 214, 64, P.hl);
    siprintf(buf, "%d", sel);
    text(202, 50, P.user, buf);
    if (msg) { text(160, 80, P.wrong, msg); text(160, 98, P.line, "A: menu"); return; }
    text(160, 84, P.line, "L/R digit");
    text(160, 98, P.line, "A place");
    text(160, 112, P.line, "B erase");
    text(160, 126, P.line, "START pause");
}

static u32 rng;
static unsigned rnd(void) { rng = rng * 1664525 + 1013904223; return rng >> 8; }

static void game(void)
{
    rng = frames | 1;
    board_new(&board, difficulty, rnd() % PUZZLES_PER_LEVEL, rnd);
    for (int i = 0; i < 81; i++) grid[i] = board.puz[i];
    cur = 40; sel = 1; errors = 0;

    static const Item PAUSE[] = { { "RESUME" }, { "QUIT" } };
    const char *end = 0;
    m3_fill(P.bg);
    draw_board(); draw_panel(0);
    while (!end) {
        frame();
        u32 k = key_repeat(KEY_DIR | KEY_L | KEY_R) | key_hit(KEY_A | KEY_B | KEY_START);
        if (!k) continue;
        if (k & KEY_START) {
            if (menu("PAUSE", PAUSE, 2) == 1) return;
            m3_fill(P.bg);
        }
        if (k & KEY_LEFT)  cur = cur % 9 ? cur - 1 : cur + 8;
        if (k & KEY_RIGHT) cur = cur % 9 == 8 ? cur - 8 : cur + 1;
        if (k & KEY_UP)    cur = (cur + 72) % 81;
        if (k & KEY_DOWN)  cur = (cur + 9) % 81;
        if (k & KEY_L) sel = sel == 1 ? 9 : sel - 1;
        if (k & KEY_R) sel = sel == 9 ? 1 : sel + 1;
        if (!board.puz[cur]) {
            if ((k & KEY_B)) grid[cur] = 0;
            if ((k & KEY_A) && grid[cur] != sel) {
                grid[cur] = sel;
                if (sel != board.sol[cur]) errors++;
            }
        }
        int solved = 1;
        for (int i = 0; i < 81; i++) solved &= grid[i] == board.sol[i];
        if (solved) end = "COMPLETE!";
        else if (limited && errors >= maxerr_idx + 1) end = "GAME OVER";
        draw_board(); draw_panel(end);
    }
    do frame(); while (!key_hit(KEY_A | KEY_START));
}

// ---------------------------------------------------------------- main
int main(void)
{
    irq_init(NULL);
    irq_add(II_VBLANK, music_tick);
    REG_SNDSTAT = SSTAT_ENABLE;
    REG_SNDDMGCNT = SDMG_BUILD_LR(SDMG_SQR2, 7);
    REG_SNDDSCNT = SDS_DMG100;

    REG_DISPCNT = DCNT_MODE3 | DCNT_BG2;
    tte_init_bmp_default(3);
    key_repeat_limits(14, 4);

    static const Item TITLE[] = { { "START" }, { "OPTIONS" } };
    static const Item MODE[] = {
        { "LEVEL", DIFF_NAMES, 3, &difficulty },
        { "ERRORS", LIMIT_NAMES, 2, &limited },
        { "MUSIC", MUSIC_NAMES, 4, &music },
        { "PLAY" },
    };
    static const Item OPTS[] = {
        { "PALETTE", PAL_NAMES, 4, &palette },
        { "MAX ERRORS", NUM_NAMES, 9, &maxerr_idx },
        { "BACK" },
    };

    for (;;) {
        music_play(MUSIC_OFF);
        int t = menu("SUDOKU ADVANCE", TITLE, 2);
        if (t == 1) { menu("OPTIONS", OPTS, 3); continue; }
        if (t != 0) continue;
        music_play(music);
        if (menu("GAME TYPE", MODE, 4) == 3) game();
    }
}
