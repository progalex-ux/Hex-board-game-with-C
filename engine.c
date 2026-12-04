#include "engine.h"

#include <pthread.h>
#include <stdlib.h>
#include "pcg_basic.h"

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
    int64_t *scores;
} Worker;

// Juega una partida aleatoria empezando por la casilla que se está evaluando.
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

    int empty_r[HEX_MAX_SIZE * HEX_MAX_SIZE];
    int empty_c[HEX_MAX_SIZE * HEX_MAX_SIZE];
    while (result == HEX_CONTINUES && empty_count > 0) {
        player = player == HEX_HUMAN ? HEX_COMPUTER : HEX_HUMAN;
        int count = 0;
        for (int r = 0; r < board.size; ++r)
            for (int c = 0; c < board.size; ++c)
                if (board.cells[r][c] == HEX_EMPTY) {
                    empty_r[count] = r;
                    empty_c[count++] = c;
                }

        int choice = (int)pcg32_boundedrand_r(rng, (uint32_t)count);
        (void)hex_board_play(&board, empty_r[choice], empty_c[choice], player);
        --empty_count;
        result = hex_board_result(&board);
    }
    return result == HEX_COMPUTER_WINS ? 1 : -1;
}

static void *worker_run(void *arg) {
    Worker *worker = arg;
    pcg32_random_t rng;
    pcg32_srandom_r(&rng, worker->seed, (uint64_t)worker->worker_id + 1U);

    // Repartimos las simulaciones de cada casilla entre todos los hilos.
    uint64_t base = worker->simulations / worker->worker_count;
    uint64_t extra = worker->simulations % worker->worker_count;
    uint64_t my_simulations = base + (worker->worker_id < extra);
    int64_t *my_scores = worker->scores + worker->worker_id * worker->move_count;

    for (unsigned m = 0; m < worker->move_count; ++m) {
        for (uint64_t s = 0; s < my_simulations; ++s) {
            my_scores[m] += play_random_game(worker->board, worker->rows[m],
                                              worker->cols[m], worker->computer, &rng);
        }
    }
    return NULL;
}

int hex_engine_best_move(const HexBoard *board, char computer,
                         uint64_t simulations_per_cell, unsigned thread_count,
                         uint64_t seed, HexMoveStat *best) {
    int rows[HEX_MAX_SIZE * HEX_MAX_SIZE];
    int cols[HEX_MAX_SIZE * HEX_MAX_SIZE];
    unsigned move_count = 0;

    // Guardamos las coordenadas vacías para probar cada movimiento.
    for (int r = 0; r < board->size; ++r)
        for (int c = 0; c < board->size; ++c)
            if (board->cells[r][c] == HEX_EMPTY) {
                rows[move_count] = r;
                cols[move_count++] = c;
            }
    if (move_count == 0) return 0;
    if (thread_count > simulations_per_cell) thread_count = (unsigned)simulations_per_cell;

    // Cada hilo guarda sus propios puntajes; luego los sumamos por casilla.
    size_t score_count = (size_t)thread_count * move_count;
    int64_t *scores = calloc(score_count, sizeof(*scores));
    Worker *workers = calloc(thread_count, sizeof(*workers));
    pthread_t *threads = calloc(thread_count, sizeof(*threads));
    if (!scores || !workers || !threads) {
        free(scores);
        free(workers);
        free(threads);
        return 0;
    }

    for (unsigned i = 0; i < thread_count; ++i) {
        workers[i] = (Worker){board, rows, cols, move_count, i, thread_count,
                              computer, simulations_per_cell, seed + i,
                              scores};
    }

    unsigned created = 0;
    for (; created < thread_count; ++created)
        if (pthread_create(&threads[created], NULL, worker_run, &workers[created]) != 0)
            break;

    for (unsigned i = 0; i < created; ++i)
        (void)pthread_join(threads[i], NULL);
    for (unsigned i = created; i < thread_count; ++i)
        worker_run(&workers[i]);

    // Sumamos victorias y derrotas y elegimos el puntaje más alto.
    unsigned best_index = 0;
    int64_t best_score = INT64_MIN;
    for (unsigned m = 0; m < move_count; ++m) {
        int64_t score = 0;
        for (unsigned t = 0; t < thread_count; ++t)
            score += scores[t * move_count + m];
        if (score > best_score) {
            best_score = score;
            best_index = m;
        }
    }

    *best = (HexMoveStat){rows[best_index], cols[best_index]};
    free(scores);
    free(workers);
    free(threads);
    return 1;
}
