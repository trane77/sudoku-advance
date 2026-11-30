// Host check: gcc -I source tools/test_sudoku.c source/sudoku.c -o /tmp/t && /tmp/t
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "sudoku.h"
#include "puzzles.h"

static int ok(unsigned char *g, int i, int d)
{
    int r = i / 9, c = i % 9;
    for (int k = 0; k < 9; k++)
        if (g[r*9+k] == d || g[k*9+c] == d || g[(r/3*3 + k/3)*9 + c/3*3 + k%3] == d) return 0;
    return 1;
}

static int count(unsigned char *g, int lim)
{
    int i = 0;
    while (i < 81 && g[i]) i++;
    if (i == 81) return 1;
    int n = 0;
    for (int d = 1; d <= 9 && n < lim; d++)
        if (ok(g, i, d)) { g[i] = d; n += count(g, lim - n); g[i] = 0; }
    return n;
}

static unsigned rnd(void) { return (unsigned)rand(); }

int main(void)
{
    for (int l = 0; l < 3; l++)
        for (int p = 0; p < PUZZLES_PER_LEVEL; p++)
            for (int t = 0; t < 20; t++) {
                Board b;
                board_new(&b, l, p, rnd);
                assert(board_valid_solution(b.sol));
                for (int i = 0; i < 81; i++) assert(!b.puz[i] || b.puz[i] == b.sol[i]);
                if (t == 0) assert(count(b.puz, 2) == 1);
            }
    puts("ok");
    return 0;
}
