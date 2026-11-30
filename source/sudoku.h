#pragma once
// Pure grid logic, no GBA headers -> host-testable (see tools/test_sudoku.c).
#define PUZZLES_PER_LEVEL 8  // keep in sync with tools/gen_puzzles.py
typedef struct { unsigned char puz[81], sol[81]; } Board;

// Load puzzle `idx` of `level` (0 easy,1 medium,2 hard), shuffled by
// uniqueness-preserving transforms driven by rnd() (any 32-bit RNG).
void board_new(Board *b, int level, int idx, unsigned (*rnd)(void));
int board_valid_solution(const unsigned char *g);
