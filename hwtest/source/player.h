// Video with FFmpeg's MPEG-4 decoder (LGPL), the 3DS's own colour chip and the GPU.
// Sound has a thread of its own, and the picture follows the sound's clock.
#pragma once
typedef struct { int w, h, pictures; double fps, worst_ms, sound_pct; } VideoSpeed;
int  video_speed(const char *path, VideoSpeed *out);
// Returns 0 if it can't be opened. late: pictures shown late or left out.
int  video_play(const char *path, int is3d, int *shown, int *late);
