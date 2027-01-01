// MPEG-1 video with pl_mpeg (MIT), turned into the top screen's own layout.
#pragma once
typedef struct { double decode, show, worst_ms; } VideoSpeed;
int  video_speed(const char *path, VideoSpeed *out);
void video_play(const char *path);          // B stops, A pauses
