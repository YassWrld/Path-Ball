#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "draw.h"
#include "logic.h"
#include "util.h"

game Game;

int main(int argc, char *argv[])
{
    (void)argc;
    (void)argv;

    /* 1. formatTime edge cases (including >= 1h regression) */
    char *t = formatTime(-500);
    assert(t != NULL && strcmp(t, "00s") == 0);
    free(t);

    t = formatTime(5000);
    assert(t != NULL && strcmp(t, "05s") == 0);
    free(t);

    t = formatTime(125000);
    assert(t != NULL && strcmp(t, "02m:05s") == 0);
    free(t);

    t = formatTime(3725000);
    assert(t != NULL && strcmp(t, "01h:02m:05s") == 0);
    free(t);

    /* 2. compareColor exact check and matchColorApprox tolerance check */
    SDL_Color exact = {227, 180, 122, 255};
    assert(compareColor(exact, 227, 180, 122, 255) == true);
    assert(compareColor(exact, 227, 180, 122, 128) == false);
    assert(compareColor(exact, 226, 180, 122, 255) == false);

    SDL_Color rounded = {229, 177, 125, 252};
    assert(matchColorApprox(rounded, 227, 180, 122, 12) == true);
    assert(matchColorApprox((SDL_Color){227, 180, 122, 100}, 227, 180, 122, 12) == false);
    assert(matchColorApprox((SDL_Color){200, 180, 122, 255}, 227, 180, 122, 12) == false);

    /* 3. solveMatrix invalid start port regression (must return NULL, never crash) */
    int mat[MAX_N][MAX_N];
    initializeMatrix(8, mat);
    assert(solveMatrix(-9, 0, 8, mat) == NULL);
    assert(solveMatrix(0, 0, 8, mat) == NULL);
    assert(solveMatrix(10, 0, 8, mat) == NULL);
    assert(solveMatrix(999, 0, 8, mat) == NULL);

    /* 4. setupMatrix invariants & getMatrixClick round-trip across levels 1..10 */
    for (int level = 1; level <= 10; level++)
    {
        int n = level + 5;
        int cellSize = GRID_SIZE / n;
        int maxPort = 10 + 4 * (n - 2);

        solution *s = setupMatrix(n, mat);
        assert(s != NULL);
        assert(s->start >= 11 && s->start <= maxPort);
        assert(s->end >= 11 && s->end <= maxPort);
        assert(s->start != s->end);
        assert(mat[0][0] == -9 && mat[0][n - 1] == -9 && mat[n - 1][0] == -9 && mat[n - 1][n - 1] == -9);
        freePath(s->path);
        free(s);

        /* Corners and out-of-bounds must set isOutside = false and (-1, -1) */
        int ci = 0, cj = 0;
        bool isOut = true;
        getMatrixClick(NULL, 0, 0, n, &ci, &cj, &isOut);
        assert(ci == -1 && cj == -1 && isOut == false);

        isOut = true;
        getMatrixClick(NULL, OFFSET + cellSize / 2, OFFSET + cellSize / 2, n, &ci, &cj, &isOut);
        assert(ci == -1 && cj == -1 && isOut == false);

        /* Every border port round-trips cleanly */
        for (int i = 0; i < n; i++)
        {
            for (int j = 0; j < n; j++)
            {
                bool corner = (i == 0 || i == n - 1) && (j == 0 || j == n - 1);
                bool border = (i == 0 || i == n - 1 || j == 0 || j == n - 1);
                if (!border || corner)
                    continue;
                int px = OFFSET + j * cellSize + cellSize / 2 + THICKNESS / 2;
                int py = OFFSET + i * cellSize + cellSize / 2 + THICKNESS / 2;
                isOut = false;
                getMatrixClick(NULL, px, py, n, &ci, &cj, &isOut);
                assert(ci == i && cj == j && isOut == true);
            }
        }
    }

    /* 5. getTopPlayers parsing and ordering */
    player top[5];
    getTopPlayers(top);
    assert(top[0].score == 2020);
    assert(strcmp(top[0].name, "Yass") == 0);
    assert(top[0].date.month == 1);
    for (int i = 0; i < 4; i++)
        assert(top[i].score >= top[i + 1].score);

    /* 6. checkAllowedString & randomInt edge cases */
    assert(checkAllowedString("Player_1-a.b@c") == true);
    assert(checkAllowedString("bad!name") == false);
    assert(checkAllowedString("") == false);
    assert(checkAllowedString(NULL) == false);
    assert(randomInt(5, 5) == 5);
    assert(randomInt(10, 5) == 10);

    /* 7. formatTimeInto zero-allocation buffer helper */
    char timeBuf[32];
    formatTimeInto(0, timeBuf, sizeof(timeBuf));
    assert(strcmp(timeBuf, "00s") == 0);
    formatTimeInto(3661000, timeBuf, sizeof(timeBuf));
    assert(strcmp(timeBuf, "01h:01m:01s") == 0);

    /* 8. Font & width cache lifecycle (zero crash / leak on clearDrawCache) */
    if (TTF_Init() == 0)
    {
        int w1 = cacheMeasureTextWidth(GAMEPAUSED_FONT, "Path Ball", 40);
        int w2 = cacheMeasureTextWidth(GAMEPAUSED_FONT, "Path Ball", 40);
        assert(w1 > 0 && w1 == w2);
        assert(cacheMeasureTextWidth(GAMEPAUSED_FONT, "", 40) == 0);
        clearDrawCache();
        TTF_Quit();
    }

    printf("ALL REGRESSION TESTS PASSED!\n");
    return 0;
}
