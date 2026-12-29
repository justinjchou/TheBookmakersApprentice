/*
 * Copyright (C) 2026 Justin Chou <justinjchou@gmail.com>
 *
 * This is where our core game play logic resides.
*/
#define SDL_MAIN_USE_CALLBACKS 1  /* use the callbacks instead of main() */
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <SDL3_ttf/SDL_ttf.h>
#include <stdio.h>
#include <stdlib.h>
#include "string.h"

// Programmer defined headers
#include "editbox.h"
#include "json_wordbank.h"

SDL_Window *window = NULL;
SDL_Renderer *renderer = NULL;

// Constants
const int WIDTH = 1280;
const int HEIGHT = 960;
const float PADDING = 8;
const int RECT_XSIZE = WIDTH / 3;
const int RECT_YSIZE = HEIGHT / 8;

static int word_current = 0;

static TTF_TextEngine *engine = NULL;
TTF_Text *prompts[LANG_COUNT];
static TTF_Font *open_font(const char *name)
{
    const char *base = SDL_GetBasePath();
    if (!base) base = "";

    char path[1024];
    SDL_snprintf(path, sizeof path, "%s../assets/fonts/%s", base, name);

    TTF_Font *f = TTF_OpenFont(path, 48.0f);
    if (!f) 
        SDL_Log("Cannot load %s: %s", path, SDL_GetError());
    return f;
}
static TTF_Font *font, *font_ar, *font_zh_hans, *font_zh_hant, *font_ja, *font_ko;
// Function. static means it can only be used here. TTF_FOnt * is the return type, a pointer to a font. FontForCode is the function's name. const char *code is the input
static TTF_Font *FontForCode(const char *code)
{
    if (SDL_strcmp(code, "ar") == 0) return font_ar;
    if (SDL_strcmp(code, "zh-Hans") == 0) return font_zh_hans;
    if (SDL_strcmp(code, "zh-Hant") == 0) return font_zh_hant;
    if (SDL_strcmp(code, "ja") == 0) return font_ja;
    if (SDL_strcmp(code, "ko") == 0) return font_ko;
    return font;
}

SDL_FRect rect = {
    WIDTH - RECT_XSIZE / 2 - (WIDTH / 2),
    HEIGHT - RECT_YSIZE / 2 - (HEIGHT / 6),
    RECT_XSIZE,
    RECT_YSIZE
};

#define EQUIV_FONT_SIZE 24.0f  // Text size in the equivalents box
#define EQUIV_MARGIN 20.f      // Gap between the box and the window edge
#define EQUIV_PADDING 12.0f    // Gap between the border and the text
#define EQUIV_GAP 6.0f         // Gap between lines

// Small copies of the fonts and words, used only by the equivalents box
static TTF_Font *equiv_fonts[LANG_COUNT];
static TTF_Text *equiv_texts[LANG_COUNT];
static float equiv_widest = 0.0f;

static void DrawEquivalentBox(void)
{
    // No words left, so nothing to show
    if (word_current >= word_count[ANSWER_LANG]) 
        return;

    // Add up the line heights. The width was measured at AppInit
    float total_h = 0.0f;
    for (int i = 0; i < LANG_COUNT; ++i) {
        int h = 0;
        TTF_GetTextSize(equiv_texts[i], NULL, &h);
        total_h += h + EQUIV_GAP;
    }

    // No gap after last line
    total_h -= EQUIV_GAP;

    SDL_FRect equiv_box;
    equiv_box.w = equiv_widest + EQUIV_PADDING * 2;
    equiv_box.h = total_h + EQUIV_PADDING * 2;
    equiv_box.x = WIDTH - EQUIV_MARGIN - equiv_box.w;
    equiv_box.y = HEIGHT - EQUIV_MARGIN - equiv_box.h;

    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    SDL_RenderRect(renderer, &equiv_box);

    // Whole-number positions keep the letters sharp
    float x = SDL_roundf(equiv_box.x + EQUIV_PADDING);
    float y = SDL_roundf(equiv_box.y + EQUIV_PADDING);
    for (int i = 0; i < LANG_COUNT; ++i) {
        if (i == ANSWER_LANG)
            continue;
        int h = 0;
        TTF_GetTextSize(equiv_texts[i], NULL, &h);
        TTF_DrawRendererText(equiv_texts[i], x, y);
        y += h + EQUIV_GAP;
    }
}

/* This function runs once at startup. */
SDL_AppResult SDL_AppInit(void **appstate, int argc, char *argv[])
{
    // Initialize SDL
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        SDL_Log("Couldn't initialize SDL: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    /* Create the window and the logical presentation 8 */
    if (!SDL_CreateWindowAndRenderer("The Bookmaker's Apprentice", WIDTH, HEIGHT, SDL_WINDOW_RESIZABLE, &window, &renderer)) {
        SDL_Log("Couldn't create window/renderer: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    if (!SDL_SetRenderVSync(renderer, 1)) {
        SDL_Log("Failed to enable VSync: %s", SDL_GetError());
    }

    SDL_SetRenderLogicalPresentation(renderer, WIDTH, HEIGHT, SDL_LOGICAL_PRESENTATION_LETTERBOX);

    SDL_SetAppMetadata("The Bookmaker's Apprentice", "0.1", "com.thebookmakersapprentice");

    if (!TTF_Init()) {
        SDL_Log("TTF_Init failed: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    // Initialize text engine
    engine = TTF_CreateRendererTextEngine(renderer);
    if (!engine) {
        SDL_Log("Create text engine failed: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }
    
    font         = open_font("NotoSans-Regular.ttf");
    font_ar      = open_font("NotoSansArabic-Regular.ttf");
    font_zh_hans = open_font("NotoSansSC-Regular.ttf");
    font_zh_hant = open_font("NotoSansTC-Regular.ttf");
    font_ja      = open_font("NotoSansJP-Regular.ttf");
    font_ko      = open_font("NotoSansKR-Regular.ttf");

    if (!font || !font_ar || !font_zh_hans || !font_zh_hant || !font_ja || !font_ko) {
        SDL_Log("Couldn't open a font: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    /* Fallbacks so the edit box can show what the player types */
    TTF_AddFallbackFont(font, font_ar);
    TTF_AddFallbackFont(font, font_ja);
    TTF_AddFallbackFont(font, font_zh_hans);
    TTF_AddFallbackFont(font, font_zh_hant);
    TTF_AddFallbackFont(font, font_ko);

    // Initialize the EditBox
    EditBox *edit = EditBox_Create(window, renderer, engine, font, &rect);
    *appstate = edit;
    EditBox_SetFocus(edit, true);
    TTF_SetTextColor(edit->text, 255, 255, 255, 255);

    if (json_wordbank() == SDL_APP_FAILURE) {
        return SDL_APP_FAILURE;
    }

    for (int i = 0; i < LANG_COUNT; ++i) {
        prompts[i] = TTF_CreateText(engine, FontForCode(lang_codes[i]),
                                    word_target[i][0], 0);
        if (!prompts[i]) {
            SDL_Log("Couldn't create prompt: %s", SDL_GetError());
            return SDL_APP_FAILURE;
        }

        if (SDL_strcmp(lang_codes[i], "ar") == 0) {
            TTF_SetTextDirection(prompts[i], TTF_DIRECTION_RTL);
            TTF_SetTextScript(prompts[i], TTF_StringToTag("Arab"));
        }

        // Same word again at a smaller size, for the equivalents box
        equiv_fonts[i] = TTF_CopyFont(FontForCode(lang_codes[i]));
        if (!equiv_fonts[i] || !TTF_SetFontSize(equiv_fonts[i], EQUIV_FONT_SIZE)) {
            SDL_Log("Couldn't create small font: %s", SDL_GetError());
            return SDL_APP_FAILURE;
        }
        equiv_texts[i] = TTF_CreateText(engine, equiv_fonts[i], word_target[i][0], 0);
        if (!equiv_texts[i]) {
            SDL_Log("Couldn't create equivalent: %s", SDL_GetError());
            return SDL_APP_FAILURE;
        }
        if (SDL_strcmp(lang_codes[i], "ar") == 0) {
            TTF_SetTextDirection(equiv_texts[i], TTF_DIRECTION_RTL);
            TTF_SetTextScript(equiv_texts[i], TTF_StringToTag("Arab"));
        }

        // Find the widest word that can appear in the equivalents box
        if (i != ANSWER_LANG) {
            for (int j = 0; j < word_count[i]; ++j) {
                int w = 0;
                if (TTF_GetStringSize(equiv_fonts[i], word_target[i][j], 0, &w, NULL)) {
                    equiv_widest = SDL_max(equiv_widest, (float)w);
                }
            }
        }
    }

    SDL_Log("Widest equivalent: %.0f px", equiv_widest);

    return SDL_APP_CONTINUE;  /* carry on with the program! */
}

/* This function runs when a new event (mouse input, keypresses, etc) occurs. */
SDL_AppResult SDL_AppEvent(void *appstate, SDL_Event *event)
{
    if (event->type == SDL_EVENT_QUIT)
        return SDL_APP_SUCCESS;

    EditBox *edit = (EditBox *)appstate;

     if (event->type == SDL_EVENT_KEY_DOWN && event->key.key == SDLK_RETURN) {
        if (word_current < word_count[ANSWER_LANG] && edit->text->text &&
            SDL_strcmp(edit->text->text, word_target[ANSWER_LANG][word_current]) == 0) {
            word_current++;
            bool done = word_current >= word_count[ANSWER_LANG];
            for (int i = 0; i < LANG_COUNT; ++i) {
                const char *next = done ? "" : word_target[i][word_current];
                TTF_SetTextString(prompts[i], next, 0);
                TTF_SetTextString(equiv_texts[i], next, 0);
            }
            EditBox_SelectAll(edit);
        } else {
            SDL_Log("Try again");
        }
        return SDL_APP_CONTINUE;
    }      

    EditBox_HandleEvent(edit, event);
    return SDL_APP_CONTINUE;  /* carry on with the program! */
}

/* This function runs once per frame, and is the heart of the program. */
SDL_AppResult SDL_AppIterate(void *appstate)
{
    EditBox *edit = (EditBox *)appstate;

    /* clear the window to black */
    SDL_SetRenderDrawColor(renderer, 0x00, 0x00, 0x00, 0xFF);
    SDL_RenderClear(renderer);

    SDL_FRect border = {
        edit->rect.x - PADDING,
        edit->rect.y - PADDING,
        edit->rect.w + PADDING * 2,
        edit->rect.h + PADDING * 2
    };

    // The word to answer, in the middle of the window
    int answer_w = 0, answer_h = 0;
    TTF_GetTextSize(prompts[ANSWER_LANG], &answer_w, &answer_h);
    TTF_DrawRendererText( prompts[ANSWER_LANG], 
            SDL_roundf((WIDTH - answer_w) / 2.0f),
            SDL_roundf((HEIGHT - answer_h) / 2.0f));

    DrawEquivalentBox();

    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    SDL_RenderRect(renderer, &border);
    EditBox_Draw(edit);

    SDL_RenderPresent(renderer);

    return SDL_APP_CONTINUE;  /* carry on with the program! */
}

/* This function runs once at shutdown. */
void SDL_AppQuit(void *appstate, SDL_AppResult result)
{
    for (int i = 0; i < LANG_COUNT; ++i) {
        TTF_DestroyText(prompts[i]);
        TTF_DestroyText(equiv_texts[i]);
        TTF_CloseFont(equiv_fonts[i]);
    }
    EditBox_Destroy((EditBox *)appstate);
    TTF_CloseFont(font);
    TTF_CloseFont(font_ar);
    TTF_CloseFont(font_zh_hans);
    TTF_CloseFont(font_zh_hant);
    TTF_CloseFont(font_ja);
    TTF_CloseFont(font_ko);
    TTF_DestroyRendererTextEngine(engine);
    //Destroy window
    SDL_DestroyRenderer( renderer );
    renderer = nullptr;
    SDL_DestroyWindow( window );
    window = nullptr;
    
    //Quit SDL subsystems
    TTF_Quit();
    SDL_Quit();
}
