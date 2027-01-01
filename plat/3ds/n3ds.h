// What the files of the 3DS layer share with each other.
#pragma once
#include <3ds.h>
#include "../../core/plat.h"
int  screen_begin(void);
void screen_end(void);
int  card_begin(void);
void card_end(void);
void machine_begin(const char *self);
void machine_end(void);
void start_next(const char *path);          // which .3dsx comes after us
extern FS_Archive sd;
