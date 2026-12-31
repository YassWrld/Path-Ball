#pragma once

#include <stdbool.h>
#include <stddef.h>

#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <SDL2/SDL_ttf.h>

/**
 * @brief Returns a cached TTF_Font* for (fontPath, size), loading from disk on first use.
 *
 * @param fontPath Path to the font file.
 * @param size Font point size.
 * @param outOwned Set to true if the caller must close the returned font (cache full).
 * @return TTF_Font* or NULL on failure.
 */
TTF_Font *cacheGetFont(const char *fontPath, int size, bool *outOwned);

/**
 * @brief Returns a cached SDL_Texture* for an image file, loading from disk on first use.
 *
 * @param renderer Active SDL_Renderer.
 * @param path Path to the image file.
 * @param outOwned Set to true if the caller must destroy the returned texture (cache full).
 * @return SDL_Texture* or NULL on failure.
 */
SDL_Texture *cacheGetImage(SDL_Renderer *renderer, const char *path, bool *outOwned);

/**
 * @brief Renders UTF-8 text using an O(1) hash-indexed texture cache.
 */
void cacheRenderText(SDL_Renderer *renderer, const char *fontPath, const char *text, int x, int y, int size, SDL_Color color);

/**
 * @brief Returns cached text width in pixels using an O(1) hash-indexed width cache.
 */
int cacheMeasureTextWidth(const char *fontPath, const char *text, int size);

/**
 * @brief Returns (or creates via drawFn) a cached target texture for the background.
 */
SDL_Texture *cacheGetBackground(SDL_Renderer *renderer, int width, int height, void (*drawFn)(SDL_Renderer *));

/**
 * @brief Releases all cached fonts, images, text textures, and background texture.
 */
void clearDrawCache(void);
