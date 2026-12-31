#include "cache.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define MAX_FONT_CACHE 16
#define MAX_IMAGE_CACHE 32
#define MAX_TEXT_CACHE 128  /* must be a power of 2 */
#define MAX_WIDTH_CACHE 128 /* must be a power of 2 */
#define MAX_CACHED_TEXT_LEN 128
#define MAX_CACHED_PATH_LEN 128

typedef struct FontCacheEntry
{
    char path[MAX_CACHED_PATH_LEN];
    int size;
    TTF_Font *font;
} FontCacheEntry;

typedef struct ImageCacheEntry
{
    char path[MAX_CACHED_PATH_LEN];
    SDL_Texture *texture;
} ImageCacheEntry;

typedef struct TextCacheEntry
{
    uint32_t hash;
    char fontPath[MAX_CACHED_PATH_LEN];
    char text[MAX_CACHED_TEXT_LEN];
    int size;
    SDL_Color color;
    SDL_Texture *texture;
    int w;
    int h;
} TextCacheEntry;

typedef struct WidthCacheEntry
{
    uint32_t hash;
    char fontPath[MAX_CACHED_PATH_LEN];
    char text[MAX_CACHED_TEXT_LEN];
    int size;
    int width;
    bool used;
} WidthCacheEntry;

static FontCacheEntry g_fontCache[MAX_FONT_CACHE];
static int g_fontCacheCount = 0;

static ImageCacheEntry g_imageCache[MAX_IMAGE_CACHE];
static int g_imageCacheCount = 0;

static TextCacheEntry g_textCache[MAX_TEXT_CACHE];
static WidthCacheEntry g_widthCache[MAX_WIDTH_CACHE];

static SDL_Texture *g_bgTexture = NULL;
static bool g_bgCacheFailed = false;

static uint32_t fnv1aHashBytes(uint32_t h, const void *data, size_t len)
{
    const unsigned char *bytes = (const unsigned char *)data;
    for (size_t i = 0; i < len; i++)
    {
        h ^= (uint32_t)bytes[i];
        h *= 16777619u;
    }
    return h;
}

static uint32_t hashTextKey(const char *fontPath, const char *text, int size, SDL_Color color)
{
    uint32_t h = 2166136261u;
    h = fnv1aHashBytes(h, fontPath, strlen(fontPath) + 1);
    h = fnv1aHashBytes(h, text, strlen(text) + 1);
    h = fnv1aHashBytes(h, &size, sizeof(size));
    h = fnv1aHashBytes(h, &color, sizeof(color));
    return h;
}

static uint32_t hashWidthKey(const char *fontPath, const char *text, int size)
{
    uint32_t h = 2166136261u;
    h = fnv1aHashBytes(h, fontPath, strlen(fontPath) + 1);
    h = fnv1aHashBytes(h, text, strlen(text) + 1);
    h = fnv1aHashBytes(h, &size, sizeof(size));
    return h;
}

static void copyTruncated(char *dst, size_t dstSize, const char *src)
{
    size_t len = strlen(src);
    if (len >= dstSize)
        len = dstSize - 1;
    memcpy(dst, src, len);
    dst[len] = '\0';
}

TTF_Font *cacheGetFont(const char *fontPath, int size, bool *outOwned)
{
    if (outOwned)
        *outOwned = false;
    if (!fontPath || fontPath[0] == '\0')
        return NULL;

    for (int i = 0; i < g_fontCacheCount; i++)
    {
        if (g_fontCache[i].size == size && strcmp(g_fontCache[i].path, fontPath) == 0)
            return g_fontCache[i].font;
    }

    TTF_Font *font = TTF_OpenFont(fontPath, size);
    if (!font)
    {
        printf("TTF_OpenFont Error: %s\n", TTF_GetError());
        return NULL;
    }

    if (g_fontCacheCount < MAX_FONT_CACHE && strlen(fontPath) < MAX_CACHED_PATH_LEN)
    {
        copyTruncated(g_fontCache[g_fontCacheCount].path, MAX_CACHED_PATH_LEN, fontPath);
        g_fontCache[g_fontCacheCount].size = size;
        g_fontCache[g_fontCacheCount].font = font;
        g_fontCacheCount++;
        return font;
    }

    if (outOwned)
        *outOwned = true;
    return font;
}

SDL_Texture *cacheGetImage(SDL_Renderer *renderer, const char *path, bool *outOwned)
{
    if (outOwned)
        *outOwned = false;
    if (!renderer || !path || path[0] == '\0')
        return NULL;

    for (int i = 0; i < g_imageCacheCount; i++)
    {
        if (strcmp(g_imageCache[i].path, path) == 0)
            return g_imageCache[i].texture;
    }

    SDL_Surface *surface = IMG_Load(path);
    if (!surface)
    {
        printf("IMG_Load Error: %s\n", IMG_GetError());
        return NULL;
    }

    SDL_Texture *texture = SDL_CreateTextureFromSurface(renderer, surface);
    SDL_FreeSurface(surface);
    if (!texture)
    {
        printf("SDL_CreateTextureFromSurface Error: %s\n", SDL_GetError());
        return NULL;
    }

    if (g_imageCacheCount < MAX_IMAGE_CACHE && strlen(path) < MAX_CACHED_PATH_LEN)
    {
        copyTruncated(g_imageCache[g_imageCacheCount].path, MAX_CACHED_PATH_LEN, path);
        g_imageCache[g_imageCacheCount].texture = texture;
        g_imageCacheCount++;
        return texture;
    }

    if (outOwned)
        *outOwned = true;
    return texture;
}

void cacheRenderText(SDL_Renderer *renderer, const char *fontPath, const char *text, int x, int y, int size, SDL_Color color)
{
    if (!renderer || !fontPath || !text || text[0] == '\0')
        return;

    bool canCache = strlen(text) < MAX_CACHED_TEXT_LEN && strlen(fontPath) < MAX_CACHED_PATH_LEN;
    uint32_t hash = 0;
    size_t slotIdx = 0;

    if (canCache)
    {
        hash = hashTextKey(fontPath, text, size, color);
        slotIdx = hash & (MAX_TEXT_CACHE - 1);
        TextCacheEntry *entry = &g_textCache[slotIdx];
        if (entry->texture &&
            entry->hash == hash &&
            entry->size == size &&
            entry->color.r == color.r && entry->color.g == color.g &&
            entry->color.b == color.b && entry->color.a == color.a &&
            strcmp(entry->text, text) == 0 &&
            strcmp(entry->fontPath, fontPath) == 0)
        {
            SDL_Rect rect = {x, y, entry->w, entry->h};
            SDL_RenderCopy(renderer, entry->texture, NULL, &rect);
            return;
        }
    }

    bool ownFont = false;
    TTF_Font *font = cacheGetFont(fontPath, size, &ownFont);
    if (!font)
        return;

    SDL_Surface *surface = TTF_RenderUTF8_Solid(font, text, color);
    if (ownFont)
        TTF_CloseFont(font);
    if (!surface)
        return;

    SDL_Texture *texture = SDL_CreateTextureFromSurface(renderer, surface);
    int w = surface->w;
    int h = surface->h;
    SDL_FreeSurface(surface);
    if (!texture)
        return;

    SDL_Rect rect = {x, y, w, h};
    SDL_RenderCopy(renderer, texture, NULL, &rect);

    if (canCache)
    {
        TextCacheEntry *slot = &g_textCache[slotIdx];
        if (slot->texture)
            SDL_DestroyTexture(slot->texture);
        slot->hash = hash;
        copyTruncated(slot->fontPath, MAX_CACHED_PATH_LEN, fontPath);
        copyTruncated(slot->text, MAX_CACHED_TEXT_LEN, text);
        slot->size = size;
        slot->color = color;
        slot->texture = texture;
        slot->w = w;
        slot->h = h;
    }
    else
    {
        SDL_DestroyTexture(texture);
    }
}

int cacheMeasureTextWidth(const char *fontPath, const char *text, int size)
{
    if (!fontPath || !text || text[0] == '\0')
        return 0;

    bool canCache = strlen(text) < MAX_CACHED_TEXT_LEN && strlen(fontPath) < MAX_CACHED_PATH_LEN;
    uint32_t hash = 0;
    size_t slotIdx = 0;

    if (canCache)
    {
        hash = hashWidthKey(fontPath, text, size);
        slotIdx = hash & (MAX_WIDTH_CACHE - 1);
        WidthCacheEntry *entry = &g_widthCache[slotIdx];
        if (entry->used &&
            entry->hash == hash &&
            entry->size == size &&
            strcmp(entry->text, text) == 0 &&
            strcmp(entry->fontPath, fontPath) == 0)
        {
            return entry->width;
        }
    }

    bool ownFont = false;
    TTF_Font *font = cacheGetFont(fontPath, size, &ownFont);
    if (!font)
        return 0;

    int w = 0, h = 0;
    TTF_SizeText(font, text, &w, &h);
    if (ownFont)
        TTF_CloseFont(font);

    if (canCache)
    {
        WidthCacheEntry *slot = &g_widthCache[slotIdx];
        slot->hash = hash;
        copyTruncated(slot->fontPath, MAX_CACHED_PATH_LEN, fontPath);
        copyTruncated(slot->text, MAX_CACHED_TEXT_LEN, text);
        slot->size = size;
        slot->width = w;
        slot->used = true;
    }
    return w;
}

SDL_Texture *cacheGetBackground(SDL_Renderer *renderer, int width, int height, void (*drawFn)(SDL_Renderer *))
{
    if (g_bgTexture)
        return g_bgTexture;
    if (g_bgCacheFailed || !renderer || !drawFn)
        return NULL;

    SDL_Texture *tex = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET, width, height);
    if (!tex)
    {
        g_bgCacheFailed = true;
        return NULL;
    }

    SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);
    SDL_Texture *prevTarget = SDL_GetRenderTarget(renderer);
    if (SDL_SetRenderTarget(renderer, tex) != 0)
    {
        SDL_DestroyTexture(tex);
        g_bgCacheFailed = true;
        return NULL;
    }

    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 0);
    SDL_RenderClear(renderer);
    drawFn(renderer);
    SDL_SetRenderTarget(renderer, prevTarget);

    g_bgTexture = tex;
    return g_bgTexture;
}

void clearDrawCache(void)
{
    for (int i = 0; i < MAX_TEXT_CACHE; i++)
    {
        if (g_textCache[i].texture)
        {
            SDL_DestroyTexture(g_textCache[i].texture);
            g_textCache[i].texture = NULL;
        }
        g_textCache[i].text[0] = '\0';
        g_textCache[i].hash = 0;
    }

    for (int i = 0; i < MAX_WIDTH_CACHE; i++)
    {
        g_widthCache[i].used = false;
        g_widthCache[i].hash = 0;
    }

    for (int i = 0; i < g_imageCacheCount; i++)
    {
        if (g_imageCache[i].texture)
        {
            SDL_DestroyTexture(g_imageCache[i].texture);
            g_imageCache[i].texture = NULL;
        }
    }
    g_imageCacheCount = 0;

    for (int i = 0; i < g_fontCacheCount; i++)
    {
        if (g_fontCache[i].font)
        {
            TTF_CloseFont(g_fontCache[i].font);
            g_fontCache[i].font = NULL;
        }
    }
    g_fontCacheCount = 0;

    if (g_bgTexture)
    {
        SDL_DestroyTexture(g_bgTexture);
        g_bgTexture = NULL;
    }
    g_bgCacheFailed = false;
}
