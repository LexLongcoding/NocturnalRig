// Nocturnal Rig - Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

// Procedural stone and fire for the night-cathedral scene: carved blocks with inked
// joints, a perspective cobblestone floor and inked purple torch flames. Everything is
// generated once (the editor caches the scene), so none of it costs anything per frame.
namespace Stone
{
    float noise (float x, float y, juce::uint32 seed);                 // 0..1 value noise
    float fbm (float x, float y, juce::uint32 seed, int octaves = 4);  // 0..1

    // Hand-cut blocks in running bond (opaque ARGB image).
    juce::Image masonry (int w, int h, juce::uint32 seed, float blockW, float blockH,
                         juce::Colour base, float contrast = 1.0f);

    // Cobblestone floor in perspective, for an image placed at screen y = top.
    // vanishX / horizonY are in screen coordinates; torches light the stones around them.
    juce::Image cobbleFloor (int w, int h, int top, float vanishX, float horizonY,
                             const juce::Array<juce::Point<float>>& torches, juce::Point<float> glow);

    // Dark carved slab, 1280 x 340, shared by the bottom panels. Hold it with
    // juce::SharedResourcePointer<Stone::Slab>: it lives only while an editor is open. (A static
    // image would be freed at DLL unload - on Windows a Direct2D image freed that late can hang the host.)
    struct Slab
    {
        Slab();
        juce::Image image;
    };

    // Stone pillar + iron bowl + layered, inked purple flame. bowlY = rim of the bowl.
    void drawTorch (juce::Graphics&, float cx, float bowlY, float floorY, float scale, juce::uint32 seed);
}
