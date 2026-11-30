#include "sudoku.h"
#include "puzzles.h"

// Apply cell map: dst[i] = src[map[i]]
static void remap(Board *b, const unsigned char *map)
{
    Board t = *b;
    for (int i = 0; i < 81; i++) { b->puz[i] = t.puz[map[i]]; b->sol[i] = t.sol[map[i]]; }
}

static void shuffle3(unsigned char *p, unsigned (*rnd)(void))
{
    p[0] = 0; p[1] = 1; p[2] = 2;
    for (int i = 2; i > 0; i--) { int j = rnd() % (i + 1); unsigned char t = p[i]; p[i] = p[j]; p[j] = t; }
}

void board_new(Board *b, int level, int idx, unsigned (*rnd)(void))
{
    for (int i = 0; i < 81; i++) {
        b->puz[i] = PUZZLES[level][idx][0][i] - '0';
        b->sol[i] = PUZZLES[level][idx][1][i] - '0';
    }
    // digit permutation
    unsigned char d[10];
    for (int i = 0; i < 10; i++) d[i] = i;
    for (int i = 9; i > 1; i--) { int j = 1 + rnd() % i; unsigned char t = d[i]; d[i] = d[j]; d[j] = t; }
    for (int i = 0; i < 81; i++) { b->puz[i] = d[b->puz[i]]; b->sol[i] = d[b->sol[i]]; }

    // row order: shuffle bands, then rows within each band; same for columns
    unsigned char rows[9], cols[9], band[3], in[3], map[81];
    shuffle3(band, rnd);
    for (int k = 0; k < 3; k++) { shuffle3(in, rnd); for (int r = 0; r < 3; r++) rows[k*3+r] = band[k]*3 + in[r]; }
    shuffle3(band, rnd);
    for (int k = 0; k < 3; k++) { shuffle3(in, rnd); for (int c = 0; c < 3; c++) cols[k*3+c] = band[k]*3 + in[c]; }
    int tr = rnd() & 1;
    for (int r = 0; r < 9; r++)
        for (int c = 0; c < 9; c++)
            map[r*9+c] = tr ? cols[c]*9 + rows[r] : rows[r]*9 + cols[c];
    remap(b, map);
}

int board_valid_solution(const unsigned char *g)
{
    for (int u = 0; u < 9; u++) {
        int rm = 0, cm = 0, bm = 0;
        for (int k = 0; k < 9; k++) {
            rm |= 1 << g[u*9+k];
            cm |= 1 << g[k*9+u];
            bm |= 1 << g[(u/3*3 + k/3)*9 + u%3*3 + k%3];
        }
        if (rm != 0x3FE || cm != 0x3FE || bm != 0x3FE) return 0;
    }
    return 1;
}
