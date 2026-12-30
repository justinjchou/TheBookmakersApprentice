#pragma once
#include <SDL3/SDL.h>
#include <cjson/cJSON.h>

#define LANG_COUNT 10
// #define ANSWER_LANG 6
#define MAX_WORDS 2000

extern const char *lang_codes[LANG_COUNT];
extern const char *lang_codes_bold[LANG_COUNT];
extern char lang_names[LANG_COUNT][64];
extern char word_target[LANG_COUNT][MAX_WORDS][128];
extern int word_count[LANG_COUNT];

SDL_AppResult json_wordbank(void);
