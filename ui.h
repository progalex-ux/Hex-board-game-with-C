#ifndef HEX_UI_H
#define HEX_UI_H
#include <stdint.h>
// Abre el juego gráfico con el tamaño, hilos y simulaciones indicados.
int hex_raylib_run(int size, unsigned threads, uint64_t simulations);
#endif
