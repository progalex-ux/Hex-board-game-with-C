#ifndef HEX_MONTE_CARLO_H
#define HEX_MONTE_CARLO_H

#include <stdint.h>
#include "board.h"

typedef struct {
    int row;
    int col;
    uint64_t wins;
    uint64_t losses;
    double win_rate;
} HexMoveStat;

// Prueba las casillas vacías con partidas aleatorias repartidas entre varios hilos.
// Devuelve 1 si terminó y guarda la mejor opción en best.
int hex_monte_carlo_best_move(const HexBoard *board, char computer,
                              uint64_t simulations_per_cell, unsigned thread_count,
                              uint64_t seed, HexMoveStat *best,
                              HexMoveStat *all_stats, unsigned stats_capacity);

#endif
