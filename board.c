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
