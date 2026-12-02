#ifndef HEX_RULES_H
#define HEX_RULES_H

#include "board.h"

typedef enum { HEX_CONTINUES = 0, HEX_HUMAN_WINS = 1, HEX_COMPUTER_WINS = 2 } HexResult;

// Indica si alguien ya conectó sus dos lados o si la partida sigue.
HexResult hex_board_result(const HexBoard *board);

#endif
