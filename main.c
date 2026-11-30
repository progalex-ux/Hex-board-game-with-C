#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <sys/wait.h>
#include "engine.h"
#include "pcg_basic.h"

#define BUFLEN 128
#define MAX_PROC 64
#define READ 0
#define WRITE 1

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
// Create nproc processes
// plist = list of PID of child processes
// return the ranf of the process
int proc_launch(pid_t* plist, int nproc) {
    for ( int i = 0; i < nproc; i++ ) {
        plist[i] = fork();
        if ( plist[i] == 0){
            return i+1;
        }
    }
    return 0;
}


void print_help(void){
    printf("usage: hex <nproc> <nsim>\n");
    printf("nproc = No. processes to launch\n");
    printf("nsim = No. simulations per cell\n");
}

void error_msg(const char* msg){
    fprintf(stderr, "Error: %s\n", msg);
}

int main(int argc, char** argv){
    board_t board;
    board_init(&board, 7);

    if (argc != 3) {
        print_help();
        return 1;
    }

    int nproc = atoi(argv[1]);
    if (nproc < 1 || nproc > MAX_PROC) {
        error_msg("Wrong number of processes");
        return 1;
    }

    uint64_t nsim = strtoull(argv[2], NULL, 10);
    if (nsim == 0) {
        error_msg("Wrong number of nsim.");
        return 1;
    }

    // Init. PRNG
    pcg32_random_t rng;
    pcg32_srandom_r(&rng, time(0), (intptr_t)&rng);

    // Pipes
    int rpipe[MAX_PROC][2]; // read pipe for main
    int wpipe[MAX_PROC][2]; // write pipe for main
    for ( int i = 0; i < nproc; i++ ) {
        pipe(rpipe[i]);
        pipe(wpipe[i]);
    }

    // Process handling 
    pid_t plist[MAX_PROC];
    int rank = proc_launch(plist, nproc);

    if (rank){
        for (int i=0; i < nproc; i++) {
            if ( i+1 != rank) {
                close(wpipe[i][READ]);
                close(rpipe[i][WRITE]);
            }
            close(wpipe[i][WRITE]);
            close(rpipe[i][READ]);
        }
    } else {
        for (int i = 0; i < nproc; i++) {
            close(wpipe[i][READ]);
            close(rpipe[i][WRITE]);
        }
    }
    
    if (rank == 0) {
        char player = 'x';
        while (1) {
            printf("\n");
            board_print(&board);

            if (player == 'x') {
                if(!read_play(&board, player)) break;
            } else {
                bstat_t st;
                bstat_t st_sum;
                int r = 0, c = 0;

                bstat_clear(&board, &st_sum);

                // game_stats(&board, &rng, &st, nsim, 'o');
                for (int i = 0; i < nproc; i++){
                    write(wpipe[i][WRITE], &board, sizeof(board));
                }

                for (int i = 0; i < nproc; i++){
                    read(rpipe[i][READ], &st, sizeof(st));
                    bstat_sum(&st_sum, &st);
                }

                game_move(&board, &st_sum, &r, &c);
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
    } else { // Codigo de los procesos
        while (1) {
            board_t bd;
            int i = rank - 1;
            if (read(wpipe[i][READ], &bd, sizeof(bd)) != (ssize_t)sizeof(bd))
                break;
            if (bd.size == 0)
                break;

            bstat_t st;
            game_stats(&bd, &rng, &st, nsim, 'o');
            write(rpipe[i][WRITE], &st, sizeof(st));
        }
    }

    if (rank == 0) {
        board_t stop;
        stop.size = 0;
        for (int i = 0; i < nproc; i++){
            write(wpipe[i][WRITE], &stop, sizeof(stop));
        }
        for (int i = 0; i < nproc; i++ ){
            waitpid(plist[i], NULL, 0);
        }
    }
    return 0;
}