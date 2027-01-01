// SPDX-License-Identifier: MIT
#include "desk.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FILE_NAME HOME_DIR "/settings.txt"

const Settings set_normal = { .theme = TH_CLASSIC, .wall = 0, .pointer = 0, .lights = 0, .depth = 1, .lift = LIFT_BOTH, .move = MOVE_PAD,
                              .pad_speed = 1, .touch_speed = 1, .sound = 1, .startup = 0, .clock24 = 0 };
Settings set;
static u32 changed_at;

// One line each, in words, so it can be read and changed in Notebook too.
static const struct { const char *name; u8 *is; u8 n; } row[] = {
    { "theme", &set.theme, TH_N }, { "wallpaper", &set.wall, 4 }, { "pointer", &set.pointer, 3 }, { "window buttons", &set.lights, 2 },
    { "3d depth", &set.depth, 7 }, { "what comes forward", &set.lift, 3 }, { "move with", &set.move, 3 }, { "circle pad speed", &set.pad_speed, 4 },
    { "touch pad speed", &set.touch_speed, 4 }, { "sound", &set.sound, 2 }, { "startup tune", &set.startup, 4 }, { "24 hour clock", &set.clock24, 2 }, { "last tune", &set.last_tune, 3 },
};

void settings_load(void)
{
    set = set_normal;
    char *t = file_read(FILE_NAME, NULL, 4096);
    for (char *p = t, *e; p && *p; p = e) {
        e = p + strcspn(p, "\r\n");
        if (*e) *e++ = 0;
        char *eq = strstr(p, " = ");
        if (!eq) continue;
        *eq = 0;
        for (int i = 0; i < COUNT(row); i++) {
            const int v = atoi(eq + 3);
            if (!strcmp(p, row[i].name) && v >= 0 && v < row[i].n) *row[i].is = v;
        }
        if (!strcmp(p, "spaces")) spaces_load(eq + 3);
    }
    free(t);
    theme_apply(set.theme);
}

void settings_apply(void) { theme_apply(set.theme); top_dirty(); deck_dirty(); }

void settings_changed(void) { changed_at = now ? now : 1; }

static void saved(int ok, void *a) { (void)a; if (!ok) say(out_words(out_why()), -1); }

void settings_tick(void)
{
    if (!changed_at || now - changed_at < 1500) return;
    changed_at = 0;
    char *b = malloc(2048);
    if (!b) return;
    int n = snprintf(b, 2048, "3DS Desktop's settings. Remove this file to start fresh.\n");
    for (int i = 0; i < COUNT(row); i++) n += snprintf(b + n, 2048 - n, "%s = %d\n", row[i].name, *row[i].is);
    n += snprintf(b + n, 2048 - n, "spaces = ");
    spaces_line(b + n, 2048 - n - 2);
    n += strlen(b + n);
    b[n++] = '\n';
    if (!save_beside(FILE_NAME, b, n, saved, NULL)) changed_at = now;
}
