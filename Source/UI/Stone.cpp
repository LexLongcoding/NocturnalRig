// Nocturnal Rig - Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "Stone.h"
#include <cmath>

namespace Stone
{
    namespace
    {
        inline float hash (int x, int y, juce::uint32 s)
        {
            juce::uint32 h = juce::uint32 (x) * 374761393u + juce::uint32 (y) * 668265263u + s * 2246822519u;
            h = (h ^ (h >> 13)) * 1274126177u;
            h ^= h >> 16;
            return float (h & 0xffffffu) / 16777215.0f;
        }
        inline float smooth (float e0, float e1, float x)
        {
            const float t = juce::jlimit (0.0f, 1.0f, (x - e0) / (e1 - e0));
            return t * t * (3.0f - 2.0f * t);
        }
        struct Rgb { float r, g, b; };
        inline Rgb mix (Rgb a, Rgb b, float t) { return { a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t }; }
        inline juce::uint8 to8 (float v) { return juce::uint8 (juce::jlimit (0.0f, 255.0f, v * 255.0f + 0.5f)); }
        inline void put (juce::Image::BitmapData& bd, int x, int y, Rgb c)
        {
            bd.setPixelColour (x, y, juce::Colour (to8 (c.r), to8 (c.g), to8 (c.b)));
        }
        constexpr Rgb ink { 0.035f, 0.02f, 0.07f };
    }

    float noise (float x, float y, juce::uint32 seed)
    {
        const float fx = std::floor (x), fy = std::floor (y);
        const int ix = int (fx), iy = int (fy);
        float tx = x - fx, ty = y - fy;
        tx = tx * tx * (3.0f - 2.0f * tx);
        ty = ty * ty * (3.0f - 2.0f * ty);
        const float a = hash (ix, iy, seed), b = hash (ix + 1, iy, seed);
        const float c = hash (ix, iy + 1, seed), d = hash (ix + 1, iy + 1, seed);
        return a + (b - a) * tx + (c - a) * ty + (a - b - c + d) * tx * ty;
    }

    float fbm (float x, float y, juce::uint32 seed, int octaves)
    {
        float sum = 0.0f, amp = 0.5f, norm = 0.0f;
        for (int o = 0; o < octaves; ++o)
        {
            sum += noise (x, y, seed + juce::uint32 (o) * 101u) * amp;
            norm += amp;
            x = x * 2.03f + 17.1f;
            y = y * 2.03f + 5.3f;
            amp *= 0.5f;
        }
        return sum / norm;
    }

    juce::Image masonry (int w, int h, juce::uint32 seed, float bw, float bh, juce::Colour base, float contrast)
    {
        juce::Image img (juce::Image::ARGB, juce::jmax (1, w), juce::jmax (1, h), false);
        juce::Image::BitmapData bd (img, juce::Image::BitmapData::writeOnly);
        const Rgb b { base.getFloatRed(), base.getFloatGreen(), base.getFloatBlue() };
        for (int y = 0; y < img.getHeight(); ++y)
            for (int x = 0; x < img.getWidth(); ++x)
            {
                const float fx = float (x), fy = float (y);
                // warp the joints a little so the blocks look hand-cut
                const float wx = fx + (fbm (fx * 0.045f, fy * 0.045f, seed + 11, 2) - 0.5f) * 4.0f;
                const float wy = fy + (fbm (fx * 0.045f + 7.0f, fy * 0.045f, seed + 17, 2) - 0.5f) * 3.0f;
                const int row = int (std::floor (wy / bh));
                const float off = ((row & 1) != 0 ? bw * 0.5f : 0.0f) + hash (row, 3, seed) * bw * 0.25f;
                const float bx = wx + off;
                const int col = int (std::floor (bx / bw));
                const float lx = bx - float (col) * bw, ly = wy - float (row) * bh;
                const float dl = lx, dr = bw - lx, dt = ly, db = bh - ly;
                const float d = juce::jmin (juce::jmin (dl, dr), juce::jmin (dt, db));

                float v = (0.74f + 0.42f * hash (col, row, seed))
                        * (0.68f + 0.64f * fbm (fx * 0.08f, fy * 0.08f, seed + 3, 4))
                        * (0.88f + 0.24f * noise (fx * 0.8f, fy * 0.8f, seed + 5));
                // bevelled arrises, lit from above
                if (dt < 4.0f) v += 0.45f * (1.0f - dt / 4.0f);
                if (dl < 3.0f) v += 0.15f * (1.0f - dl / 3.0f);
                if (db < 5.0f) v -= 0.40f * (1.0f - db / 5.0f);
                if (dr < 3.0f) v -= 0.20f * (1.0f - dr / 3.0f);
                // pits, chips and the odd hairline crack
                if (noise (fx * 0.22f, fy * 0.22f, seed + 9) > 0.80f) v *= 0.62f;
                const float crack = std::abs (fbm (fx * 0.02f, fy * 0.02f, seed + juce::uint32 (col * 7 + row), 3) - 0.5f);
                if (hash (col, row, seed + 1) > 0.72f && crack < 0.012f) v *= 0.35f;
                v = 1.0f + (v - 1.0f) * contrast;

                const Rgb stone { b.r * v, b.g * v, b.b * v };
                put (bd, x, y, mix (ink, stone, smooth (0.6f, 2.0f, d)));
            }
        return img;
    }

    juce::Image cobbleFloor (int w, int h, int top, float vanishX, float horizonY,
                             const juce::Array<juce::Point<float>>& torches, juce::Point<float> glow)
    {
        juce::Image img (juce::Image::ARGB, w, h, false);
        juce::Image::BitmapData bd (img, juce::Image::BitmapData::writeOnly);
        constexpr float camH = 7.0f, focal = 700.0f;
        constexpr juce::uint32 seed = 4242;
        const Rgb base { 0.36f, 0.26f, 0.56f }, purple { 0.80f, 0.38f, 1.0f }, teal { 0.30f, 0.95f, 0.80f };
        const Rgb fog { 0.06f, 0.035f, 0.13f };

        auto sample = [&] (float sx, float sy) -> Rgb
        {
            const float dy = sy - horizonY;
            if (dy < 1.0f) return fog;
            const float X = (sx - vanishX) / dy * camH;
            const float Z = focal * camH / dy;
            // Voronoi cobbles, a little longer across than deep
            const float cx = X * 0.9f, cz = Z * 1.15f;
            const int ix = int (std::floor (cx)), iz = int (std::floor (cz));
            float f1 = 9.0f, f2 = 9.0f, vx = 0.0f, vz = 0.0f;
            int bxCell = 0, bzCell = 0;
            for (int dz = -1; dz <= 1; ++dz)
                for (int dx = -1; dx <= 1; ++dx)
                {
                    const int gx = ix + dx, gz = iz + dz;
                    const float px = float (gx) + 0.18f + 0.64f * hash (gx, gz, seed);
                    const float pz = float (gz) + 0.18f + 0.64f * hash (gx, gz, seed + 1);
                    const float ex = cx - px, ez = cz - pz;
                    const float dd = std::sqrt (ex * ex + ez * ez);
                    if (dd < f1) { f2 = f1; f1 = dd; vx = ex; vz = ez; bxCell = gx; bzCell = gz; }
                    else if (dd < f2) f2 = dd;
                }
            const float edge = f2 - f1;
            const float dome = 1.0f - juce::jlimit (0.0f, 1.0f, f1 / 0.62f);
            float v = (0.25f + 0.80f * std::sqrt (dome)) * (0.66f + 0.5f * hash (bxCell, bzCell, seed + 2))
                    * (0.78f + 0.44f * fbm (cx * 3.0f, cz * 3.0f, seed + 3, 3));
            // moonlit far edge of each stone
            const float len = juce::jmax (1.0e-4f, std::sqrt (vx * vx + vz * vz));
            v += juce::jmax (0.0f, vz / len) * (1.0f - dome) * 0.55f * smooth (0.05f, 0.16f, edge);

            float kp = 0.0f;
            for (auto t : torches)
            {
                const float ddx = (sx - t.x) / 1.6f, ddy = sy - t.y;
                kp += 0.85f * std::exp (-(ddx * ddx + ddy * ddy) / (2.0f * 125.0f * 125.0f));
            }
            const float gdx = (sx - glow.x) / 1.8f, gdy = sy - glow.y;
            const float kt = 0.75f * std::exp (-std::sqrt (gdx * gdx + gdy * gdy) / 260.0f);
            const float amb = 0.20f;
            Rgb c { v * (base.r * amb + purple.r * kp + teal.r * kt),
                    v * (base.g * amb + purple.g * kp + teal.g * kt),
                    v * (base.b * amb + purple.b * kp + teal.b * kt) };
            c = mix (ink, c, smooth (0.035f, 0.11f, edge));
            return mix (c, fog, std::exp (-(dy - 8.0f) / 55.0f));
        };

        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x)
            {
                Rgb acc { 0, 0, 0 };
                for (int s = 0; s < 4; ++s)
                {
                    const Rgb c = sample (float (x) + 0.25f + 0.5f * float (s & 1), float (top + y) + 0.25f + 0.5f * float (s >> 1));
                    acc.r += c.r * 0.25f; acc.g += c.g * 0.25f; acc.b += c.b * 0.25f;
                }
                put (bd, x, y, acc);
            }
        return img;
    }

    const juce::Image& slab()
    {
        static const juce::Image img = masonry (1280, 340, 77, 176.0f, 68.0f, juce::Colour (0xff35265c), 1.0f);
        return img;
    }

    //==========================================================================
    namespace
    {
        // A flame with n tongues: a solid bulb at the base, fat S-curved tongues whose tips
        // curl alternately left and right, and soft cusps between them.
        juce::Path flamePath (float cx, float baseY, float w, float h, int n, juce::Random& r, float lean)
        {
            juce::Path p;
            const float hw = w * 0.5f, seg = w / float (n);
            juce::Point<float> prev (cx - hw, baseY);
            p.startNewSubPath (prev);
            for (int i = 0; i < n; ++i)
            {
                const float t = (float (i) + 0.5f) / float (n);
                const float centre = 1.0f - std::abs (t - 0.5f) * 2.0f;
                const float tipH = h * (n == 1 ? 1.0f : (0.58f + 0.42f * centre) * (0.9f + 0.2f * r.nextFloat()));
                const float curl = (n == 1 ? 0.5f : ((i & 1) != 0 ? 1.0f : -1.0f)) * seg * (0.14f + 0.12f * r.nextFloat());
                const juce::Point<float> tip (cx - hw + w * t + curl + lean * w * 0.45f * (tipH / h), baseY - tipH);
                const bool first = i == 0, last = i == n - 1;
                juce::Point<float> next;
                if (last) next = { cx + hw, baseY };
                else
                {
                    const float vt = float (i + 1) / float (n);
                    const float vc = 1.0f - std::abs (vt - 0.5f) * 2.0f;
                    next = { cx - hw + w * vt + lean * w * 0.15f, baseY - h * (0.26f + 0.2f * vc) * (0.85f + 0.3f * r.nextFloat()) };
                }
                const float rise = prev.y - tip.y, fall = next.y - tip.y;
                // rising side: swells outwards, then sweeps in under the curl
                p.cubicTo (prev.x - (first ? w * 0.22f : seg * 0.05f), prev.y - rise * 0.38f,
                           tip.x - curl * 1.3f - seg * 0.30f, tip.y + rise * 0.42f,
                           tip.x, tip.y);
                // falling side: hugs the tongue, then flares back out into the next cusp
                p.cubicTo (tip.x - curl * 0.5f + seg * 0.12f, tip.y + fall * 0.30f,
                           next.x + (last ? w * 0.22f : -seg * 0.05f), next.y - fall * 0.42f,
                           next.x, next.y);
                prev = next;
            }
            p.quadraticTo (cx, baseY + h * 0.10f, cx - hw, baseY);
            p.closeSubPath();
            return p;
        }

        void fillFlame (juce::Graphics& g, const juce::Path& p, float baseY, float h, juce::Colour lo, juce::Colour hi)
        {
            g.setGradientFill (juce::ColourGradient (lo, 0.0f, baseY, hi, 0.0f, baseY - h, false));
            g.fillPath (p);
        }
    }

    void drawTorch (juce::Graphics& g, float cx, float bowlY, float floorY, float s, juce::uint32 seed)
    {
        juce::Random r ((juce::int64) seed);
        const float flameH = 150.0f * s;

        // halo
        {
            juce::ColourGradient halo (juce::Colour (0xffbf70ff).withAlpha (0.50f), cx, bowlY - 55 * s,
                                       juce::Colours::transparentBlack, cx + 190 * s, bowlY - 55 * s, true);
            halo.addColour (0.30, juce::Colour (0xff9030ff).withAlpha (0.22f));
            g.setGradientFill (halo);
            g.fillEllipse (cx - 190 * s, bowlY - 245 * s, 380 * s, 380 * s);
        }

        // pillar: carved shaft, capital and plinth
        {
            const float pw = 36 * s, capY = bowlY + 22 * s;
            const juce::Rectangle<float> shaft (cx - pw / 2, capY + 12 * s, pw, floorY - capY - 12 * s);
            const auto tex = masonry (int (shaft.getWidth()) + 1, int (shaft.getHeight()) + 1, seed + 5,
                                      38 * s, 21 * s, juce::Colour (0xff3d2c62), 1.0f);
            g.drawImageAt (tex, int (shaft.getX()), int (shaft.getY()));
            juce::ColourGradient cyl (juce::Colours::black.withAlpha (0.65f), shaft.getX(), 0, juce::Colours::black.withAlpha (0.65f), shaft.getRight(), 0, false);
            cyl.addColour (0.38, juce::Colours::transparentBlack);
            g.setGradientFill (cyl);
            g.fillRect (shaft);
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xffc080ff).withAlpha (0.35f), 0, shaft.getY(),
                                                     juce::Colours::black.withAlpha (0.55f), 0, shaft.getBottom(), false));
            g.fillRect (shaft);
            auto block = [&] (juce::Rectangle<float> b)
            {
                const auto t = masonry (int (b.getWidth()) + 1, int (b.getHeight()) + 1, seed + 9, b.getWidth() * 0.55f, b.getHeight() + 2, juce::Colour (0xff4a3676), 0.9f);
                g.drawImageAt (t, int (b.getX()), int (b.getY()));
                g.setGradientFill (juce::ColourGradient (juce::Colour (0xffd8a8ff).withAlpha (0.30f), 0, b.getY(), juce::Colours::black.withAlpha (0.5f), 0, b.getBottom(), false));
                g.fillRect (b);
                g.setColour (juce::Colour (0xff07040e));
                g.drawRect (b, 1.5f);
            };
            block ({ cx - 31 * s, capY, 62 * s, 13 * s });
            block ({ cx - 27 * s, floorY - 18 * s, 54 * s, 18 * s });
            g.setColour (juce::Colour (0xff07040e));
            g.drawRect (shaft, 1.5f);
        }

        // inside of the bowl
        g.setColour (juce::Colour (0xff10071c));
        g.fillEllipse (cx - 40 * s, bowlY - 8 * s, 80 * s, 16 * s);

        // flame: glow, outer (inked), middle, white-hot core, loose wisps
        const float baseY = bowlY + 3 * s;
        const float lean = 0.10f;
        const auto outer = flamePath (cx, baseY, 70 * s, flameH, 4, r, lean);
        const auto mid   = flamePath (cx + 2 * s, baseY, 50 * s, flameH * 0.68f, 3, r, lean * 1.2f);
        const auto core  = flamePath (cx + 3 * s, baseY, 28 * s, flameH * 0.40f, 2, r, lean * 1.4f);
        constexpr float glowW[] = { 22.0f, 13.0f, 7.0f }, glowA[] = { 0.07f, 0.12f, 0.18f };
        for (int k = 0; k < 3; ++k)
        {
            g.setColour (juce::Colour (0xffa24dff).withAlpha (glowA[k]));
            g.strokePath (outer, juce::PathStrokeType (glowW[k] * s, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        fillFlame (g, outer, baseY, flameH, juce::Colour (0xffb550ff), juce::Colour (0xff5b12c9));
        g.setColour (juce::Colour (0xff16061f));
        g.strokePath (outer, juce::PathStrokeType (2.4f * s, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // licks: thin inked streaks inside the outer flame
        for (int k = 0; k < 3; ++k)
        {
            const float x0 = cx + (float (k) - 1.0f) * 18 * s + 4 * s, top = baseY - flameH * (0.55f + 0.12f * float (k % 2));
            juce::Path lick;
            lick.startNewSubPath (x0, baseY - 18 * s);
            lick.cubicTo (x0 - 7 * s, baseY - flameH * 0.32f, x0 + 9 * s, baseY - flameH * 0.45f, x0 + 5 * s + lean * 20 * s, top);
            g.setColour (juce::Colour (0xffe0b8ff).withAlpha (0.45f));
            g.strokePath (lick, juce::PathStrokeType (1.4f * s, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        fillFlame (g, mid, baseY, flameH * 0.7f, juce::Colour (0xffe6b8ff), juce::Colour (0xffa45cff));
        g.setColour (juce::Colour (0xff4a118c).withAlpha (0.85f));
        g.strokePath (mid, juce::PathStrokeType (1.4f * s, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        fillFlame (g, core, baseY, flameH * 0.4f, juce::Colours::white, juce::Colour (0xfff0dcff));

        for (int k = 0; k < 1; ++k)   // a detached tongue above the flame
        {
            const float wx = cx + 10.0f * s + lean * 40 * s;
            const float wy = baseY - flameH * 1.04f;
            const auto wisp = flamePath (wx, wy, 12 * s, 24 * s, 1, r, lean * 2.0f);
            fillFlame (g, wisp, wy, 26 * s, juce::Colour (0xffa24dff), juce::Colour (0xff6a1ad8));
            g.setColour (juce::Colour (0xff16061f));
            g.strokePath (wisp, juce::PathStrokeType (1.6f * s));
        }

        // iron bowl (front), with a rim lit by the fire and two bands
        {
            juce::Path bowl;
            bowl.startNewSubPath (cx - 42 * s, bowlY);
            bowl.cubicTo (cx - 40 * s, bowlY + 16 * s, cx - 24 * s, bowlY + 24 * s, cx, bowlY + 24 * s);
            bowl.cubicTo (cx + 24 * s, bowlY + 24 * s, cx + 40 * s, bowlY + 16 * s, cx + 42 * s, bowlY);
            bowl.quadraticTo (cx, bowlY + 10 * s, cx - 42 * s, bowlY);
            bowl.closeSubPath();
            juce::ColourGradient iron (juce::Colour (0xff3a2c58), cx, bowlY, juce::Colour (0xff09060f), cx, bowlY + 24 * s, false);
            g.setGradientFill (iron);
            g.fillPath (bowl);
            g.setColour (juce::Colour (0xff050309));
            g.strokePath (bowl, juce::PathStrokeType (1.8f * s));
            juce::Path rim;
            rim.startNewSubPath (cx - 41 * s, bowlY + 1 * s);
            rim.quadraticTo (cx, bowlY + 11 * s, cx + 41 * s, bowlY + 1 * s);
            g.setColour (juce::Colour (0xffe2b8ff).withAlpha (0.9f));
            g.strokePath (rim, juce::PathStrokeType (2.0f * s, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour (juce::Colour (0xff8a5cc8).withAlpha (0.5f));
            for (float k : { 0.45f, 0.75f })
            {
                juce::Path band;
                band.startNewSubPath (cx - 40 * s * (1.0f - k * 0.35f), bowlY + 24 * s * k);
                band.quadraticTo (cx, bowlY + 24 * s * k + 8 * s, cx + 40 * s * (1.0f - k * 0.35f), bowlY + 24 * s * k);
                g.strokePath (band, juce::PathStrokeType (1.0f * s));
            }
            for (int k = -1; k <= 1; ++k)   // rivets
            {
                const float rx = 26.0f * float (k);
                const float ry = bowlY + (k == 0 ? 15.5f : 12.5f) * s;
                g.setColour (juce::Colour (0xffcaa0ff).withAlpha (0.7f));
                g.fillEllipse (cx + rx * s - 1.8f * s, ry - 1.8f * s, 3.6f * s, 3.6f * s);
            }
        }

        // embers
        for (int k = 0; k < 12; ++k)
        {
            const float ex = cx + (r.nextFloat() - 0.4f) * 70 * s;
            const float ey = baseY - flameH * (0.9f + r.nextFloat() * 0.75f);
            const float er = (0.8f + r.nextFloat() * 1.4f) * s;
            const float a = 0.35f + r.nextFloat() * 0.6f;
            g.setColour (juce::Colour (0xffc070ff).withAlpha (a * 0.35f));
            g.fillEllipse (ex - er * 2.5f, ey - er * 2.5f, er * 5.0f, er * 5.0f);
            g.setColour (juce::Colour (0xfff6e6ff).withAlpha (a));
            g.fillEllipse (ex - er, ey - er, er * 2.0f, er * 2.0f);
        }
    }
}
