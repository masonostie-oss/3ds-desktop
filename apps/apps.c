// SPDX-License-Identifier: MIT
// Every app there is, in the order Spaces and the desktop show them. This is the only list.
#include "app.h"
extern const App app_notebook, app_speed, app_settings, app_sheet;
const App *const apps[] = { &app_notebook, &app_settings, &app_speed, &app_sheet };
const int napps = sizeof apps / sizeof *apps;
