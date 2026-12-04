#include "board.h"

#include <string.h>

int hex_board_init(HexBoard *board, int size) {
    // No dejamos crear tableros que no quepan en la estructura.
    if (!board || size < 2 || size > HEX_MAX_SIZE) return 0;
    board->size = size;
    memset(board->cells, HEX_EMPTY, sizeof(board->cells));
    return 1;
}

void hex_board_copy(HexBoard *destination, const HexBoard *source) {
    *destination = *source;
}

int hex_board_play(HexBoard *board, int row, int col, char player) {
    // Primero revisamos que la casilla pertenezca al tablero.
    if (!board || row < 0 || col < 0 || row >= board->size || col >= board->size)
        return 0;
    // No se permite cambiar una ficha ya colocada ni usar otro símbolo.
    if ((player != HEX_HUMAN && player != HEX_COMPUTER) ||
        board->cells[row][col] != HEX_EMPTY) return 0;
    board->cells[row][col] = player;
    return 1;
}

// Recorre las fichas vecinas desde un borde para ver si alcanzan el opuesto.
static int connected_from_edge(const HexBoard *b, char player) {
    unsigned char seen[HEX_MAX_SIZE][HEX_MAX_SIZE] = {{0}};
    int stack_r[HEX_MAX_SIZE * HEX_MAX_SIZE];
    int stack_c[HEX_MAX_SIZE * HEX_MAX_SIZE];
    int top = 0;
    int n = b->size;

    // Negras empiezan por la izquierda y blancas por arriba.
    if (player == HEX_HUMAN) {
        for (int r = 0; r < n; ++r) if (b->cells[r][0] == player) {
            seen[r][0] = 1;
            stack_r[top] = r;
            stack_c[top++] = 0;
        }
    } else {
        for (int c = 0; c < n; ++c) if (b->cells[0][c] == player) {
            seen[0][c] = 1;
            stack_r[top] = 0;
            stack_c[top++] = c;
        }
    }

    // En Hex cada casilla toca a otras seis.
    static const int dr[6] = {0, 0, -1, 1, -1, 1};
    static const int dc[6] = {-1, 1, 0, 0, 1, -1};
    while (top > 0) {
        int r = stack_r[--top];
        int c = stack_c[top];
        if ((player == HEX_HUMAN && c == n - 1) ||
            (player == HEX_COMPUTER && r == n - 1)) return 1;
        for (int k = 0; k < 6; ++k) {
            int nr = r + dr[k], nc = c + dc[k];
            if (nr < 0 || nc < 0 || nr >= n || nc >= n || seen[nr][nc] ||
                b->cells[nr][nc] != player) continue;
            seen[nr][nc] = 1;
            stack_r[top] = nr;
            stack_c[top++] = nc;
        }
    }
    return 0;
}

HexResult hex_board_result(const HexBoard *board) {
    if (connected_from_edge(board, HEX_HUMAN)) return HEX_HUMAN_WINS;
    if (connected_from_edge(board, HEX_COMPUTER)) return HEX_COMPUTER_WINS;
    return HEX_CONTINUES;
}
