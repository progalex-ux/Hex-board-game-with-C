#ifndef ENGINE_H
#define ENGINE_H
// o --> arriba a abajo
// x --> izquierda a derecha
#include <stdint.h>
#include "board.h"
#include "pcg_basic.h"

typedef struct {
    unsigned size;
    int64_t stat[BOARD_MAX_MEMORY_SIZE][BOARD_MAX_MEMORY_SIZE];
} bstat_t;

// Inicializa la estructura bstat_t
void bstat_clear(const board_t* board, bstat_t* st);
int bstat_sum(bstat_t* st_sum, const bstat_t* st);


int game_xwins(const board_t* board);
int game_owins(const board_t* board);
uint64_t game_simulation(board_t* bd, pcg32_random_t* rng, uint64_t nsim,
                         int row, int col, char color);
int game_stats(const board_t* board, pcg32_random_t* rng, bstat_t* st,
               uint64_t nsim, char color);
int game_move(const board_t* board, const bstat_t* st, int* row, int* col);

#endif // ENGINE_H
