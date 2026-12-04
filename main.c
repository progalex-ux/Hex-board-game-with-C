#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "board.h"
#include "ui.h"

int main(int argc, char **argv) {
    int size = 8;
    int threads = 8;
    long long simulations = 1000;

    // Estos valores se pueden cambiar al ejecutar el programa.
    if (argc > 1) size = atoi(argv[1]);
    if (argc > 2) threads = atoi(argv[2]);
    if (argc > 3) simulations = atoll(argv[3]);

    // Revisamos los valores antes de iniciar la partida.
    if (argc > 4 || size < 2 || size > HEX_MAX_SIZE || threads < 1 || simulations < 1) {
        fprintf(stderr, "Uso: %s [tamano 2-%d] [hilos] [simulaciones]\n",
                argv[0], HEX_MAX_SIZE);
        return 1;
    }

    return hex_raylib_run(size, (unsigned)threads, (uint64_t)simulations);
}
