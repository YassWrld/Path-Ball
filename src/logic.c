#include <logic.h>
/*
matrix logic part
*/

void initializeMatrix(int n, int matrix[MAX_N][MAX_N])
{
    matrix[0][0] = matrix[0][n - 1] = matrix[n - 1][0] = matrix[n - 1][n - 1] = -9;

    int borderNumber = 11;

    // Top border
    for (int j = 1; j < n - 1; j++)
    {
        matrix[0][j] = borderNumber++;
    }

    // Right border
    for (int i = 1; i < n - 1; i++)
    {
        matrix[i][n - 1] = borderNumber++;
    }

    // Bottom border
    for (int j = n - 2; j > 0; j--)
    {
        matrix[n - 1][j] = borderNumber++;
    }

    // Left border
    for (int i = n - 2; i > 0; i--)
    {
        matrix[i][0] = borderNumber++;
    }

    for (int i = 1; i < n - 1; i++)
    {
        for (int j = 1; j < n - 1; j++)
        {
            matrix[i][j] = 0;
        }
    }
}

int setObstacles(int n, int matrix[MAX_N][MAX_N])
{
    // Calculate the maximum number of obstacles in the interior
    int maxObstacles = (n - 2) * (n - 2) / 2 - 1;

    // Calculate the minimum number of obstacles (1/6 of the interior size)
    int minObstacles = ((n - 2) * (n - 2) / 6);

    // Generate a random number of obstacles from minObstacles to maxObstacles
    int numObstacles = randomInt(minObstacles, maxObstacles);
    int k = numObstacles;
    // Print the total number of obstacles

    // Place random obstacles (either 1 or -1) at random positions in the interior

    while (k > 0)
    {
        // Generate random coordinates within the interior
        int x = randomInt(1, n - 2);
        int y = randomInt(1, n - 2);

        if (matrix[x][y] == 0)
        {
            // Set a random obstacle (either 1 or -1)
            int obstacle = (randomInt(-1, 0) == 0) ? 1 : -1;
            matrix[x][y] = obstacle;

            k--;
        }
    }

    return numObstacles;
}

void findStart(int n, int matrix[MAX_N][MAX_N], int start, int *x, int *y)
{
    int i = 0;
    int j = 0;
    if (start < 11 || start > 10 + 4 * (n - 2))
    {
        *x = -1;
        *y = -1;
        return;
    }

    while (matrix[i][j] != start)
    {
        if (i == 0 && j < n - 1)
        {
            j++;
        }
        else if (j == n - 1 && i < n - 1)
        {
            i++;
        }
        else if (i == n - 1 && j > 0)
        {
            j--;
        }
        else if (j == 0 && i > 0)
        {
            i--;
        }
    }

    *x = i;
    *y = j;
}

direction getNextDirection(direction d, int current)
{
    // Checking if there is not a diagonal
    if (current != -1 && current != 1)
        return d;

    // Checking colision with diagonals.
    switch (d)
    {
    case Up:
        d = current == 1 ? Right : Left;
        break;
    case Left:
        d = current == 1 ? Down : Up;
        break;
    case Down:
        d = current == 1 ? Left : Right;
        break;
    case Right:
        d = current == 1 ? Up : Down;
        break;
    }

    return d;
}

solution *solveMatrix(int start, int obs, int n, int matrix[MAX_N][MAX_N])
{
    int i = 0, j = 0;
    findStart(n, matrix, start, &i, &j);
    if (i < 0 || j < 0 || i >= n || j >= n)
        return NULL;

    int offsetStart = start - 10;
    int m = n - 2;
    direction d;

    if (0 < offsetStart && offsetStart <= m)
        d = Down;
    else if (m < offsetStart && offsetStart <= 2 * m)
        d = Left;
    else if (2 * m < offsetStart && offsetStart <= 3 * m)
        d = Up;
    else if (3 * m < offsetStart && offsetStart <= 4 * m)
        d = Right;
    else
        return NULL;

    solution *s = malloc(sizeof(solution));
    if (!s)
        return NULL;
    s->start = start;
    s->startI = i;
    s->startJ = j;

    path *T = (path *)malloc(sizeof(path));
    if (!T)
    {
        free(s);
        return NULL;
    }
    T->x = i;
    T->y = j;
    T->dir = d;
    T->next = NULL;
    s->path = T;
    s->hit = 0;

    path *temp = T;

    ball b = {d, i, j};
    int maxSteps = n * n * 4 + 4;
    int steps = 0;
    while ((matrix[b.x][b.y] < 2 || matrix[b.x][b.y] == start) && steps < maxSteps)
    {
        b.dir = getNextDirection(b.dir, matrix[b.x][b.y]);
        if (matrix[b.x][b.y] == 1 || matrix[b.x][b.y] == -1)
            s->hit++;

        switch (b.dir)
        {
        case Up:
            b.x--;
            break;
        case Right:
            b.y++;
            break;
        case Down:
            b.x++;
            break;
        case Left:
            b.y--;
            break;
        }

        if (b.x < 0 || b.y < 0 || b.x >= n || b.y >= n)
        {
            freePath(s->path);
            free(s);
            return NULL;
        }

        path *newNode = (path *)malloc(sizeof(path));
        if (!newNode)
        {
            freePath(s->path);
            free(s);
            return NULL;
        }
        newNode->x = b.x;
        newNode->y = b.y;
        newNode->dir = b.dir;
        newNode->next = NULL;
        temp->next = newNode;
        temp = newNode;
        steps++;
    }

    if (steps >= maxSteps)
    {
        freePath(s->path);
        free(s);
        return NULL;
    }

    s->end = matrix[b.x][b.y];
    s->noHit = obs - s->hit;
    s->endI = b.x;
    s->endJ = b.y;

    return s;
}

solution *setupMatrix(int n, int matrix[MAX_N][MAX_N])
{
    initializeMatrix(n, matrix);
    int obs = setObstacles(n, matrix);
    const int start = 11;
    const int maxStart = 10 + 4 * (n - 2);
    solution *s = solveMatrix(start, obs, n, matrix);
    for (int i = start + 1; i <= maxStart; i++)
    {
        solution *tmp = solveMatrix(i, obs, n, matrix);
        if (!tmp)
            continue;
        if (!s || tmp->hit > s->hit)
        {
            if (s)
            {
                freePath(s->path);
                free(s);
            }
            s = tmp;
        }
        else
        {
            freePath(tmp->path);
            free(tmp);
        }
    }
    return s;
}

/*
Score Managment Functions
*/
static void getScoresFilePath(char *outPath, size_t outSize, bool forWrite)
{
    FILE *probe = fopen(SCORES_FILE_PATH, forWrite ? "a" : "r");
    if (probe != NULL)
    {
        fclose(probe);
        snprintf(outPath, outSize, "%s", SCORES_FILE_PATH);
        return;
    }

    char *prefPath = SDL_GetPrefPath("USTHB", "PathBall");
    if (prefPath != NULL)
    {
        snprintf(outPath, outSize, "%sscores.txt", prefPath);
        SDL_free(prefPath);
        return;
    }

    snprintf(outPath, outSize, "%s", SCORES_FILE_PATH);
}

void insertScore(player current)
{
    char path[512];
    getScoresFilePath(path, sizeof(path), true);
    FILE *file = fopen(path, "a");

    // Check if the file was opened successfully
    if (file == NULL)
    {
        printf("Error opening file!\n");
        return;
    }

    // Write the player's information to the file
    fprintf(file, "%d,%d-%d-%d,%s\n", current.score, current.date.day, current.date.month, current.date.year, current.name);

    // Close the file
    fclose(file);
}

void sortTopPlayers(player arr[])
{
    for (int i = 0; i < 4; i++)
    {
        for (int j = 0; j < 4 - i; j++)
        {
            // If the element found is greater than the next element, swap them
            if (arr[j].score < arr[j + 1].score)
            {
                // Swap elements
                player temp = arr[j];
                arr[j] = arr[j + 1];
                arr[j + 1] = temp;
            }
        }
    }
}

void getTopPlayers(player players[])
{
    for (int i = 0; i < 5; i++)
    {
        players[i].score = 0;
        players[i].date = (date_t){0, 0, 0};
        strcpy(players[i].name, "empty");
    }

    char path[512];
    getScoresFilePath(path, sizeof(path), false);
    FILE *file = fopen(path, "r");
    if (file == NULL)
    {
        return;
    }

    player current;
    char line[128];
    while (fgets(line, sizeof(line), file) != NULL)
    {
        memset(&current, 0, sizeof(current));
        if (sscanf(line, "%d,%d-%d-%d,%20[^\r\n]",
                   &current.score,
                   &current.date.day,
                   &current.date.month,
                   &current.date.year,
                   current.name) != 5)
        {
            continue;
        }

        if (current.score <= players[4].score)
            continue;

        bool duplicate = false;
        for (int i = 0; i < 5; i++)
        {
            if (current.score == players[i].score &&
                strcmp(current.name, players[i].name) == 0 &&
                current.date.day == players[i].date.day &&
                current.date.month == players[i].date.month &&
                current.date.year == players[i].date.year)
            {
                duplicate = true;
                break;
            }
        }
        if (!duplicate)
        {
            players[4] = current;
            sortTopPlayers(players);
        }
    }

    fclose(file);
}

/*
game part
*/
void loadAllSounds(game *Game)
{
    Game->sounds.click = loadSoundEffect(CLICK_SOUND_PATH);
    Game->sounds.win = loadSoundEffect(WIN_SOUND_PATH);
    Game->sounds.lose = loadSoundEffect(LOSE_SOUND_PATH);
    Game->sounds.step = loadSoundEffect(STEP_SOUND_PATH);
    Game->sounds.music = loadMusic(MUSIC_PATH);
}
void initGame(game *Game, bool machineMode, bool manualFill, bool playAgain)
{

    Game->level = 1;
    Game->maxLevel = Game->level;

    Game->winStreak = 0;
    Game->loseStreak = 0;
    Game->player.score = 0;
    Game->machineMode = machineMode;
    Game->manualFill = manualFill;
    if (manualFill && !machineMode)
        exit(1);

    // random name
    if (!machineMode && !playAgain)
    {
        snprintf(Game->player.name, sizeof(Game->player.name), "Player%d", randomInt(1, 1000));
        SDL_StartTextInput();
    }
    else if (machineMode)
        snprintf(Game->player.name, sizeof(Game->player.name), "Machine");

    Game->player.date = getCurrentDate();

    // Game->state = machineMode ? manualFill ? Filling : Memorizing : TextInput;

    if (machineMode)
        Game->state = manualFill ? Filling : Memorizing;
    else
        Game->state = playAgain ? Memorizing : TextInput;

    Game->helpers.memorizingStartTime = 0;
    Game->helpers.pauseTime = 0;
    Game->helpers.selectedI = -1;
    Game->helpers.selectedJ = -1;
    Game->helpers.selected = -1;
    Game->helpers.prevState = Game->state;
    Game->helpers.win = 0;
    Game->helpers.filledObstacles = 0;
    Game->helpers.savedScore = false;
    Game->helpers.filledMachineMatrix = false;
    Game->helpers.updatedTopPlayers = false;
    Game->helpers.currentPath = NULL;
    Game->helpers.pathDrawStartTime = 0;
    Game->helpers.pathEndCircleTime = 0;
    Game->helpers.machineModeSelectingTime = 0;
    Game->helpers.selectedMachineStart = false;
    Game->helpers.pushedMachineChoice = false;
    Game->helpers.machineSelectRetries = 0;
    Game->helpers.skipPath = false;
    SDL_FlushEvent(SDL_USEREVENT);

    if (Game->solution != NULL)
    {
        freePath(Game->solution->path);
        free(Game->solution);
        Game->solution = NULL;
    }

    if (!Game->manualFill)
        Game->solution = setupMatrix(Game->level + 5, Game->matrix);
    else
    {
        initializeMatrix(Game->level + 5, Game->matrix);
        Game->solution = NULL;
    }
    Game->helpers.gameStartTime = SDL_GetTicks();

    printMatrix(Game->level + 5, Game->matrix);
}

void updateLevelAndScore(game *Game)
{
    if (Game->helpers.win == 0)
        return;

    if (Game->helpers.win == 1)
    {
        int addedScore = Game->solution->noHit * 5 + Game->solution->hit * 10 + 100 * Game->level + Game->winStreak * 10;
        if (Game->level == Game->maxLevel)
            Game->player.score += addedScore;
        Game->winStreak++;
        Game->loseStreak = 0;
    }
    else if (Game->helpers.win == -1)
    {
        Game->loseStreak++;
        Game->winStreak = 0;
    }

    if (Game->winStreak % 3 == 0 && Game->winStreak != 0)
    {
        Game->level++;
        Game->loseStreak = 0;

        if (Game->level > Game->maxLevel)
            Game->maxLevel = Game->level;
    }

    if (Game->loseStreak == 3)
    {
        Game->level--;
        Game->winStreak = 0;
        Game->loseStreak = 0;
    }
    Game->helpers.win = 0;
    Game->helpers.filledMachineMatrix = false;
    Game->helpers.selectedI = -1;
    Game->helpers.selectedJ = -1;
    Game->helpers.selected = -1;
    Game->helpers.filledObstacles = 0;
    Game->helpers.memorizingStartTime = 0;
    Game->helpers.pathDrawStartTime = 0;
    Game->helpers.pathEndCircleTime = 0;
    Game->helpers.machineModeSelectingTime = 0;
    Game->helpers.currentPath = NULL;
    Game->helpers.selectedMachineStart = false;
    Game->helpers.pushedMachineChoice = false;
    Game->helpers.machineSelectRetries = 0;
    Game->helpers.skipPath = false;
    SDL_FlushEvent(SDL_USEREVENT);

    if (Game->solution != NULL)
    {
        freePath(Game->solution->path);
        free(Game->solution);
        Game->solution = NULL;
    }
    if (Game->level != 0 && Game->level != MAX_LEVEL)
    {
        if (!Game->manualFill)
            Game->solution = setupMatrix(Game->level + 5, Game->matrix);
        else
        {
            initializeMatrix(Game->level + 5, Game->matrix);
            Game->solution = NULL;
            Game->helpers.filledObstacles = 0;
        }
    }
    printMatrix(Game->level + 5, Game->matrix);
}

/*
Utility Functions (not in util.c because of recursive includes)
*/

void freePath(path *p)
{
    while (p != NULL)
    {
        path *tmp = p;
        p = p->next;
        free(tmp);
    }
}

void printMatrix(int n, int matrix[MAX_N][MAX_N])
{
    printf("+---");
    for (int j = 0; j < n; j++)
    {
        printf("----");
    }
    printf("--+\n");

    for (int i = 0; i < n; i++)
    {
        for (int j = 0; j < n; j++)
        {
            if (j == 0)
            {
                printf("| ");
            }
            printf("%2d | ", matrix[i][j]);
        }

        printf("\n+---");
        for (int j = 0; j < n; j++)
        {
            printf("----");
        }
        printf("--+\n");
    }
}