#pragma once
// Plays a NES game from the card. Returns NULL when it went well, else what was wrong.
const char *nes_play(const char *path, double *fps, double *worst_ms);
