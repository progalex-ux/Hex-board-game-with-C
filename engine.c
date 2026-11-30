#include "engine.h"

#define MAX_CELLS (BOARD_MAX_MEMORY_SIZE * BOARD_MAX_MEMORY_SIZE)

int game_xwins(const board_t* board){
    int stack[MAX_CELLS][2], top = 0;
    char seen[BOARD_MAX_MEMORY_SIZE][BOARD_MAX_MEMORY_SIZE] = {{0}};
    int n = board->size;
    for (int r = 0; r < n; ++r) if (board->data[r][0] == 'x') {
        stack[top][0] = r; stack[top++][1] = 0; seen[r][0] = 1;
    }
    while (top) {
        int r = stack[--top][0], c = stack[top][1];
        if (c == n - 1) return 1;
        for (int y=-1; y<=1; ++y) for (int x=-1; x<=1; ++x) {
            if (x == y) continue;
            int nr=r+y, nc=c+x;
            if (nr<0 || nr>=n || nc<0 || nc>=n || seen[nr][nc] || board->data[nr][nc]!='x') continue;
            seen[nr][nc]=1; stack[top][0]=nr; stack[top++][1]=nc;
        }
    }
    return 0;
}

int game_owins(const board_t* board){
    int stack[MAX_CELLS][2], top = 0;
    char seen[BOARD_MAX_MEMORY_SIZE][BOARD_MAX_MEMORY_SIZE] = {{0}};
    int n = board->size;
    for (int c = 0; c < n; ++c) if (board->data[0][c] == 'o') {
        stack[top][0] = 0; stack[top++][1] = c; seen[0][c] = 1;
    }
    while (top) {
        int r = stack[--top][0], c = stack[top][1];
        if (r == n - 1) return 2;
        for (int y=-1; y<=1; ++y) for (int x=-1; x<=1; ++x) {
            if (x == y) continue;
            int nr=r+y, nc=c+x;
            if (nr<0 || nr>=n || nc<0 || nc>=n || seen[nr][nc] || board->data[nr][nc]!='o') continue;
            seen[nr][nc]=1; stack[top][0]=nr; stack[top++][1]=nc;
        }
    }
    return 0;
}

void bstat_clear(const board_t* board, bstat_t* st) {
    for (int j = 0; j < board->size; j++){
        for (int i = 0; i < board->size; i++){
            st->stat[j][i] = board->data[j][i] == '.'
                ? 0
                : INT64_MIN;
        }
    }
    st->size = board->size;
}

int bstat_sum(bstat_t* st_sum, const bstat_t* st) {
    if (st_sum->size != st->size) return 0;
    if (st_sum->size == 0) return 0;
    for (int r = 0; r < st_sum->size; r++){
        for (int c = 0; c < st_sum->size; c++){
            st_sum->stat[r][c] += st->stat[r][c];
        }
    }
    return 1;
}

uint64_t game_simulation(board_t* bd, pcg32_random_t* rng,uint64_t nsim, int row, int col,char color) {
    board_t tmp;
    
    uint64_t sum = 0;
    for (uint64_t k = 0; k < nsim; k++){
        board_copy(&tmp, bd);
        if (!board_play(&tmp, row, col, color)) continue;
        int r = 0, c = 0, end = 0;

        if (game_xwins(&tmp)) end = (color == 'x') ? 1 : -1;
        if (game_owins(&tmp)) end = (color == 'o') ? 1 : -1;

        char clr = color;
        while (end == 0){
            clr = (clr == 'x') ? 'o' : 'x';
            do {
                r = pcg32_boundedrand_r(rng, bd->size);
                c = pcg32_boundedrand_r(rng, bd->size);
            } while (!board_play(&tmp, r, c, clr));

            if(game_xwins(&tmp)) end  = (color == 'x') ? 1 : -1;
            if(game_owins(&tmp)) end  = (color == 'o') ? 1 : -1;
            if(end!= 0) break;
        }
        sum += end;
    }
    return sum;
}

int game_stats(const board_t* board,pcg32_random_t* rng ,bstat_t* st, uint64_t nsim, char color){ 
    bstat_clear(board, st);
    
    for (int r = 0; r < board->size; r++){
        for (int c = 0; c < board->size; c++){
            if (board->data[r][c] != '.') continue;
            board_t tmp;
            board_copy(&tmp, board);
            st->stat[r][c] = game_simulation(&tmp, rng, nsim, r, c, color);
        }
    }

    return 1;
}

int game_move (const board_t* board, const bstat_t* st, int* row, int* col){
    int maxr = -1;
    int maxc = -1;
    int64_t maxv = INT64_MIN;
    for (unsigned r = 0; r < st->size; r++){
        for (unsigned c = 0; c < st->size; c++){
            if (board->data[r][c] != '.') continue;
            if (st->stat[r][c] > maxv){
                maxr = r;
                maxc = c;
                maxv = st->stat[r][c];
            } 
        }
    }
    *row = maxr;
    *col = maxc;
    return 1;
}