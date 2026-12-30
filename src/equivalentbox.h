#pragma once
#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>
#include "json_wordbank.h"

// Sets up the box and showws the first word. 
bool EquivBox_Init(TTF_TextEngine *engine, TTF_Font *fonts[LANG_COUNT], TTF_Font *fonts_bold[LANG_COUNT], int lang_current);
// Shows the word
void EquivBox_SetWord(int word, int lang_current);
// Resizes the text and spacing. 1 is normal, 2 is double.
void EquivBox_SetScale(float scale);
// Draws the equivalent box
void EquivBox_Draw(SDL_Renderer *renderer, float window_w, float window_h, int lang_current);
// Frees everyting
void EquivBox_Quit(void);
