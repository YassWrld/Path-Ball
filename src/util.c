#include "util.h"
#include <logic.h>

extern void clearDrawCache(void);

extern game Game;

int randomInt(int min, int max)
{
    static bool first = true;

    if (min > max)
        return min;

    if (first)
    {
        srand((unsigned int)time(NULL));
        first = false;
    }
    return rand() % (max - min + 1) + min;
}

bool checkAllowedString(char *str)
{
    if (!str || str[0] == '\0')
        return false;

    size_t len = strlen(str);
    bool isAllowed = false;
    for (size_t i = 0; i < len; i++)
    {
        if (str[i] >= 'a' && str[i] <= 'z')
            isAllowed = true;
        else if (str[i] >= 'A' && str[i] <= 'Z')
            isAllowed = true;
        else if (str[i] >= '0' && str[i] <= '9')
            isAllowed = true;
        else if (str[i] == ' ' || str[i] == '_' || str[i] == '-' || str[i] == '.' || str[i] == '@')
            isAllowed = true;
        else
        {
            isAllowed = false;
            break;
        }
    }
    return isAllowed;
}

date_t getCurrentDate()
{
    date_t currentDate = {1, 1, 1970};
    time_t t;
    struct tm *tm_info;

    time(&t);
    tm_info = localtime(&t);
    if (!tm_info)
        return currentDate;

    currentDate.day = tm_info->tm_mday;
    currentDate.month = tm_info->tm_mon + 1;    // Month is 0-based, so we add 1
    currentDate.year = tm_info->tm_year + 1900; // Years since 1900

    return currentDate;
}

void formatTimeInto(int ms, char *buf, size_t bufSize)
{
    if (!buf || bufSize == 0)
        return;

    if (ms < 0)
        ms = 0;

    int seconds = ms / 1000;
    int minutes = seconds / 60;
    seconds %= 60;
    int hours = minutes / 60;
    minutes %= 60;

    if (hours > 0)
        snprintf(buf, bufSize, "%02dh:%02dm:%02ds", hours, minutes, seconds);
    else if (minutes > 0)
        snprintf(buf, bufSize, "%02dm:%02ds", minutes, seconds);
    else
        snprintf(buf, bufSize, "%02ds", seconds);
}

char *formatTime(int ms)
{
    size_t bufSize = 32;
    char *time = malloc(bufSize);
    if (!time)
        return NULL;

    formatTimeInto(ms, time, bufSize);
    return time;
}

int graycefulDelay(Uint32 ms)
{
    if (ms < 100)
    {
        SDL_Delay(ms);
        return 0;
    }

    int start = SDL_GetTicks();
    SDL_Event e;

    while (SDL_GetTicks() - start < ms)
    {
        int exist = SDL_PollEvent(&e);
        if (!exist)
            continue;

        if (e.type == SDL_QUIT)
        {

            return 1;
        }

        SDL_PushEvent(&e);
    }
    return 0;
}

Mix_Music *loadMusic(char *path)
{
    Mix_Music *music = Mix_LoadMUS(path);
    if (!music)
    {
        printf("Mix_LoadMUS Error: %s\n", Mix_GetError());
        return NULL;
    }

    return music;
}

Mix_Chunk *loadSoundEffect(char *path)
{
    Mix_Chunk *soundEffect = Mix_LoadWAV(path);
    if (!soundEffect)
    {
        printf("Mix_LoadWAV Error: %s\n", Mix_GetError());
        return NULL;
    }
    return soundEffect;
}

void playSoundEffect(Mix_Chunk *soundEffect)
{
    if (!soundEffect)
        return;
    int status = Mix_PlayChannel(-1, soundEffect, 0); // Play the sound effect
    if (status == -1)
    {
        printf("Mix_PlayChannel Error: %s\n", Mix_GetError());
    }
}

void playMusic(Mix_Music *music)
{
    if (!music)
        return;
    int status = Mix_PlayMusic(music, -1); // Play the music
    if (status == -1)
    {
        printf("Mix_PlayMusic Error: %s\n", Mix_GetError());
    }
}

int QuitSDL(SDL_Window **window, SDL_Renderer **renderer)
{
    clearDrawCache();

    if (Game.sounds.music)
        Mix_FreeMusic(Game.sounds.music); // Free the music
    if (Game.sounds.click)
        Mix_FreeChunk(Game.sounds.click); // Free the click sound effect
    if (Game.sounds.win)
        Mix_FreeChunk(Game.sounds.win);   // Free the win sound effect
    if (Game.sounds.lose)
        Mix_FreeChunk(Game.sounds.lose);  // Free the lose sound effect
    if (Game.sounds.step)
        Mix_FreeChunk(Game.sounds.step);  // Free the step sound effect
    Mix_CloseAudio();                     // Close the audio subsystem

    if (*renderer)
        SDL_DestroyRenderer(*renderer); // Destroy the renderer
    if (*window)
        SDL_DestroyWindow(*window);     // Destroy the window
    *renderer = NULL;
    *window = NULL;

    TTF_Quit(); // Quit SDL_ttf
    IMG_Quit(); // Quit SDL_image
    Mix_Quit(); // Quit SDL_mixer
    SDL_Quit(); // Quit SDL

    // Return 0 on success, -1 on failure
    return 0;
}

void InitializeSDL(SDL_Window **window, SDL_Renderer **renderer, char *TITLE, int WIDTH, int HEIGHT, char *ICON_PATH)
{
    if (SDL_Init(SDL_INIT_EVERYTHING) < 0)
    {
        fprintf(stderr, "SDL could not be initialized! SDL Error: %s\n", SDL_GetError());
        // Handle the SDL error and exit or return an error code.
    }

    // Initialize SDL_ttf
    if (TTF_Init() < 0)
    {
        fprintf(stderr, "SDL_ttf could not be initialized! SDL_ttf Error: %s\n", TTF_GetError());
        // Handle the SDL_ttf error and exit or return an error code.
    }

    if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 2048) < 0)
    {
        fprintf(stderr, "SDL_mixer could not be initialized! SDL_mixer Error: %s\n", Mix_GetError());
        // Handle the SDL_mixer error and exit or return an error code.
    }
    else
    {
        Mix_AllocateChannels(16);
    }

    if (IMG_Init(IMG_INIT_PNG) < 0)
    {
        fprintf(stderr, "SDL_image could not be initialized! SDL_image Error: %s\n", IMG_GetError());
        // Handle the SDL_image error and exit or return an error code.
    }
    *window = SDL_CreateWindow(TITLE, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, WIDTH, HEIGHT, 0); // Create a window
    if (!*window)
    {
        fprintf(stderr, "SDL_CreateWindow Error: %s\n", SDL_GetError());
        return;
    }

    *renderer = SDL_CreateRenderer(*window, -1, SDL_RENDERER_ACCELERATED); // Create a renderer
    if (!*renderer)
    {
        *renderer = SDL_CreateRenderer(*window, -1, SDL_RENDERER_SOFTWARE);
    }
    if (!*renderer)
    {
        fprintf(stderr, "SDL_CreateRenderer Error: %s\n", SDL_GetError());
        return;
    }

    SDL_Surface *rawIcon = IMG_Load(ICON_PATH); // Load the icon
    if (rawIcon)
    {
        SDL_Surface *icon = SDL_ConvertSurfaceFormat(rawIcon, SDL_PIXELFORMAT_RGBA8888, 0); // Convert the icon to the right format
        SDL_FreeSurface(rawIcon);
        if (icon)
        {
            SDL_SetWindowIcon(*window, icon); // Set the icon
            SDL_FreeSurface(icon);            // Free the icon surface
        }
    }

    SDL_SetRenderDrawBlendMode(*renderer, SDL_BLENDMODE_BLEND);
    SDL_RegisterEvents(1);               // Register a user event (for machine mode virtual clicks)
    SDL_RenderSetVSync(*renderer, true); // Enable VSync (to cap the frame rate)
}