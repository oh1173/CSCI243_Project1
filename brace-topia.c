
#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <stdbool.h>
#include "display.h"

#define SIZE 15

void helpError(){
    fprintf(stderr, "usage:\n");
    fprintf(stderr, "brace-topia [-h] [-t N] [-c N] [-d dim] [-s %%str] [-v %%vac] [-e %%end]\n");
}

void help(){
    fprintf(stderr, "usage:\n");
    fprintf(stderr, "brace-topia [-h] [-t N] [-c N] [-d dim] [-s %%str] [-v %%vac] [-e %%end]\n");
    fprintf(stderr, "%-12s%-10s%-10s%s\n", "Option", "Default", "Example", "Description");
    fprintf(stderr, "%-12s%-10s%-10s%s\n", "'-h'", "NA", "-h", "print this usage message.");
    fprintf(stderr, "%-12s%-10s%-10s%s\n", "'-t N'", "900000", "-t 5000", "microseconds cycle delay.");
    fprintf(stderr, "%-12s%-10s%-10s%s\n", "'-c N'", "NA", "-c4", "count cycle maximum value.");
    fprintf(stderr, "%-12s%-10s%-10s%s\n", "'-d dim'", "15", "-d 7", "width and height dimension.");
    fprintf(stderr, "%-12s%-10s%-10s%s\n", "'-s %%str'", "50", "-s 30", "strength of preference.");
    fprintf(stderr, "%-12s%-10s%-10s%s\n", "'-v %%vac'", "20", "-v30", "percent vacancies.");
    fprintf(stderr, "%-12s%-10s%-10s%s\n", "'-e %%endl'", "60", "-e75", "percent Endline braces. Others want Newline.");
}

void printGrid(int dim, char grid[][dim]){
    for (int r = 0; r < dim; r++){
        for (int c = 0; c < dim; c++){
            printf("%c", grid[r][c]);
        }
        printf("\n");
    }
}

double isHappy(int dim, char grid[][dim], int strength, int row, int col){
    if(grid[row][col] == '.'){
        return 0;
    }
    
    int neighbors = 0;
    int good = 0;
    char check = grid[row][col];

    for (int dr = -1; dr <= 1; dr++){
        for (int dc = -1; dc <= 1; dc++){

            // skip self
            if (dr == 0 && dc == 0) continue;

            int newR = (row + dr + dim) % dim;
            int newC = (col + dc + dim) % dim;

            if (grid[newR][newC] != '.') {
                neighbors++;

                if (grid[newR][newC] == check) {
                    good++;
                }
            }
        }
    }

    if (neighbors == 0){
        return 1.0;
    }
    return (double) good / neighbors;
}

void shuffle(int dim, char grid[][dim], int strength, int cycle, int totalVacancies){
    int vacanciesRow[totalVacancies];
    int vacanciesCol[totalVacancies];
    int i = 0;
    for (int r = 0; r < dim; r++) {
        for (int c = 0; c < dim; c++) {
            if (grid[r][c] == '.'){
                vacanciesRow[i] = r;
                vacanciesCol[i] = c;
                i++;
            }
        }
    }

    char newGrid[dim][dim];
    for (int r = 0; r < dim; r++){
        for (int c = 0; c < dim; c++){
            newGrid[r][c] = grid[r][c];
        }
    }
    int moves = 0;
    int nextVac = 0;
    i = 0;
    for (int r = 0; r < dim; r++) {
        for (int c = 0; c < dim; c++) {
            char agent = grid[r][c];
            if (agent == '.'){
                continue;
            }
            if (isHappy(dim, grid, strength, r, c) >= (double) strength / 100.0){
                continue;
            }
            if (nextVac >= totalVacancies){
                continue;
            }
            int newR = vacanciesRow[nextVac];
            int newC = vacanciesCol[nextVac];
            nextVac++;
            newGrid[newR][newC] = agent;
            newGrid[r][c] = '.';
            moves++;
        }
    }

    for (int r = 0; r < dim; r++){
        for (int c = 0; c < dim; c++){
            grid[r][c] = newGrid[r][c];
        }
    }

    int total = dim * dim;
    double totalHappiness = 0;
    for (int r = 0; r < dim; r++){
        for (int c = 0; c < dim; c++){
            totalHappiness += isHappy(dim, grid, strength, r, c);
        }
    }
    double overallHappiness = totalHappiness / ((double) total - totalVacancies);

    printGrid(dim, grid);
    printf("cycle: %d\n", cycle);
    printf("moves this cycle: %d\n", moves);
    printf("teams\' \"happiness\": %.4f\n", overallHappiness);
}

void run(bool inf, int dim, int time, int cycle, int str, int vac, int end){
    char city[dim][dim];
    int total = dim * dim;
    int vacCount = (total * vac) / 100;
    int agents = total - vacCount;
    int endCount = (agents * end) / 100;
    int newCount = agents - endCount;

    for (int r = 0; r < dim; r++){
        for (int c = 0; c < dim; c++){
            city[r][c] = '.';
        }
    }
    int curNCount = 0;
    int curECount = 0;
    for (int r = 0; r < dim; r++){
        for (int c = 0; c < dim; c++){
            while (true){
                int num = random() % 3;
                if (num == 0 && curECount < endCount){
                    city[r][c] = 'e';
                    curECount ++;
                    break;
                }else if (num == 1 && curNCount < newCount){
                    city[r][c] = 'n';
                    curNCount ++;
                    break;
                }else if (num == 2){
                    break;
                }
            }
        }
    }
    double totalHappiness = 0;
    for (int r = 0; r < dim; r++){
        for (int c = 0; c < dim; c++){
            totalHappiness += isHappy(dim, city, str, r, c);
        }
    }
    double overallHappiness = totalHappiness / ((double) total - vacCount);

    printGrid(dim, city);
    printf("cycle: 0\n");
    printf("moves this cycle: 0\n");
    printf("teams\' \"happiness\": %.4f\n", overallHappiness);
    printf("dim: %d, %%strength of preference:  %d%, %vacancy:  %d%, %%end:  %d%\n", dim, str, vac, end);

    if (inf == false){
    for (int i = 1; i <= cycle; i++){
        shuffle(dim, city, str, i, vacCount);
        printf("dim: %d, %%strength of preference:  %d%, %vacancy:  %d%, %%end:  %d%\n", dim, str, vac, end);
    }
    }else{
        int i = 1;
        while (1) {
        usleep( time );
        shuffle(dim, city, str, i, vacCount);
        printf("dim: %d, %%strength of preference:  %d%, %vacancy:  %d%, %%end:  %d%\n", dim, str, vac, end);
        i++;
        }
    }
}


int main( int argc, char * argv[] ) {
    int dimension = 15;
    bool infinite = true;
    int time = 900000;
    int cycle = 0;
    int strength = 50;
    int vacancy = 20;
    int end = 60;
    srandom( 41 );


    if (argc == 1){
        help();
        return 0;
    }else{
        for (int i = 1; i < argc; i++) {
            if (strncmp(argv[i], "-t", 2) == 0) {
                if (strlen(argv[i]) == 2) {
                    if (i + 1 < argc) {
                        if (atoi(argv[i + 1]) > 0){
                            time = atoi(argv[i + 1]);
                        }
                        i++;
                    }
                } else {
                    if (atoi(argv[i + 1]) > 0){
                        time = atoi(argv[i] + 2);
                    }
                }
            }
            
            else if (strncmp(argv[i], "-c", 2) == 0) {
                infinite = false;
                if (strlen(argv[i]) == 2) {
                    if (i + 1 < argc) {
                        int c = atoi(argv[i + 1]);
                        if (c >= 0){
                            cycle = c;
                        }else{
                            fprintf(stderr, "count (%s) must be a non-negative integer.\n", argv[i + 1]);
                            helpError();
                            return 2;
                        }
                        i++;
                    }else{
                        fprintf(stderr, "-c requires a value\n");
                        helpError();
                        return 1;
                    }
                } else {
                    int c = atoi(argv[i] + 2);
                    if (c >= 0){
                        cycle = c;
                    }else{
                        fprintf(stderr, "count (%s) must be a non-negative integer.\n", argv[i]);
                        helpError();
                        return 2;
                    }
                }
            }

            else if (strncmp(argv[i], "-d", 2) == 0) {
                if (strlen(argv[i]) == 2) {
                    if (i + 1 < argc) {
                        int d = atoi(argv[i + 1]);
                        if (d >= 5 && d <= 39){
                            dimension = d;
                        }else{
                            fprintf(stderr, "dimension (%s) must be a value in [5...39]\n", argv[i + 1]);
                            helpError();
                            return 2;
                        }
                        i++;
                    } else {
                        fprintf(stderr, "brace-topia: option requires an argument -- 'd'\n");
                        helpError();
                        return 1;
                    }
                } else {
                    int d = atoi(argv[i] + 2);
                    if (d >= 5 && d <= 39){
                        time = atoi(argv[i] + 2);
                    }else{
                        fprintf(stderr, "dimension (%s) must be a value in [5...39]\n", argv[i]);
                        helpError();
                        return 2;
                    }
                }
            }

            else if (strncmp(argv[i], "-s", 2) == 0) {
                if (strlen(argv[i]) == 2) {
                    if (i + 1 < argc) {
                        int s = atoi(argv[i + 1]);
                        if (s >= 1 && s <= 99) {
                            strength = s;
                        } else {
                            fprintf(stderr, "preference strength (%s) must be a value in [1...99]\n", argv[i + 1]);
                            helpError();
                            return 2;
                        }
                        i++;
                    } else {
                        fprintf(stderr, "-s requires a value\n");
                        helpError();
                        return 1;
                    }
                } else {
                    int s = atoi(argv[i] + 2);
                    if (s >= 1 && s <= 99) {
                        strength = s;
                    } else {
                        fprintf(stderr, "preference strength (%s) must be a value in [1...99]\n", argv[i]);
                        helpError();
                        return 2;
                    }
                }
            }

            else if (strncmp(argv[i], "-v", 2) == 0) {
                if (strlen(argv[i]) == 2) {
                    if (i + 1 < argc) {
                        int v = atoi(argv[i + 1]);
                        if (v >= 1 && v <= 99) {
                            vacancy = v;
                        } else {
                            fprintf(stderr, "vacancy (%s) must be a value in [1...99]\n", argv[i + 1]);
                            helpError();
                            return 2;
                        }
                        i++;
                    } else {
                        fprintf(stderr, "-v requires a value\n");
                        helpError();
                        return 1;
                    }
                } else {
                    int v = atoi(argv[i] + 2);
                    if (v >= 1 && v <= 99) {
                        vacancy = v;
                    } else {
                        fprintf(stderr, "vacancy (%s) must be a value in [1...99]\n", argv[i]);
                        helpError();
                        return 2;
                    }
                }
            }

            else if (strncmp(argv[i], "-e", 2) == 0) {
                if (strlen(argv[i]) == 2) {
                    if (i + 1 < argc) {
                            int e = atoi(argv[i + 1]);
                        if (e >= 1 && e <= 99) {
                            end = e;
                        } else {
                            fprintf(stderr, "endline proportion(%s) must be a value in [1...99]\n", argv[i + 1]);
                            helpError();
                            return 2;
                        }
                        i++;
                    } else {
                        fprintf(stderr, "Error: -e requires a value\n");
                        helpError();
                        return 1;
                    }
                } else {
                    int e = atoi(argv[i] + 2);
                    if (e >= 1 && e <= 99) {
                        end = e;
                    } else {
                        fprintf(stderr, "endline proportion (%s) must be a value in [1...99]\n", argv[i]);
                        helpError();
                        return 2;
                    }
                }
            }

            else if (strncmp(argv[i], "-h", 2) == 0) {
                help();
                return 0;
            }

            else{
                fprintf(stderr, "brace-topia: invalid option -- '%s'\n", argv[i]);
                return 1;
            }
        }
        run(infinite, dimension, time, cycle, strength, vacancy, end);
    }
}

