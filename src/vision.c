#include "vision.h"
#include "draw.h"

#include <stdint.h>
#include <stdlib.h>

static SDL_Surface *readGridSurface(SDL_Renderer *renderer)
{
    if (!renderer)
        return NULL;

    SDL_Surface *surface = SDL_CreateRGBSurfaceWithFormat(0, GRID_SIZE, GRID_SIZE, 32, SDL_PIXELFORMAT_ARGB8888);
    if (!surface)
        return NULL;

    SDL_Rect rect = {OFFSET, OFFSET, GRID_SIZE, GRID_SIZE};
    if (SDL_RenderReadPixels(renderer, &rect, SDL_PIXELFORMAT_ARGB8888, surface->pixels, surface->pitch) != 0)
    {
        SDL_FreeSurface(surface);
        return NULL;
    }
    return surface;
}

static SDL_Color sampleGridSurface(SDL_Surface *surface, int windowX, int windowY)
{
    SDL_Color color = {0, 0, 0, 0};
    if (!surface)
        return color;

    int sx = windowX - OFFSET;
    int sy = windowY - OFFSET;
    if (sx < 0 || sx >= surface->w || sy < 0 || sy >= surface->h)
        return color;

    Uint8 *row = (Uint8 *)surface->pixels + sy * surface->pitch;
    Uint32 pixelData = ((Uint32 *)row)[sx];
    SDL_GetRGBA(pixelData, surface->format, &color.r, &color.g, &color.b, &color.a);
    return color;
}

SDL_Color getPixelColor(SDL_Renderer *renderer, int pixel_X, int pixel_Y)
{
    SDL_Color pixelColor = {0, 0, 0, 0};
    if (!renderer || pixel_X < 0 || pixel_X >= WINDOW_WIDTH || pixel_Y < 0 || pixel_Y >= WINDOW_HEIGHT)
        return pixelColor;

    SDL_Surface *surface = SDL_CreateRGBSurfaceWithFormat(0, 1, 1, 32, SDL_PIXELFORMAT_ARGB8888);
    if (!surface)
        return pixelColor;

    SDL_Rect rect = {pixel_X, pixel_Y, 1, 1};
    if (SDL_RenderReadPixels(renderer, &rect, SDL_PIXELFORMAT_ARGB8888, surface->pixels, surface->pitch) == 0)
    {
        Uint32 pixelData = *(Uint32 *)surface->pixels;
        SDL_GetRGBA(pixelData, surface->format, &pixelColor.r, &pixelColor.g, &pixelColor.b, &pixelColor.a);
    }

    SDL_FreeSurface(surface);
    return pixelColor;
}

void machineModeMemorize(SDL_Renderer *renderer, int n, int matrix[MAX_N][MAX_N])
{
    int cellSize = GRID_SIZE / n;
    initializeMatrix(n, matrix);

    SDL_Surface *gridSurface = readGridSurface(renderer);
    const int tolerance = 12;

    for (int i = 1; i < n - 1; i++)
    {
        for (int j = 1; j < n - 1; j++)
        {
            int x = OFFSET + j * cellSize + cellSize / 2 + THICKNESS / 2;
            int y = OFFSET + i * cellSize + cellSize / 2 + THICKNESS / 2;

            SDL_Color color = gridSurface ? sampleGridSurface(gridSurface, x, y) : getPixelColor(renderer, x, y);
            if (!matchColorApprox(color, 227, 180, 122, tolerance))
            {
                matrix[i][j] = 0;
                continue;
            }

            int of = cellSize / 4;
            color = gridSurface ? sampleGridSurface(gridSurface, x - of, y + of) : getPixelColor(renderer, x - of, y + of);
            bool isUp = matchColorApprox(color, 227, 180, 122, tolerance);
            matrix[i][j] = isUp ? 1 : -1;
        }
    }

    if (gridSurface)
        SDL_FreeSurface(gridSurface);
}

bool machineModeSelecting(SDL_Renderer *renderer, int n, int matrix[MAX_N][MAX_N], int *selectI, int *selectJ)
{
    if (!selectI || !selectJ || n < 3)
        return false;

    int cellSize = GRID_SIZE / n;
    int startI = -1, startJ = -1;
    bool foundStart = false;

    SDL_Surface *gridSurface = readGridSurface(renderer);
    const int tolerance = 12;

    for (int i = 1; i < n - 1 && !foundStart; i++)
    {
        for (int j = 0; j < n; j++)
        {
            if (j > 0 && j < n - 1)
                continue;
            int x = OFFSET + j * cellSize + cellSize / 2 + THICKNESS / 2;
            int y = OFFSET + i * cellSize + cellSize / 2 + THICKNESS / 2;

            SDL_Color color1 = gridSurface ? sampleGridSurface(gridSurface, x, y) : getPixelColor(renderer, x, y);
            SDL_Color color2 = gridSurface ? sampleGridSurface(gridSurface, y, x) : getPixelColor(renderer, y, x);
            bool isStart1 = matchColorApprox(color1, 0, 169, 157, tolerance);
            bool isStart2 = matchColorApprox(color2, 0, 169, 157, tolerance);
            if (isStart1 || isStart2)
            {
                startI = isStart1 ? i : j;
                startJ = isStart1 ? j : i;
                foundStart = true;
                break;
            }
        }
    }

    if (gridSurface)
        SDL_FreeSurface(gridSurface);

    if (!foundStart)
    {
        *selectI = -1;
        *selectJ = -1;
        return false;
    }

    solution *s = solveMatrix(matrix[startI][startJ], 0, n, matrix);
    if (!s)
    {
        *selectI = -1;
        *selectJ = -1;
        return false;
    }

    freePath(s->path);
    *selectI = s->endI;
    *selectJ = s->endJ;
    free(s);
    return true;
}

void machineModeChoosing(SDL_Renderer *renderer, game *Game)
{
    (void)renderer;
    if (!Game || Game->helpers.pushedMachineChoice)
        return;

    if (Game->helpers.selectedI < 0 || Game->helpers.selectedJ < 0)
        return;

    if (Game->helpers.machineModeSelectingTime == 0)
        Game->helpers.machineModeSelectingTime = SDL_GetTicks();

    if ((SDL_GetTicks() - Game->helpers.machineModeSelectingTime) < MACHINE_SELECTING_TIME)
        return;

    int n = Game->level + 5;
    int cellSize = GRID_SIZE / n;
    SDL_Event e;
    SDL_zero(e);
    e.type = SDL_USEREVENT;
    e.user.code = 139;
    int endX = Game->helpers.selectedJ * cellSize + OFFSET + cellSize / 2 + THICKNESS / 2;
    int endY = Game->helpers.selectedI * cellSize + OFFSET + cellSize / 2 + THICKNESS / 2;
    e.user.data1 = (void *)(intptr_t)endX;
    e.user.data2 = (void *)(intptr_t)endY;
    SDL_PushEvent(&e);
    Game->helpers.pushedMachineChoice = true;
}

void getMatrixClick(SDL_Renderer *renderer, int clickX, int clickY, int n, int *i, int *j, bool *isOutside)
{
    (void)renderer;
    if (isOutside)
        *isOutside = false;

    if (!i || !j)
        return;

    if (n <= 0)
    {
        *i = -1;
        *j = -1;
        return;
    }

    int cellSize = GRID_SIZE / n;
    int gridPx = cellSize * n;
    if (clickX <= OFFSET || clickX >= OFFSET + gridPx || clickY <= OFFSET || clickY >= OFFSET + gridPx)
    {
        *i = -1;
        *j = -1;
        return;
    }

    *j = (clickX - OFFSET) / cellSize;
    *i = (clickY - OFFSET) / cellSize;

    bool isCorner = (*i == 0 && *j == 0) || (*i == 0 && *j == n - 1) || (*i == n - 1 && *j == 0) || (*i == n - 1 && *j == n - 1);
    bool out = *i == 0 || *i == n - 1 || *j == 0 || *j == n - 1;
    if (isCorner)
    {
        *i = -1;
        *j = -1;
        return;
    }
    if (isOutside)
        *isOutside = out;
    if (!out)
        return;

    int x = OFFSET + *j * cellSize + cellSize / 2 + THICKNESS / 2;
    int y = OFFSET + *i * cellSize + cellSize / 2 + THICKNESS / 2;
    int radius = cellSize / 3;

    if (clickX < x - radius || clickX > x + radius || clickY < y - radius || clickY > y + radius)
    {
        *i = -1;
        *j = -1;
        if (isOutside)
            *isOutside = false;
        return;
    }
}

bool compareColor(SDL_Color color, int r, int g, int b, int a)
{
    return (r == color.r) && (g == color.g) && (b == color.b) && (a == color.a);
}

bool matchColorApprox(SDL_Color color, int r, int g, int b, int tolerance)
{
    int dr = (int)color.r - r;
    int dg = (int)color.g - g;
    int db = (int)color.b - b;
    if (dr < 0)
        dr = -dr;
    if (dg < 0)
        dg = -dg;
    if (db < 0)
        db = -db;
    return dr <= tolerance && dg <= tolerance && db <= tolerance && color.a >= 240;
}
