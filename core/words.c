// SPDX-License-Identifier: MIT
#include "plat.h"

const char *out_words(int why)
{
    static const char *const w[] = { "Something went wrong with the card", "The card is full", "The card is locked", "The card isn't there or can't be read", "That name doesn't work on the card" };
    return w[why >= 0 && why < COUNT(w) ? why : 0];
}
