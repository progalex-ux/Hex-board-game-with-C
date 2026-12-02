#define _POSIX_C_SOURCE 200809L
#include "monte_carlo.h"

#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include "pcg_basic.h"
#include "rules.h"

typedef struct {
    const HexBoard *board;
    const int *rows;
    const int *cols;
    unsigned move_count;
    unsigned worker_id;
    unsigned worker_count;
    char computer;
    uint64_t simulations;
    uint64_t seed;
    uint64_t *wins;
    uint64_t *losses;
} Worker;

// Completa una partida al azar después de probar la casilla que se está evaluando.
static int play_random_game(const HexBoard *initial, int row, int col,
                            char computer, pcg32_random_t *rng) {
    HexBoard board;
    hex_board_copy(&board, initial);
    if (!hex_board_play(&board, row, col, computer)) return 0;
    HexResult result = hex_board_result(&board);
    char player = computer;
    int empty_count = 0;
    for (int r = 0; r < board.size; ++r)
        for (int c = 0; c < board.size; ++c)
            if (board.cells[r][c] == HEX_EMPTY) ++empty_count;

    // Guardamos las casillas libres para escoger una al azar sin repetirla.
    int empty_r[HEX_MAX_SIZE * HEX_MAX_SIZE];
    int empty_c[HEX_MAX_SIZE * HEX_MAX_SIZE];
    while (result == HEX_CONTINUES && empty_count > 0) {
        player = (player == HEX_HUMAN) ? HEX_COMPUTER : HEX_HUMAN;
        int count = 0;
        for (int r = 0; r < board.size; ++r)
            for (int c = 0; c < board.size; ++c)
                if (board.cells[r][c] == HEX_EMPTY) {
                    empty_r[count] = r; empty_c[count++] = c;
                }
        if (count == 0) break;
        int choice = (int)pcg32_boundedrand_r(rng, (uint32_t)count);
        (void)hex_board_play(&board, empty_r[choice], empty_c[choice], player);
        --empty_count;
        result = hex_board_result(&board);
    }
    return result == HEX_COMPUTER_WINS;
}

static void *worker_run(void *arg) {
    Worker *w = arg;
    pcg32_random_t rng;
    // Cada hilo usa su propio generador para no compartir números al mismo tiempo.
    pcg32_srandom_r(&rng, w->seed, (uint64_t)w->worker_id + 1U);
    // Los hilos toman movimientos alternados; así todos reciben una parte del trabajo.
    for (unsigned m = w->worker_id; m < w->move_count; m += w->worker_count) {
        for (uint64_t s = 0; s < w->simulations; ++s) {
            if (play_random_game(w->board, w->rows[m], w->cols[m], w->computer, &rng))
                ++w->wins[m];
            else
                ++w->losses[m];
        }
    }
    return NULL;
}

int hex_monte_carlo_best_move(const HexBoard *board, char computer,
                              uint64_t simulations_per_cell, unsigned thread_count,
                              uint64_t seed, HexMoveStat *best,
                              HexMoveStat *all_stats, unsigned stats_capacity) {
    if (!board || !best || simulations_per_cell == 0 || thread_count == 0 ||
        (computer != HEX_HUMAN && computer != HEX_COMPUTER)) return 0;
    // Armamos una lista compacta para que los hilos solo revisen casillas libres.
    int rows[HEX_MAX_SIZE * HEX_MAX_SIZE], cols[HEX_MAX_SIZE * HEX_MAX_SIZE];
    unsigned move_count = 0;
    for (int r = 0; r < board->size; ++r)
        for (int c = 0; c < board->size; ++c)
            if (board->cells[r][c] == HEX_EMPTY) {
                rows[move_count] = r; cols[move_count++] = c;
            }
    if (!move_count || (all_stats && stats_capacity < move_count)) return 0;
    if (thread_count > move_count) thread_count = move_count;

    // Los resultados se comparten entre hilos, pero cada uno escribe índices distintos.
    uint64_t *wins = calloc(move_count, sizeof(*wins));
    uint64_t *losses = calloc(move_count, sizeof(*losses));
    Worker *workers = calloc(thread_count, sizeof(*workers));
    pthread_t *threads = calloc(thread_count, sizeof(*threads));
    if (!wins || !losses || !workers || !threads) {
        free(wins); free(losses); free(workers); free(threads); return 0;
    }
    for (unsigned i = 0; i < thread_count; ++i) {
        workers[i] = (Worker){board, rows, cols, move_count, i, thread_count,
                              computer, simulations_per_cell, seed + i,
                              wins, losses};
    }
    unsigned created = 0;
    // Si algún hilo no se pudo crear, ese pedazo se procesa aquí mismo.
    for (; created < thread_count; ++created) {
        if (pthread_create(&threads[created], NULL, worker_run, &workers[created]) != 0)
            break;
    }
    for (unsigned i = 0; i < created; ++i) (void)pthread_join(threads[i], NULL);
    if (created != thread_count) {
        // Si algún hilo no arrancó, procesamos su parte aquí mismo.
        for (unsigned i = created; i < thread_count; ++i) worker_run(&workers[i]);
    }

    // Elegimos la casilla con la mayor proporción de victorias simuladas.
    unsigned best_index = 0;
    double best_rate = -1.0;
    for (unsigned i = 0; i < move_count; ++i) {
        double rate = (double)wins[i] / (double)simulations_per_cell;
        HexMoveStat stat = {rows[i], cols[i], wins[i], losses[i], rate};
        if (all_stats) all_stats[i] = stat;
        if (rate > best_rate) { best_rate = rate; best_index = i; }
    }
    *best = (HexMoveStat){rows[best_index], cols[best_index], wins[best_index],
                          losses[best_index], best_rate};
    free(wins); free(losses); free(workers); free(threads);
    return 1;
}
