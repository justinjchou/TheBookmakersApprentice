#include <SDL3/SDL.h>
#include "json_wordbank.h"

const char *lang_codes[LANG_COUNT] = {
    "ar", "zh-Hans", "zh-Hant", "nl", "fr", "de", "ja", "ko", "ru", "es"
};

char word_target[LANG_COUNT][MAX_WORDS][128];
int word_count[LANG_COUNT];
char lang_names[LANG_COUNT][64];

SDL_AppResult json_wordbank(void)
{
    // Build the path relative to the executable.
    const char *base = SDL_GetBasePath();
    if (base == NULL) base = "";

    char path[1024];
    SDL_snprintf(path, sizeof path, "%s../assets/wordbank/wordbank.json", base);

    // Read the whole file into a null-terminated buffer
    char *text = SDL_LoadFile(path, NULL);
    if (text == NULL)
    {
        SDL_Log("Cannot load %s: %s", path, SDL_GetError());
        return SDL_APP_FAILURE;
    }

    // Parse the text, then free the buffer.
    cJSON *root = cJSON_Parse(text);
    SDL_free(text);

    if (root == NULL) {
        SDL_Log("Invalid JSON in wordbank.json");
        return SDL_APP_FAILURE;
    }

    const cJSON *languages = cJSON_GetObjectItemCaseSensitive(root, "languages");

    if (!cJSON_IsArray(languages)) {
        SDL_Log("\"languages\" must be an array");
        cJSON_Delete(root);
        return SDL_APP_FAILURE;
    }

    const cJSON *language;
    cJSON_ArrayForEach(language, languages) {
        const cJSON *code = cJSON_GetObjectItemCaseSensitive(language, "code");
        const cJSON *name = cJSON_GetObjectItemCaseSensitive(language, "native_name");
        const cJSON *words = cJSON_GetObjectItemCaseSensitive(language, "words");
        if (!cJSON_IsString(code)) continue;

        for (int i = 0; i < LANG_COUNT; ++i) {
            if (SDL_strcmp(code->valuestring, lang_codes[i]) != 0) continue;

            if (cJSON_IsString(name))
                SDL_strlcpy(lang_names[i], name->valuestring, sizeof lang_names[i]);

            const cJSON *word;
            cJSON_ArrayForEach(word, words) {
                if (cJSON_IsString(word) && word_count[i] < MAX_WORDS) {
                    SDL_strlcpy(word_target[i][word_count[i]++], word->valuestring, 128);
                }
            }
        }
    }

    // Temporary check
    for (int i = 0; i < LANG_COUNT; ++i)
        SDL_Log("%s = %s", lang_codes[i], lang_names[i][0] ? lang_names[i] : "(missing)");

    cJSON_Delete(root);
    return SDL_APP_CONTINUE;
}
