
#define main client_program_main
#include "client.c"
#undef main

#include <assert.h>
#include <math.h>

int main(void)
{
    char board[49];
    Conf c;
    double emptyScore, scoreTwoX, scoreThreeX;
    double scoreThreeO;

    N = 7;
    M = 4;

    c.mat = board;
    c.score = 0.0;
    c.i = -1;
    c.j = -1;

    /* Test 1: Empty board */
    memset(board, '.', sizeof(board));

    emptyScore = estimation(c, 'X');

    printf("Test 1 - Empty board: %.6f\n", emptyScore);
    assert(fabs(emptyScore) < 1e-9);

    /* Test 2: Two consecutive X */
    memset(board, '.', sizeof(board));

    elt(board, 3, 1) = 'X';
    elt(board, 3, 2) = 'X';

    scoreTwoX = estimation(c, 'X');

    printf("Test 2 - Two X: %.6f\n", scoreTwoX);
    assert(scoreTwoX > 0.0);

    /* Test 3: Three consecutive X */
    elt(board, 3, 3) = 'X';

    scoreThreeX = estimation(c, 'X');

    printf("Test 3 - Three X: %.6f\n", scoreThreeX);
    assert(scoreThreeX > scoreTwoX);

    /* Test 4: Three consecutive O */
    memset(board, '.', sizeof(board));

    elt(board, 3, 1) = 'O';
    elt(board, 3, 2) = 'O';
    elt(board, 3, 3) = 'O';

    scoreThreeO = estimation(c, 'O');

    printf("Test 4 - Three O: %.6f\n", scoreThreeO);
    assert(scoreThreeO < 0.0);

    /* Test 5: Symmetry between X and O */
    assert(fabs(scoreThreeX + scoreThreeO) < 1e-9);

    printf("\nAll estimation tests passed successfully!\n");

    return 0;
}
