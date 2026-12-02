#include "rules.h"

static int connected_from_edge(const HexBoard *b, char player, int start_edge) {
    unsigned char seen[HEX_MAX_SIZE][HEX_MAX_SIZE] = {{0}};
    int stack_r[HEX_MAX_SIZE * HEX_MAX_SIZE];
    int stack_c[HEX_MAX_SIZE * HEX_MAX_SIZE];
    int top = 0;
    const int n = b->size;

    // Empezamos por todas las fichas del primer lado que debe conectar.
    if (player == HEX_HUMAN) {
        for (int r = 0; r < n; ++r) if (b->cells[r][0] == player) {
            seen[r][0] = 1; stack_r[top] = r; stack_c[top++] = 0;
        }
    } else {
        for (int c = 0; c < n; ++c) if (b->cells[0][c] == player) {
            seen[0][c] = 1; stack_r[top] = 0; stack_c[top++] = c;
        }
    }

    // Estas seis direcciones son las casillas que se tocan en un tablero Hex.
    static const int dr[6] = {0, 0, -1, 1, -1, 1};
    static const int dc[6] = {-1, 1, 0, 0, 1, -1};
    // Recorremos las fichas conectadas sin visitar una casilla dos veces.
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
            stack_r[top] = nr; stack_c[top++] = nc;
        }
    }
    // start_edge se conserva para dejar claro qué borde inicia la búsqueda.
    (void)start_edge;
    return 0;
}

HexResult hex_board_result(const HexBoard *board) {
    // Se busca primero la conexión de negras y luego la de blancas.
    if (!board || board->size < 1 || board->size > HEX_MAX_SIZE) return HEX_CONTINUES;
    if (connected_from_edge(board, HEX_HUMAN, 0)) return HEX_HUMAN_WINS;
    if (connected_from_edge(board, HEX_COMPUTER, 1)) return HEX_COMPUTER_WINS;
    return HEX_CONTINUES;
}
