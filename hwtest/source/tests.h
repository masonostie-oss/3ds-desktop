// One line of the report: what was tried, what came out, and if that is good.
#pragma once
#include <3ds.h>

typedef struct { char what[40], got[72]; int ok; } Line;    // ok: 1 good, 0 look at this, -1 only a fact
extern Line lines[40];
extern int nlines;

void tests_run(void (*progress)(const char *now, int done, int total));
int  report_save(void);
