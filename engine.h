#ifndef HEX_ENGINE_H
#define HEX_ENGINE_H

#include <stdint.h>
#include "board.h"

typedef struct {
    int row;
    int col;
} HexMoveStat;

// Prueba las casillas vacías y devuelve la que mejor resultado obtuvo.
int hex_engine_best_move(const HexBoard *board, char player,
                         uint64_t simulations, unsigned threads,
                         uint64_t seed, HexMoveStat *best);

#endif
