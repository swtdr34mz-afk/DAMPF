/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (DAMPF) */
/* The panel as a picture (for the README, the website and checking the look without a DAW):
 *   dp_render out.png [preset number] [scale]                                                                  */
#include "../../src/PluginEditor.h"
#include <iostream>

int main(int argc, char **argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    juce::String out = argc > 1 ? argv[1] : "panel.png";
    int preset = argc > 2 ? juce::String(argv[2]).getIntValue() : 0;
    float scale = argc > 3 ? juce::String(argv[3]).getFloatValue() : 1.0f;
    {
        DpProcessor proc;
        proc.setCurrentProgram(preset);
        /* (a shot as it is played: a few steps on, the awake monster's glow in full) */
        proc.step[0].store(2);
        proc.awake.store(proc.value(P_FRANK) > 0.5f ? 1.0f : 0.0f);
        dp_ui::Panel::clock = [] { return (juce::uint32)100000; };
        DpEditor ed(proc);
        auto &panel = ed.getPanel();
        panel.setTransform({});
        for (int i = 0; i < 60; i++) panel.refresh();
        auto img = panel.createComponentSnapshot(panel.getLocalBounds(), true, scale);
        juce::File f = juce::File::getCurrentWorkingDirectory().getChildFile(out);
        f.deleteFile();
        juce::FileOutputStream os(f);
        juce::PNGImageFormat png;
        if (!png.writeImageToStream(img, os)) { std::cerr << "could not write " << out << "\n"; return 1; }
        std::cout << "wrote " << out << " (" << img.getWidth() << " x " << img.getHeight() << ")\n";
    }
    return 0;
}
