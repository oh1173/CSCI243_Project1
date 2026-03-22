/*
* file: brace_topia.c
* 
* Brace-topia simulation program
*
* author: Owen Hong
*/
#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <stdbool.h>
#include "display.h"

/// Prints a minimal usage message when an error occurs.
/// Displays the correct command-line syntax without detailed descriptions.
void helpError(){
    fprintf(stderr, "usage:\n");
    fprintf(stderr, "brace-topia [-h] [-t N] [-c N] [-d dim] [-s %%str] [-v %%vac] [-e %%end]\n");
}

/// Prints detailed help and usage information.
/// Displays all command-line options including defaults, examples, and descriptions for each parameter.
void help(){
    fprintf(stderr, "usage:\n");
    fprintf(stderr, "brace-topia [-h] [-t N] [-c N] [-d dim] [-s %%str] [-v %%vac] [-e %%end]\n");
    fprintf(stderr, "%-12s%-10s%-10s%s\n", "Option", "Default", "Example", "Description");
    fprintf(stderr, "%-12s%-10s%-10s%s\n", "'-h'", "NA", "-h", "print this usage message.");
    fprintf(stderr, "%-12s%-10s%-10s%s\n", "'-t N'", "900000", "-t 5000", "microseconds cycle delay.");
    fprintf(stderr, "%-12s%-10s%-10s%s\n", "'-c N'", "NA", "-c4", "count cycle maximum value.");
    fprintf(stderr, "%-12s%-10s%-10s%s\n", "'-d dim'", "15", "-d 7", "width and height dimension.");
    fprintf(stderr, "%-12s%-10s%-10s%s\n", "'-s %str'", "50", "-s 30", "strength of preference.");
    fprintf(stderr, "%-12s%-10s%-10s%s\n", "'-v %vac'", "20", "-v30", "percent vacancies.");
    fprintf(stderr, "%-12s%-10s%-10s%s\n", "'-e %endl'", "60", "-e75", "percent Endline braces. Others want Newline.");
}

/// Prints the current state of the simulation grid.
/// @param dim  the dimensions of the grid
/// @param grid the 2D array representing the simulation state
void printGrid(int dim, char grid[][dim]){
    for (int r = 0; r < dim; r++){
        for (int c = 0; c < dim; c++){
            printf("%c", grid[r][c]);
        }
        printf("\n");
    }
}

/// Computes the happiness ratio of an agent at a given position.
/// Happiness is defined as the proportion of neighboring agents
/// that are of the same type. Only non-vacant neighbors are counted.
/// The grid wraps around at edges (toroidal behavior).
///
/// @param dim       the dimensions of the grid
/// @param grid      the 2D array representing the simulation state
/// @param row       the row index of the agent
/// @param col       the column index of the agent
/// @return          a value between 0.0 and 1.0 representing happiness
double isHappy(int dim, char grid[][dim], int row, int col){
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

/// Performs one simulation cycle by moving unhappy agents.
/// Unhappy agents are relocated to available vacant positions.
/// Vacancies are determined at the start of the cycle and used
/// in order. The function updates the grid, prints it,
/// and reports cycle statistics including moves and happiness.
///
/// @param dim             the width and height of the grid
/// @param grid            the 2D array representing the simulation state
/// @param strength        the minimum happiness threshold (percentage)
/// @param cycle           the current simulation cycle number
/// @param total_vacancies the number of vacant cells in the grid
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
            if (isHappy(dim, grid, r, c) >= (double) strength / 100.0){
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
            totalHappiness += isHappy(dim, grid, r, c);
        }
    }
    double overallHappiness = totalHappiness / ((double) total - totalVacancies);

    printGrid(dim, grid);
    printf("cycle: %d\n", cycle);
    printf("moves this cycle: %d\n", moves);
    printf("teams\' \"happiness\": %.4f\n", overallHappiness);
}

/// Runs the Brace-topia simulation.Initializes the grid with agents 
/// and vacancies based on the given percentages. Then executes 
/// simulation cycles either for a fixed number of iterations or indefinitely.
///
/// @param inf   true for infinite simulation, false for fixed cycles
/// @param dim   the width and height of the grid
/// @param time  delay between cycles in microseconds
/// @param cycle number of cycles to run (if not infinite)
/// @param str   strength of preference (percentage)
/// @param vac   percentage of vacancies
/// @param end   percentage of Endline agents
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
            totalHappiness += isHappy(dim, city, r, c);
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
        printf("Use Control-C to quit.");
        i++;
        }
    }
}

/// Entry point for the Brace-topia simulation program.
/// Parses command-line arguments and configures simulation
/// parameters such as grid size, cycle count, delay, and
/// population percentages. Then starts the simulation.
///
/// @param argc  number of command-line arguments
/// @param argv  array of argument strings
/// @return      EXIT_SUCCESS on success, EXIT_FAILURE on error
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
                    }else{
                        fprintf(stderr, "brace-topia: option requires an argument -- 'c'\n");
                        helpError();
                        return 1;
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
                        fprintf(stderr, "brace-topia: option requires an argument -- 'c'\n");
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
                        fprintf(stderr, "brace-topia: option requires an argument -- 's'\n");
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
                        fprintf(stderr, "brace-topia: option requires an argument -- 'v'\n");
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
                        fprintf(stderr, "brace-topia: option requires an argument -- 'e'\n");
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
                char *sub_string = argv[1] + 1;
                fprintf(stderr, "brace-topia: invalid option -- '%s'\n", sub_string);
                helpError();
                return 1;
            }
        }
        run(infinite, dimension, time, cycle, strength, vacancy, end);
    }
}

