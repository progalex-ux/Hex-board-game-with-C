#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "engine.h"
#include "pcg_basic.h"

#define BUFLEN 128

int str_to_coord(const char* str, int* colc, int* row){
    int c, r;
   
    if (str[0] >= 'a' && str[0] <= 'z') c = str[0] - 'a';
    else if (str[0] >= 'A' && str[0] <= 'Z') c = str[0] - 'A';
    else return 0;

    if(str[1] == '0') return 0; // no se permiten filas con 0 al inicio

    const char* num = (char*)str + 1;
    r = atoi(num);
    if ( r == 0) return 0; 
    *colc = c;
    *row = r - 1;
    return 1;
}

int streq (const char* str1, const char* str2){
    if ( strcmp(str1, str2) == 0) return 1;
    return 0;
}

int read_play(board_t* board, char player){
    char buffer[BUFLEN];
    int col, row;
    while (1){
        printf("Juega %c: ", player);
        fflush(stdout);
        fgets(buffer, BUFLEN, stdin);
        if (streq(buffer, "exit\n")) return 0;
        if (streq(buffer, "quit\n")) return 0;
        if (!str_to_coord(buffer, &col, &row)) continue;
        if (!board_play(board, row, col, player)) continue;
        break;
    }
    return 1;
}

void print_help(void){
    printf("usage: hex <nsim>\n");
    printf("nsim = No. simulations per empty cell\n");
}

void error_msg(const char* msg){
    fprintf(stderr, "Error: %s\n", msg);
}

int main(int argc, char** argv){
    board_t board;
    board_init(&board, 7);

    if (argc != 2) {
        print_help();
        return 1;
    }
    uint64_t nsim = strtoull(argv[1], NULL, 10);
    if (nsim == 0) {
        error_msg("Wrong number of nsim.");
        return 1;
    }

    pcg32_random_t rng;
    pcg32_srandom_r(&rng, time(0), (intptr_t)&rng);

    char player = 'x';
    
    while (1) {
        printf("\n");
        board_print(&board);

        if (player == 'x') {
            if(!read_play(&board, player)) break;
        } else {
            bstat_t st;
            int r = 0, c = 0;
            game_stats(&board, &rng, &st, nsim, 'o');
            game_move(&board, &st, &r, &c);
            board_play(&board, r, c, 'o');
        }
        if (game_xwins(&board)) {
            printf("GANA X! \n");
            break;
        }
        if (game_owins(&board)) {
            printf("GANA O! \n");
            break;
        }
        player = (player == 'x') ? 'o' : 'x';
    }
    
    return 0;
}