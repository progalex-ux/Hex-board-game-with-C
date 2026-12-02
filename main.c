#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef HEX_CONSOLE_ONLY
#include "ui_raylib.h"
#endif

static int parse_positive(const char *text, unsigned long long *value) {
    char *end = NULL;
    errno = 0;
    unsigned long long parsed = strtoull(text, &end, 10);
    if (errno || end == text || *end != '\0' || parsed == 0) return 0;
    *value = parsed;
    return 1;
}

static void usage(const char *program) {
    fprintf(stderr, "Uso: %s [--console|--gui] [tamano 2..%d] [hilos] [simulaciones_por_casilla]\n",
            program, 15);
}

int main(int argc, char **argv) {
    // La ventana gráfica es el modo normal; los valores se pueden cambiar al ejecutar.
    int gui = 1;
    int arg = 1;
    if (arg < argc && strcmp(argv[arg], "--console") == 0) { gui = 0; ++arg; }
#ifndef HEX_CONSOLE_ONLY
    else if (arg < argc && strcmp(argv[arg], "--gui") == 0) { gui = 1; ++arg; }
#else
    else if (arg < argc && strcmp(argv[arg], "--gui") == 0) {
        fprintf(stderr, "Esta compilación solo incluye la interfaz de consola.\n"); return 2;
    }
    gui = 0;
#endif
    int remaining = argc - arg;
    if (remaining > 3) { usage(argv[0]); return 2; }

    // Valores iniciales: tablero 7x7, cuatro hilos y 500 partidas por casilla.
    unsigned long long size = 7, threads = 4, simulations = 500;
    if (remaining > 0 && !parse_positive(argv[arg], &size)) { usage(argv[0]); return 2; }
    if (remaining > 1 && !parse_positive(argv[arg + 1], &threads)) { usage(argv[0]); return 2; }
    if (remaining > 2 && !parse_positive(argv[arg + 2], &simulations)) { usage(argv[0]); return 2; }
    if (size < 2 || size > 15 || threads > 256) { usage(argv[0]); return 2; }

    // Comprobamos rangos antes de convertir los argumentos a los tipos del programa.
    if (gui) {
#ifndef HEX_CONSOLE_ONLY
        return hex_raylib_run((int)size, (unsigned)threads, (uint64_t)simulations);
#else
        return 2;
#endif
    }
    fprintf(stderr, "Esta compilación requiere raylib; opción inválida.\n");
    return 2;
}
