#pragma once
#include "../game/game.h"
#include <SDL3/SDL.h>
extern SDL_Window* gWindow;
void handleEvent(Game& g, const SDL_Event& e);
