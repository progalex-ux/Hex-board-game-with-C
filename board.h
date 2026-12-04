#ifndef HEX_BOARD_H
#define HEX_BOARD_H

#define HEX_MAX_SIZE 15
#define HEX_EMPTY '.'
#define HEX_HUMAN 'x' // Negras avanzan de izquierda a derecha.
#define HEX_COMPUTER 'o' // Blancas avanzan de arriba hacia abajo.

typedef struct {
    int size;
    char cells[HEX_MAX_SIZE][HEX_MAX_SIZE];
} HexBoard;

typedef enum { HEX_CONTINUES = 0, HEX_HUMAN_WINS = 1, HEX_COMPUTER_WINS = 2 } HexResult;

// Prepara un tablero vacío y devuelve 1 si el tamaño está permitido.
int hex_board_init(HexBoard *board, int size);
// Copia el tablero completo, incluyendo su tamaño.
void hex_board_copy(HexBoard *destination, const HexBoard *source);
// Coloca una ficha si la casilla existe y todavía está libre.
int hex_board_play(HexBoard *board, int row, int col, char player);

// Revisa si alguna ficha ya unió sus dos lados.
HexResult hex_board_result(const HexBoard *board);

#endif
