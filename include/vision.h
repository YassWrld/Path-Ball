#pragma once

#include <stdbool.h>
#include <SDL2/SDL.h>

#include "logic.h"

/**
 * @brief Machine mode: scans the rendered grid once and populates matrix with bumper positions.
 */
void machineModeMemorize(SDL_Renderer *renderer, int n, int matrix[MAX_N][MAX_N]);

/**
 * @brief Machine mode: scans border circles for the start port and solves matrix.
 *
 * @return true if a valid start port was detected and solved, false otherwise.
 */
bool machineModeSelecting(SDL_Renderer *renderer, int n, int matrix[MAX_N][MAX_N], int *selectI, int *selectJ);

/**
 * @brief Machine mode: pushes a single virtual SDL_USEREVENT click after MACHINE_SELECTING_TIME.
 */
void machineModeChoosing(SDL_Renderer *renderer, game *Game);

/**
 * @brief Converts screen coordinates (clickX, clickY) to matrix indices (i, j).
 */
void getMatrixClick(SDL_Renderer *renderer, int clickX, int clickY, int n, int *i, int *j, bool *isOutside);

/**
 * @brief Reads a single pixel color from the renderer target.
 */
SDL_Color getPixelColor(SDL_Renderer *renderer, int pixel_X, int pixel_Y);

/**
 * @brief Exact RGBA equality check.
 */
bool compareColor(SDL_Color color, int r, int g, int b, int a);

/**
 * @brief Approximate RGB match within per-channel tolerance (requires alpha >= 240).
 */
bool matchColorApprox(SDL_Color color, int r, int g, int b, int tolerance);
