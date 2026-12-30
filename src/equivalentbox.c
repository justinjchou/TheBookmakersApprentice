/*
 * Copyright (C) 2026 Justin Chou <justinjchou@gmail.com>
 *
 * The equivalents box: shows the current language's name and current word in every language
 * except the answer language.
*/
#include "equivalentbox.h"

#define EQUIV_FONT_SIZE 24.0f  // Text size in the box
#define EQUIV_MARGIN 20.f      // Gap between the box and the window edge
#define EQUIV_PADDING 12.0f    // Gap between the border and the text
#define EQUIV_GAP 6.0f         // Gap between lines

// static means these can only be used in this file
static TTF_Font *equiv_fonts[LANG_COUNT];
static TTF_Font *equiv_fonts_bold[LANG_COUNT];
static TTF_Text *equiv_texts[LANG_COUNT];
static TTF_Text *equiv_names[LANG_COUNT];
static float equiv_widest = 0.0f;   // Widest word OR name
static float equiv_scale = 1.0f;    // Set by EquivBox_SetScale to match the window
static bool equiv_visible = false;  // False once there are no words left

bool EquivBox_Init(TTF_TextEngine *engine, TTF_Font *fonts[LANG_COUNT], TTF_Font *fonts_bold[LANG_COUNT], int lang_current)
{
    equiv_widest = 0.0f;

    for (int i = 0; i < LANG_COUNT; ++i) {
        // Copy the fonts so changing their size doesn't affect the originals
        equiv_fonts[i] = TTF_CopyFont(fonts[i]);
        if (!equiv_fonts[i] || !TTF_SetFontSize(equiv_fonts[i], EQUIV_FONT_SIZE)) {
            SDL_Log("Couldn't create small font: %s", SDL_GetError());
            return false;
        }
        equiv_fonts_bold[i] = TTF_CopyFont(fonts_bold[i]);
        if (!equiv_fonts_bold[i] || !TTF_SetFontSize(equiv_fonts_bold[i], EQUIV_FONT_SIZE)) {
            SDL_Log("Couldn't create bold font: %s", SDL_GetError());
            return false;
        }

        // Starts empty. EquivBox_SetWord fills it in below.
        equiv_texts[i] = TTF_CreateText(engine, equiv_fonts[i], "", 0);
        if (!equiv_texts[i]) {
            SDL_Log("Couldn't create equivalent: %s", SDL_GetError());
            return false;
        }

        // The language's name, in bold
        equiv_names[i] = TTF_CreateText(engine, equiv_fonts_bold[i], lang_names[i], 0);
        if (!equiv_names[i]) {
            SDL_Log("Couldn't create language name: %s", SDL_GetError());
            return false;
        }

        // Arabic is written right to left
        if (SDL_strcmp(lang_codes[i], "ar") == 0) {
            TTF_SetTextDirection(equiv_texts[i], TTF_DIRECTION_RTL);
            TTF_SetTextScript(equiv_texts[i], TTF_StringToTag("Arab"));
            TTF_SetTextDirection(equiv_names[i], TTF_DIRECTION_RTL);
            TTF_SetTextScript(equiv_names[i], TTF_StringToTag("Arab"));
        }

        // Make the box wide enough for the name and every word
        int name_w = 0;
        if (TTF_GetStringSize(equiv_fonts_bold[i], lang_names[i], 0, &name_w, NULL))
            equiv_widest = SDL_max(equiv_widest, (float)name_w);

        for (int j = 0; j < word_count[i]; ++j) {
            int w = 0;
            if (TTF_GetStringSize(equiv_fonts[i], word_target[i][j], 0, &w, NULL))
                equiv_widest = SDL_max(equiv_widest, (float)w);
        }
    }

    EquivBox_SetWord(0, lang_current);
    return true;
}

void EquivBox_SetWord(int word, int lang_current)
{
    // Hide the box when there is no such word
    equiv_visible = word >= 0 && word < word_count[lang_current];
    if (!equiv_visible)
        return;

    for (int i = 0; i < LANG_COUNT; ++i) {
        /*
        if (i == lang_current)
            continue;
        */
        TTF_SetTextString(equiv_texts[i], word_target[i][word], 0);
    }
}

void EquivBox_SetScale(float scale)
{
    equiv_scale = scale;
    for (int i = 0; i < LANG_COUNT; ++i) {
        TTF_SetFontSize(equiv_fonts[i], EQUIV_FONT_SIZE * scale);
    }
    for (int i = 0; i < LANG_COUNT; ++i) {
        TTF_SetFontSize(equiv_fonts_bold[i], EQUIV_FONT_SIZE * scale);
    }
}

void EquivBox_Draw(SDL_Renderer *renderer, float window_w, float window_h, int lang_current)
{
    if (!equiv_visible)
        return;

    // Scale the spacing to match the text
    float margin = EQUIV_MARGIN * equiv_scale;
    float padding = EQUIV_PADDING * equiv_scale;
    float gap = SDL_roundf(EQUIV_GAP * equiv_scale);

    // Add up the line heights
    float total_h = 0.0f;
    for (int i = 0; i < LANG_COUNT; ++i) {
        // The current language shows its name instead of its word
        TTF_Text *text = (i == lang_current) ? equiv_names[i] : equiv_texts[i];
        int h = 0;
        TTF_GetTextSize(text, NULL, &h);
        total_h += h + gap;
    }
// No gap after last line
    total_h -= gap;

    // Work back from the bottom-right corner to find the top-left
    SDL_FRect box;
    box.w = SDL_ceilf(equiv_widest * equiv_scale) + padding * 2;
    box.h = total_h + padding * 2;
    box.x = SDL_roundf(window_w - margin - box.w);
    box.y = SDL_roundf(window_h - margin - box.h);

    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    SDL_RenderRect(renderer, &box);

    // Whole-number positions keep the letters sharp
    float x = SDL_roundf(box.x + padding);
    float y = SDL_roundf(box.y + padding);
    int h = 0;

    // Current language's name on top
    TTF_GetTextSize(equiv_names[lang_current], NULL, &h);
    TTF_DrawRendererText(equiv_names[lang_current], x, y);
    y += h + gap;

    // Then the word in every other language
    for (int i = 0; i < LANG_COUNT; ++i) {
        if (i == lang_current)
            continue;
        TTF_GetTextSize(equiv_texts[i], NULL, &h);
        TTF_DrawRendererText(equiv_texts[i], x, y);
        y += h + gap;
    }
}

void EquivBox_Quit(void)
{
    for (int i = 0; i < LANG_COUNT; ++i) {
        // Texts first, because they use the fonts
        TTF_DestroyText(equiv_texts[i]);
        TTF_DestroyText(equiv_names[i]);
        TTF_CloseFont(equiv_fonts[i]);
        TTF_CloseFont(equiv_fonts_bold[i]);
        equiv_texts[i] = NULL;
        equiv_names[i] = NULL;
        equiv_fonts[i] = NULL;
        equiv_fonts_bold[i] = NULL;
    }
    equiv_visible = false;
}
