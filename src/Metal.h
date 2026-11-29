/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (DAMPF) */
/* The metal parts, traced: the toggle switches (40 x 54 units, the switch at the centre; position 0 the lever up) and
 * the patch jacks (32 x 32 units, the jack at the centre, a unit higher). under: the panel's colour (in the chrome). */
#pragma once
#include <juce_graphics/juce_graphics.h>
#include <functional>

namespace dp_metal {
juce::Image toggle(int position, int positions, int variant, juce::Colour under, float sc);
juce::Image jack(int variant, juce::Colour under, float sc);
void release();
}
