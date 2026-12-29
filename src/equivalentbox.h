#pragma once
#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>
#include "json_wordbank.h"

bool EquivBox_Init(TTF_TextEngine *engine, TTF_Font *fonts[LANG_COUNT]);
void EquivBox_SetWord(int word);
void EquivBox_Draw(SDL_Renderer *renderer, float window_w, float window_h);
void EquivBox_Quit(void);
