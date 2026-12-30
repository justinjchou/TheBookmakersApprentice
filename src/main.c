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
#include "equivalentbox.h"
#include "json_wordbank.h"

SDL_Window *window = NULL;
SDL_Renderer *renderer = NULL;

// Constants
const float WIDTH = 1280.0f;
const float HEIGHT = 960.0f;
const float PADDING = 8;
const float FONT_SIZE = 48.0f;
const float RECT_XSIZE = WIDTH / 3;
const float RECT_YSIZE = HEIGHT / 8;

int lang_current = 6;
static int word_current = 0;
static Uint64 answered_at = 0;
static float ui_scale = 1.0f;           // How much bigger the real window is than WIDTH X HEIGHT
static int window_w = 0, window_h = 0;  // Real window size in pixels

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
static TTF_Font *font_bold, *font_ar_bold, *font_zh_hans_bold, *font_zh_hant_bold, *font_ja_bold, *font_ko_bold;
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

static TTF_Font *FontBoldForCode(const char *code)
{
    if (SDL_strcmp(code, "ar") == 0) return font_ar_bold;
    if (SDL_strcmp(code, "zh-Hans") == 0) return font_zh_hans_bold;
    if (SDL_strcmp(code, "zh-Hant") == 0) return font_zh_hant_bold;
    if (SDL_strcmp(code, "ja") == 0) return font_ja_bold;
    if (SDL_strcmp(code, "ko") == 0) return font_ko_bold;
    return font_bold;
}


SDL_FRect rect = {
    WIDTH - RECT_XSIZE / 2 - (WIDTH / 2),
    HEIGHT - RECT_YSIZE / 2 - (HEIGHT / 6),
    RECT_XSIZE,
    RECT_YSIZE
};

// Fits everything to the window. Called at startup and whenever the window changes size
static void UpdateLayout(EditBox *edit)
{
    if (!SDL_GetRenderOutputSize(renderer, &window_w, &window_h) || window_w <= 0 || window_h <= 0)
        return;

    // Use the smaller of the two so nothing goes off the edge
    ui_scale = SDL_min((float)window_w / WIDTH, (float)window_h / HEIGHT);

    // Changing the font size makes SDL_ttf draw new, sharp letters
    TTF_Font *all_fonts[] = { font, font_ar, font_zh_hans, font_zh_hant, font_ja, font_ko };
    for (size_t i = 0; i < SDL_arraysize(all_fonts); ++i) {
        TTF_SetFontSize(all_fonts[i], FONT_SIZE * ui_scale);
    }
    EquivBox_SetScale(ui_scale);

    // Scale the edit box, and keep the layout centered if the window is a different shape
    float left = (window_w - WIDTH * ui_scale) / 2.0f;
    float top = (window_h - HEIGHT * ui_scale) / 2.0f;
    edit->rect.x = SDL_roundf(left + rect.x * ui_scale);
    edit->rect.y = SDL_roundf(top + rect.y * ui_scale);
    edit->rect.w = SDL_roundf(rect.w * ui_scale);
    edit->rect.h = SDL_roundf(rect.h * ui_scale);
    TTF_SetTextWrapWidth(edit->text, (int)edit->rect.w);
}

static void CheckAnswer(EditBox *edit)
{
    // No words left, or nothing typed yet
    if (word_current >= word_count[lang_current] || !edit->text->text)
        return;
    if (SDL_strcmp(edit->text->text, word_target[lang_current][word_current]) !=0)
        return;

    ++word_current;
    answered_at = SDL_GetTicks();

    bool done = word_current >= word_count[lang_current];
    for (int i = 0; i < LANG_COUNT; ++i) {
        TTF_SetTextString(prompts[i], done ? "" : word_target[i][word_current], 0);
    }
    EquivBox_SetWord(word_current, lang_current);
    EditBox_Clear(edit);
}

static bool IsLeftoverAnswer(const SDL_Event *event)
{
    return event->type == SDL_EVENT_TEXT_INPUT &&
        word_current > 0 &&
        SDL_GetTicks() - answered_at < 250 &&
        SDL_strcmp(event->text.text, word_target[lang_current][word_current - 1]) == 0;
}

/* This function runs once at startup. */
SDL_AppResult SDL_AppInit(void **appstate, int argc, char *argv[])
{
    // Initialize SDL
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        SDL_Log("Couldn't initialize SDL: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    /* Create the window and the logical presentation */
    if (!SDL_CreateWindowAndRenderer("The Bookmaker's Apprentice", WIDTH, HEIGHT, SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY, &window, &renderer)) {
        SDL_Log("Couldn't create window/renderer: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    SDL_SetWindowMinimumSize(window, WIDTH / 2, HEIGHT / 2);

    if (!SDL_SetRenderVSync(renderer, 1)) {
        SDL_Log("Failed to enable VSync: %s", SDL_GetError());
    }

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

    font_bold         = open_font("NotoSans-Bold.ttf");
    font_ar_bold      = open_font("NotoSansArabic-Bold.ttf");
    font_zh_hans_bold = open_font("NotoSansSC-Bold.ttf");
    font_zh_hant_bold = open_font("NotoSansTC-Bold.ttf");
    font_ja_bold      = open_font("NotoSansJP-Bold.ttf");
    font_ko_bold      = open_font("NotoSansKR-Bold.ttf");

    if (!font || !font_ar || !font_zh_hans || !font_zh_hant || !font_ja || !font_ko) {
        SDL_Log("Couldn't open a font: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    if (!font_bold || !font_ar_bold || !font_zh_hans_bold || !font_zh_hant_bold || !font_ja_bold || !font_ko_bold) {
        SDL_Log("Couldn't open a bold font: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    /* Fallbacks so the edit box can show what the player types */
    // Technically don't need this, but it's already there so whatever.
    TTF_AddFallbackFont(font, font_ar);
    TTF_AddFallbackFont(font, font_ja);
    TTF_AddFallbackFont(font, font_zh_hans);
    TTF_AddFallbackFont(font, font_zh_hant);
    TTF_AddFallbackFont(font, font_ko);

    // Initialize the EditBox
    EditBox *edit = EditBox_Create(window, renderer, engine, font, &rect);
    if (!edit) {
        SDL_Log("Couldn't create edit box: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }
    *appstate = edit;
    EditBox_SetFocus(edit, true);
    TTF_SetTextColor(edit->text, 255, 255, 255, 255);

    if (json_wordbank() == SDL_APP_FAILURE) {
        return SDL_APP_FAILURE;
    }

    for (int i = 0; i < LANG_COUNT; ++i) {
        prompts[i] = TTF_CreateText(engine, FontForCode(lang_codes[i]), word_target[i][0], 0);
        if (!prompts[i]) {
            SDL_Log("Couldn't create prompt: %s", SDL_GetError());
            return SDL_APP_FAILURE;
        }

        if (SDL_strcmp(lang_codes[i], "ar") == 0) {
            TTF_SetTextDirection(prompts[i], TTF_DIRECTION_RTL);
            TTF_SetTextScript(prompts[i], TTF_StringToTag("Arab"));
        }
    }

    // Initialize the equivalents box, with the fonts in the same order as lang_codes
    TTF_Font *fonts[LANG_COUNT];
    TTF_Font *fonts_bold[LANG_COUNT];
    for (int i = 0; i < LANG_COUNT; ++i) {
        fonts[i] = FontForCode(lang_codes[i]);
        fonts_bold[i] = FontBoldForCode(lang_codes[i]);
    }

    if (!EquivBox_Init(engine, fonts, fonts_bold, lang_current)) {
        return SDL_APP_FAILURE;
    }

    UpdateLayout(edit);

    return SDL_APP_CONTINUE;  /* carry on with the program! */
}

/* This function runs when a new event (mouse input, keypresses, etc) occurs. */
SDL_AppResult SDL_AppEvent(void *appstate, SDL_Event *event)
{
    if (event->type == SDL_EVENT_QUIT)
        return SDL_APP_SUCCESS;

    EditBox *edit = (EditBox *)appstate;

    if (event->type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED) {
        UpdateLayout(edit);
        return SDL_APP_CONTINUE;
    }

    if (event->type == SDL_EVENT_KEY_DOWN &&
        (event->key.key == SDLK_RETURN || event->key.key == SDLK_KP_ENTER))
        return SDL_APP_CONTINUE;

    if (IsLeftoverAnswer(event))
        return SDL_APP_CONTINUE;

    // Turn mouse positions into pixels, in case the desktop has displaying scaling
    SDL_ConvertEventToRenderCoordinates(renderer, event);
    EditBox_HandleEvent(edit, event);
    CheckAnswer(edit);
    return SDL_APP_CONTINUE;  /* carry on with the program! */
}

/* This function runs once per frame, and is the heart of the program. */
SDL_AppResult SDL_AppIterate(void *appstate)
{
    EditBox *edit = (EditBox *)appstate;

    /* clear the window to black */
    SDL_SetRenderDrawColor(renderer, 0x00, 0x00, 0x00, 0xFF);
    SDL_RenderClear(renderer);

    float padding = SDL_roundf(PADDING * ui_scale);
    SDL_FRect border_editbox = {
        edit->rect.x - padding,
        edit->rect.y - padding,
        edit->rect.w + padding * 2,
        edit->rect.h + padding * 2
    };

    // The word to answer, in the middle of the window
    int answer_w = 0, answer_h = 0;
    TTF_GetTextSize(prompts[lang_current], &answer_w, &answer_h);
    TTF_DrawRendererText(prompts[lang_current],
            SDL_roundf((window_w - answer_w) / 2.0f),
            SDL_roundf((window_h - answer_h) / 2.0f));

    // The same word in the other languages, bottom right
    EquivBox_Draw(renderer, window_w, window_h, lang_current);
    // The box the player types in
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    SDL_RenderRect(renderer, &border_editbox);
    EditBox_Draw(edit);

    SDL_RenderPresent(renderer);

    return SDL_APP_CONTINUE;  /* carry on with the program! */
}

/* This function runs once at shutdown. */
void SDL_AppQuit(void *appstate, SDL_AppResult result)
{
    for (int i = 0; i < LANG_COUNT; ++i) {
        TTF_DestroyText(prompts[i]);
    }
    EquivBox_Quit();
    EditBox_Destroy((EditBox *)appstate);
    TTF_CloseFont(font);
    TTF_CloseFont(font_ar);
    TTF_CloseFont(font_zh_hans);
    TTF_CloseFont(font_zh_hant);
    TTF_CloseFont(font_ja);
    TTF_CloseFont(font_ko);
    TTF_CloseFont(font_bold);
    TTF_CloseFont(font_ar_bold);
    TTF_CloseFont(font_zh_hans_bold);
    TTF_CloseFont(font_zh_hant_bold);
    TTF_CloseFont(font_ja_bold);
    TTF_CloseFont(font_ko_bold);
    TTF_DestroyRendererTextEngine(engine);
    //Destroy window
    SDL_DestroyRenderer( renderer );
    SDL_DestroyWindow( window );
    
    //Quit SDL subsystems
    TTF_Quit();
    SDL_Quit();
}
