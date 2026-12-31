#include "renderers.h"

void updateGameState(SDL_Renderer *renderer, screen Screen, game *Game)
{
    if (Screen != PlayerGameMode && Screen != MachineGameMode)
        return;

    switch (Game->state)
    {
    case Memorizing:
        if (Game->helpers.memorizingStartTime == 0)
            Game->helpers.memorizingStartTime = SDL_GetTicks();

        if (SDL_GetTicks() - Game->helpers.memorizingStartTime > MEMORIZING_TIME)
        {
            Game->state = Selecting;
            Game->helpers.memorizingStartTime = 0;
        }
        break;

    case Selecting:
        if (Game->machineMode && Game->helpers.filledMachineMatrix && Game->helpers.selectedMachineStart)
        {
            machineModeChoosing(renderer, Game);
        }
        break;

    default:
        break;
    }
}

void renderScreens(SDL_Renderer *renderer, screen Screen, game *Game)
{
    SDL_SetRenderDrawColor(renderer, BACKGROUND_COLOR);
    SDL_RenderClear(renderer);

    drawBlurredBackground(renderer);

    switch (Screen)
    {
    case MainMenu:
        renderMainMenuScreen(renderer, Game);
        break;

    case ChooseMachineGameMode:
        renderChooseMachineGameModeScreen(renderer, Game);
        break;
    case PlayerGameMode:
    case MachineGameMode:
        renderGameModeScreen(renderer, Game);
        break;
    case TopPlayers:
        renderTopPlayersScreen(renderer, Game);
        break;

    case Credits:
        renderCreditsScreen(renderer, Game);
        break;
    }
    SDL_RenderPresent(renderer);
}

void renderGameModeScreen(SDL_Renderer *renderer, game *Game)
{
    switch (Game->state)
    {
    case TextInput:
        drawTextInput(renderer, Game);
        break;

    case Filling:
        drawGrid(renderer, Game);
        drawSideBar(renderer, Game);
        break;

    case Memorizing:
        drawGrid(renderer, Game);
        drawSideBar(renderer, Game);
        /* Machine vision must inspect the rendered grid backbuffer before present */
        if (Game->machineMode && !Game->helpers.filledMachineMatrix)
        {
            machineModeMemorize(renderer, Game->level + 5, Game->machineMatrix);
            Game->helpers.filledMachineMatrix = true;
        }
        break;

    case Selecting:
        drawGrid(renderer, Game);
        drawSideBar(renderer, Game);
        /* Machine vision must inspect the rendered start circle before present */
        if (Game->machineMode && Game->helpers.filledMachineMatrix && !Game->helpers.selectedMachineStart)
        {
            if (machineModeSelecting(renderer, Game->level + 5, Game->machineMatrix, &Game->helpers.selectedI, &Game->helpers.selectedJ))
            {
                Game->helpers.selectedMachineStart = true;
                Game->helpers.pushedMachineChoice = false;
                Game->helpers.machineSelectRetries = 0;
            }
            else
            {
                Game->helpers.machineSelectRetries++;
                if (Game->helpers.machineSelectRetries > 30)
                {
                    fprintf(stderr, "Machine mode failed to detect start circle; advancing safely.\n");
                    Game->helpers.machineSelectRetries = 0;
                    if (Game->solution)
                    {
                        Game->helpers.selectedI = Game->solution->endI;
                        Game->helpers.selectedJ = Game->solution->endJ;
                        Game->helpers.selectedMachineStart = true;
                        Game->helpers.pushedMachineChoice = false;
                    }
                }
            }
        }
        break;

    case Result:
    {
        drawGrid(renderer, Game);
        drawSideBar(renderer, Game);

        bool isLast = drawPath(renderer, Game);
        if (!isLast && !Game->helpers.skipPath)
            break;

        updateLevelAndScore(Game);

        Game->state = (Game->level == 0 || Game->level == MAX_LEVEL)
                          ? GameOver
                          : (Game->manualFill ? Filling : Memorizing);

        if (Game->state == GameOver && !Game->helpers.savedScore && !Game->machineMode && Game->player.score != 0)
        {
            insertScore(Game->player);
            Game->helpers.updatedTopPlayers = true;
            Game->helpers.savedScore = true;
        }
        break;
    }

    case Pause:
        drawPause(renderer, Game);
        break;

    case GameOver:
        drawGameOver(renderer, Game);
        break;
    }
}

void renderMainMenuScreen(SDL_Renderer *renderer, game *Game)
{
    drawMainMenu(renderer, Game);
}

void renderTopPlayersScreen(SDL_Renderer *renderer, game *Game)
{
    drawTopPlayers(renderer, Game);
}

void renderChooseMachineGameModeScreen(SDL_Renderer *renderer, game *Game)
{
    drawChooseMachineGameMode(renderer, Game);
}

void renderCreditsScreen(SDL_Renderer *renderer, game *Game)
{
    drawCredits(renderer, Game);
}
