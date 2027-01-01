// SPDX-License-Identifier: MIT
//
// Work beside the screen: saving, pictures. It runs on its own thread, last in
// line, and the answer comes back here on the next frame.
#include "desk.h"
#include <stdlib.h>
#include <string.h>

typedef struct { int (*work)(void *); void (*then)(int, void *); void *arg; volatile int state; int result; } Job;
enum { J_FREE, J_WAITS, J_DONE };
static Job jobs[8];

static void run(void *p)
{
    Job *j = p;
    j->result = j->work(j->arg);
    j->state = J_DONE;
}

int beside(int (*work)(void *), void (*then)(int, void *), void *arg)
{
    for (int i = 0; i < COUNT(jobs); i++)
        if (jobs[i].state == J_FREE) {
            jobs[i] = (Job){ work, then, arg, J_WAITS, 0 };
            if (plat_job(run, &jobs[i])) return 1;
            jobs[i].state = J_FREE;
            return 0;
        }
    return 0;
}

int jobs_busy(void)
{
    int n = 0;
    for (int i = 0; i < COUNT(jobs); i++) n += jobs[i].state != J_FREE;
    return n;
}

void jobs_tick(void)
{
    for (int i = 0; i < COUNT(jobs); i++)
        if (jobs[i].state == J_DONE) {
            const Job j = jobs[i];
            jobs[i].state = J_FREE;
            if (j.then) j.then(j.result, j.arg);
        }
}

void jobs_finish(int most_ms)
{
    for (const u32 t = plat_ms(); jobs_busy() && plat_ms() - t < (u32)most_ms; plat_rest(4)) jobs_tick();
    jobs_tick();
}

int save_now(const char *name, const void *data, u32 n)
{
    Out *o = out_open(name, n);
    if (!o) return 0;
    if (!out_write(o, data, n)) { out_drop(o); return 0; }
    return out_done(o);
}

typedef struct { char name[128]; void *data; u32 n; void (*then)(int, void *); void *arg; } Save;

static int save_work(void *p) { Save *s = p; return save_now(s->name, s->data, s->n); }

static void save_back(int ok, void *p)
{
    Save *s = p;
    if (s->then) s->then(ok, s->arg);
    free(s->data);
    free(s);
}

int save_beside(const char *name, void *data, u32 n, void (*then)(int, void *), void *arg)
{
    Save *s = data ? calloc(1, sizeof *s) : NULL;
    if (s) {
        strncpy(s->name, name, sizeof s->name - 1);
        s->data = data;
        s->n = n;
        s->then = then;
        s->arg = arg;
        if (beside(save_work, save_back, s)) return 1;
    }
    free(s);
    free(data);
    return 0;
}
