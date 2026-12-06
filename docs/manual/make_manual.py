#!/usr/bin/env python3
# Nocturnal Rig - Copyright (C) 2026 LexLongcoding
# SPDX-License-Identifier: AGPL-3.0-or-later
"""
Builds docs/NocturnalRig-User-Manual.pdf (same layout family as the Bassline YF-21 / X-9 manuals).

Control names, ranges and defaults come from Source/Parameters.h and the preset table from
Source/FactoryPresets.h, so the manual stays in step with the plugin. Panel pictures are cropped
from docs/images/editor.png (written by NocturnalTests).
Requires: pip install reportlab pillow     Run from anywhere: python3 docs/manual/make_manual.py
"""
import os, re, math
from reportlab.lib.pagesizes import letter
from reportlab.lib.units import inch
from reportlab.lib import colors
from reportlab.lib.styles import ParagraphStyle
from reportlab.lib.enums import TA_CENTER
from reportlab.platypus import (BaseDocTemplate, PageTemplate, Frame, Paragraph, Spacer, Table,
                                TableStyle, Image, PageBreak, KeepTogether, NextPageTemplate, CondPageBreak)
from reportlab.graphics.shapes import Drawing, Line, Polygon, Rect, String
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
from PIL import Image as PILImage

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
OUT = os.path.join(ROOT, "docs", "NocturnalRig-User-Manual.pdf")
IMG = os.path.join(ROOT, "docs", "images")
CROPS = os.path.join(IMG, "manual")
VERSION = re.search(r"project\(NocturnalRig VERSION ([0-9.]+)\)", open(os.path.join(ROOT, "CMakeLists.txt")).read()).group(1)
NAME = "Nocturnal Rig"

FONTS = os.path.join(ROOT, "Resources", "Fonts")
pdfmetrics.registerFont(TTFont("Metal", os.path.join(FONTS, "MetalMania-Regular.ttf")))
pdfmetrics.registerFont(TTFont("Cinzel", os.path.join(FONTS, "Cinzel-Variable.ttf")))
pdfmetrics.registerFont(TTFont("Mono", os.path.join(FONTS, "ShareTechMono-Regular.ttf")))

BG     = colors.HexColor("#0c0819")
VIOLET = colors.HexColor("#2a1a4c")
LAV    = colors.HexColor("#c48cff")
MAG    = colors.HexColor("#b03ad0")
TEAL   = colors.HexColor("#1f9e86")
TEALL  = colors.HexColor("#4ff2cf")
INK    = colors.HexColor("#1a1230")
SOFT   = colors.HexColor("#f2eefb")
RULE   = colors.HexColor("#d7ccf2")
MUTED  = colors.HexColor("#5e5885")
DARKT  = colors.HexColor("#0b4f45")

S = {
    "h1":   ParagraphStyle("h1", fontName="Cinzel", fontSize=21, leading=25, textColor=INK, spaceBefore=4, spaceAfter=10),
    "h2":   ParagraphStyle("h2", fontName="Cinzel", fontSize=13.5, leading=17, textColor=MAG, spaceBefore=12, spaceAfter=5, keepWithNext=1),
    "h3":   ParagraphStyle("h3", fontName="Helvetica-Bold", fontSize=10.5, leading=14, textColor=INK, spaceBefore=8, spaceAfter=3, keepWithNext=1),
    "body": ParagraphStyle("body", fontName="Helvetica", fontSize=9.6, leading=13.6, textColor=INK, spaceAfter=6),
    "bul":  ParagraphStyle("bul", fontName="Helvetica", fontSize=9.6, leading=13.4, textColor=INK, leftIndent=14, bulletIndent=3, spaceAfter=2.5),
    "cell": ParagraphStyle("cell", fontName="Helvetica", fontSize=8.6, leading=11, textColor=INK),
    "cells":ParagraphStyle("cells", fontName="Helvetica", fontSize=7.8, leading=9.8, textColor=INK),
    "head": ParagraphStyle("head", fontName="Mono", fontSize=8.6, leading=11, textColor=colors.white),
    "cap":  ParagraphStyle("cap", fontName="Helvetica-Oblique", fontSize=8.4, leading=11, textColor=MUTED, alignment=TA_CENTER, spaceBefore=3, spaceAfter=10),
    "note": ParagraphStyle("note", fontName="Helvetica", fontSize=9, leading=12.6, textColor=INK),
    "toc":  ParagraphStyle("toc", fontName="Helvetica", fontSize=10.5, leading=18, textColor=INK),
}
def P(t, s="body"): return Paragraph(t, S[s])
def M(t): return f"<font face='Mono'>{t}</font>"
def bullets(items): return [Paragraph(i, S["bul"], bulletText="•") for i in items]

def note(text, colour=TEAL):
    t = Table([[Paragraph(text, S["note"])]], colWidths=[6.5 * inch])
    t.setStyle(TableStyle([("BACKGROUND", (0, 0), (-1, -1), SOFT), ("LINEBEFORE", (0, 0), (0, -1), 3, colour),
                           ("LEFTPADDING", (0, 0), (-1, -1), 10), ("RIGHTPADDING", (0, 0), (-1, -1), 10),
                           ("TOPPADDING", (0, 0), (-1, -1), 7), ("BOTTOMPADDING", (0, 0), (-1, -1), 7)]))
    return t

def table(rows, widths, header=True, accent=VIOLET, style="cell"):
    data = [[c if not isinstance(c, str) else Paragraph(c, S["head" if (header and r == 0) else style]) for c in row] for r, row in enumerate(rows)]
    t = Table(data, colWidths=widths, repeatRows=1 if header else 0)
    ts = [("VALIGN", (0, 0), (-1, -1), "MIDDLE"), ("LINEBELOW", (0, 0), (-1, -1), 0.4, RULE),
          ("TOPPADDING", (0, 0), (-1, -1), 4), ("BOTTOMPADDING", (0, 0), (-1, -1), 4),
          ("LEFTPADDING", (0, 0), (-1, -1), 5), ("RIGHTPADDING", (0, 0), (-1, -1), 5)]
    if header: ts.append(("BACKGROUND", (0, 0), (-1, 0), accent))
    ts += [("BACKGROUND", (0, r), (-1, r), SOFT) for r in range(1 if header else 0, len(rows)) if r % 2 == 0]
    t.setStyle(TableStyle(ts))
    return t

def img(path, width):
    iw, ih = PILImage.open(path).size
    return Image(path, width=width, height=width * ih / iw)

def shot(path, width=6.5 * inch, caption=None):
    if not os.path.isabs(path): path = os.path.join(IMG, path)
    out = [img(path, width)]
    if caption: out.append(P(caption, "cap"))
    return KeepTogether(out)

def side(picture, flow, pw):
    return Table([[picture, flow]], colWidths=[pw + 0.15 * inch, 6.5 * inch - pw - 0.15 * inch],
                 style=TableStyle([("VALIGN", (0, 0), (-1, -1), "TOP"), ("LEFTPADDING", (0, 0), (-1, -1), 0)]))

# ---------------------------------------------------------------- crops (positions from PluginEditor.cpp)
PANELS = {"header": (0, 0, 1280, 92), "amp": (110, 102, 1060, 334), "faceplate": (136, 270, 1008, 146),
          "pedal": (128, 470, 272, 276), "gate": (440, 474, 182, 266), "cab": (636, 474, 306, 266), "levels": (956, 474, 214, 266),
          "tuner": (1000, 16, 184, 58)}
os.makedirs(CROPS, exist_ok=True)
_ed = PILImage.open(os.path.join(IMG, "editor.png")).convert("RGB")
assert _ed.size == (1280, 760), "docs/images/editor.png should be the 1280x760 editor screenshot"
def crop(name, pad=6):
    x, y, w, h = PANELS[name]
    p = os.path.join(CROPS, f"panel_{name}.png")
    _ed.crop((max(0, x - pad), max(0, y - pad), min(1280, x + w + pad), min(760, y + h + pad))).save(p)
    return p
CP = {n: crop(n) for n in PANELS}

# ---------------------------------------------------------------- parameters + presets from source
src = open(os.path.join(ROOT, "Source", "Parameters.h")).read()
CHOICES = {m[0]: m[1] for m in re.findall(r'constexpr const char\*\s*(\w+)\s*=\s*"([^"]*)"', src)}
NUM = r'([-0-9.]+)f?'
SPEC_RE = re.compile(r'\{\s*"(\w+)",\s*"([^"]+)",\s*"([^"]+)",\s*' + NUM + r',\s*' + NUM + r',\s*' + NUM + r',\s*U::(\w+),\s*([^,]+?),\s*(true|false)\s*\}')
SPECS = {}
for m in SPEC_RE.findall(src):
    ch = m[7].strip()
    SPECS[m[0]] = dict(id=m[0], name=m[1], knob=m[2], lo=float(m[3]), hi=float(m[4]), default=float(m[5]), unit=m[6],
                       choices=CHOICES[ch].split("|") if ch in CHOICES else None, patch=m[8] == "true")
assert len(SPECS) == 22, f"couldn't read Parameters.h ({len(SPECS)})"

def fmt(v, s):
    u = s["unit"]
    if u == "Dial": return f"{v:g}"
    if u == "Db": return "0 dB" if v == 0 else f"{'+' if v > 0 else ''}{v:g} dB"
    if u == "Toggle": return "ON" if v >= 0.5 else "OFF"
    if u == "Choice": return s["choices"][int(v)]
    return f"{v:g}"
def rng(s):
    if s["unit"] == "Toggle": return "ON / OFF"
    if s["unit"] == "Choice": return ", ".join(s["choices"]) if len(s["choices"]) <= 3 else f"{len(s['choices'])} choices"
    return f"{fmt(s['lo'], s)} to {fmt(s['hi'], s)}"
def controls(rows, accent=VIOLET, widths=None):
    data = [["CONTROL", "WHAT IT DOES", "RANGE", "DEFAULT"]]
    for pid, desc in rows:
        s = SPECS[pid]; data.append([f"<b>{s['knob']}</b>", desc, rng(s), fmt(s["default"], s)])
    return table(data, widths or [1.0 * inch, 3.6 * inch, 1.15 * inch, 0.75 * inch], accent=accent)

psrc = open(os.path.join(ROOT, "Source", "FactoryPresets.h")).read()
PRESETS = []
for m in re.finditer(r'\{\s*"([A-Z0-9 ]+)",\s*\{(.*?)\}\s*\},', psrc, re.S):
    PRESETS.append((m.group(1), {k: float(v) for k, v in re.findall(r'\{\s*"(\w+)",\s*([-0-9.]+)\s*\}', m.group(2))}))
assert len(PRESETS) >= 10 and PRESETS[0][0] == "INIT"
def pv(vals, pid): return vals.get(pid, SPECS[pid]["default"])

# ---------------------------------------------------------------- diagram: the chain
def chain():
    W = 6.5 * inch; H = 1.15 * inch
    d = Drawing(W, H)
    blocks = [("GUITAR", "INPUT trim", MUTED), ("MIASMA DRIVE", "OD808-style", TEAL), ("GATE", "keyed from guitar", TEAL),
              ("RAVEN AMP", "preamp + tone stack", MAG), ("POWER AMP", "RES / PRES / sag", MAG), ("CABINET", "IR or model", LAV), ("OUTPUT", "level + safety clip", MUTED)]
    bw, gap = 54, 10.5
    x = 0
    for i, (t, sub, col) in enumerate(blocks):
        d.add(Rect(x, 22, bw, 46, rx=4, ry=4, fillColor=SOFT, strokeColor=col, strokeWidth=1.3))
        d.add(Rect(x, 64, bw, 4, fillColor=col, strokeColor=None))
        d.add(String(x + bw / 2, 46, t, fontName="Mono", fontSize=6.4, fillColor=INK, textAnchor="middle"))
        d.add(String(x + bw / 2, 34, sub, fontName="Helvetica", fontSize=5.0, fillColor=MUTED, textAnchor="middle"))
        if i < len(blocks) - 1:
            d.add(Line(x + bw, 45, x + bw + gap, 45, strokeColor=MUTED, strokeWidth=1))
            d.add(Polygon([x + bw + gap, 45, x + bw + gap - 4, 47.5, x + bw + gap - 4, 42.5], fillColor=MUTED, strokeColor=None))
        x += bw + gap
    d.add(String(0, 8, "oversampled 4x: pedal, gate, amp", fontName="Helvetica-Oblique", fontSize=6.2, fillColor=MUTED))
    d.add(String(4 * (bw + gap) + 30, 8, "host rate: cab, output", fontName="Helvetica-Oblique", fontSize=6.2, fillColor=MUTED))
    d.scale(W / x, 1.0); d.width = W
    return d

# ---------------------------------------------------------------- pages
def on_cover(c, doc):
    w, h = letter
    c.setFillColor(BG); c.rect(0, 0, w, h, stroke=0, fill=1)
    # teal glow
    for i in range(30, 0, -1):
        c.setFillColor(colors.Color(0.27, 0.94, 0.78, alpha=0.012)); c.circle(w / 2, h - 3.2 * inch, i * 9, stroke=0, fill=1)
    c.setFillColor(LAV); c.rect(0.75 * inch, h - 2.95 * inch, w - 1.5 * inch, 2.5, stroke=0, fill=1)
    c.setFont("Metal", 56); c.setFillColor(colors.HexColor("#eadfff"))
    c.drawString(0.75 * inch, h - 2.2 * inch, "Nocturnal Rig")
    c.setFont("Mono", 12.5); c.setFillColor(TEALL)
    c.drawString(0.78 * inch, h - 2.6 * inch, "MIASMA DRIVE > GATE > RAVEN AMP > 4X12   //   GUITAR AMP SIMULATOR")
    c.setFont("Cinzel", 25); c.setFillColor(colors.white)
    c.drawString(0.75 * inch, h - 3.65 * inch, "USER MANUAL")
    c.setFont("Mono", 11); c.setFillColor(LAV)
    c.drawString(0.78 * inch, h - 4.0 * inch, f"VERSION {VERSION}  //  VST3 + STANDALONE  //  WINDOWS + LINUX")
    iw = w - 1.5 * inch; ih = iw * 760 / 1280
    c.drawImage(os.path.join(IMG, "editor.png"), 0.75 * inch, 1.2 * inch, iw, ih)
    c.setStrokeColor(colors.HexColor("#3a2a66")); c.rect(0.75 * inch, 1.2 * inch, iw, ih)
    c.setFont("Mono", 9); c.setFillColor(colors.HexColor("#8a7fb8"))
    c.drawString(0.78 * inch, 0.75 * inch, "FREE & OPEN SOURCE  //  GNU AGPL v3.0 OR LATER  //  BY LEXLONGCODING")

def on_page(c, doc):
    w, h = letter
    c.setFillColor(BG); c.rect(0, h - 0.42 * inch, w, 0.42 * inch, stroke=0, fill=1)
    c.setFont("Metal", 14); c.setFillColor(colors.HexColor("#eadfff")); c.drawString(0.75 * inch, h - 0.3 * inch, "Nocturnal Rig")
    c.setFont("Mono", 8.5); c.setFillColor(LAV); c.drawRightString(w - 0.75 * inch, h - 0.28 * inch, "USER MANUAL  //  v" + VERSION)
    c.setFillColor(TEALL); c.rect(0, h - 0.45 * inch, w * 0.5, 2, stroke=0, fill=1)
    c.setFillColor(LAV); c.rect(w * 0.5, h - 0.45 * inch, w * 0.5, 2, stroke=0, fill=1)
    c.setFont("Mono", 8.5); c.setFillColor(MUTED); c.drawCentredString(w / 2, 0.45 * inch, str(doc.page))

story = [NextPageTemplate("body"), PageBreak()]
TOC = ["1  Welcome", "2  Installing", "3  Getting your guitar in", "4  Quick start", "5  The editor", "6  How it works",
       "7  Miasma Drive", "8  Noise gate", "9  Raven Amp", "10  Cabinet and IRs", "11  Levels", "12  Presets",
       "13  The Black Dahlia Murder tone", "14  Recipes", "15  MIDI learn", "16  Troubleshooting", "17  Credits and license"]
story += [P("Contents", "h1")] + [P(t, "toc") for t in TOC]
story += [Spacer(1, 12), note("<b>In a hurry?</b> Sections 3 and 4 get you playing. Section 13 is about the "
                              "melodic death metal tone the plugin was built for.", LAV), PageBreak()]

# 1
story += [P("1  Welcome", "h1"),
          P(f"{NAME} is a guitar amp simulator built around one classic metal rig: an OD808-style overdrive used as a "
            "boost, into a 5150/6505-style high-gain head, into a 4x12 cabinet - the chain behind a lot of melodic death "
            "metal, including The Black Dahlia Murder's guitar sound."),
          P("Each piece is modelled from how the circuit works, and every front-panel control of the hardware is there, "
            "on the same 0-10 scale, so settings you read off a real rig carry straight over."),
          P("What's inside", "h2")]
story += bullets([
    "<b>Miasma Drive</b> - OD808-style overdrive: OVERDRIVE, TONE, LEVEL and a footswitch.",
    "<b>Noise gate</b> - essential for tight high-gain playing; listens to the guitar, sits after the pedal.",
    "<b>Raven Amp</b> - the two-channel head: Rhythm (PRE, BRIGHT, CRUNCH, POST), Lead (PRE, POST), LOW, MID, "
    "HIGH, RESONANCE, PRESENCE and the channel switch.",
    "<b>Cabinet</b> - five bundled impulse responses (from the open-source Guitarix project), a built-in filter "
    "model, or load your own IR.",
    "<b>Tuner</b>, input and output meters, MIDI learn on every control.",
    f"<b>{len(PRESETS)} factory presets</b>, level-matched, including two Black Dahlia Murder-style starting points; "
    "save, load, import and export your own.",
    "<b>Low latency</b> - 4 samples (under 0.1 ms) at 48 kHz, so you can play live through it.",
])
story += [PageBreak()]

# 2
story += [P("2  Installing", "h1"), P("Windows (64-bit)", "h2")]
story += bullets([
    f"<b>VST3:</b> copy the whole {M('Nocturnal Rig.vst3')} folder to {M('C:&#92;Program Files&#92;Common Files&#92;VST3&#92;')}, "
    "then rescan plugins in your DAW. It appears as an effect (Distortion / Amp).",
    f"<b>Standalone:</b> double-click {M('Nocturnal Rig.exe')}. The first time, Windows may say <i>\"Windows protected your "
    "PC\"</i> (the app isn't signed with a paid certificate): click <b>More info</b>, then <b>Run anyway</b>.",
])
story += [P("Linux (x86_64)", "h2")]
story += bullets([
    f"<b>VST3:</b> copy {M('Nocturnal Rig.vst3')} to {M('~/.vst3/')} and rescan.",
    f"<b>Standalone:</b> run {M('./&quot;Nocturnal Rig&quot;')} (first {M('chmod +x')} if needed). ALSA and JACK are "
    f"supported; with PipeWire, {M('pw-jack')} works too.",
])
story += [PageBreak()]

# 3
story += [P("3  Getting your guitar in", "h1"),
          P("Plug the guitar into an <b>instrument (Hi-Z) input</b> of your audio interface. Then:")]
story += bullets([
    "<b>In a DAW:</b> put Nocturnal Rig on a mono audio track recording that input, and arm or monitor the track.",
    "<b>Standalone:</b> Options (top-left) &gt; Audio/MIDI Settings: choose your interface, the guitar's input and "
    "your headphones or speakers. Start with headphones to avoid feedback.",
    "<b>Latency:</b> the plugin adds 4 samples. What you feel is the interface buffer: 64-128 samples (ASIO drivers "
    "on Windows) feels like playing an amp.",
])
story += [P("Setting the input level", "h2"),
          P("The models treat 0 dBFS from your interface as 1 volt at the guitar jack, so the pedal and the tubes "
            "clip where the real circuits would - which also means your interface gain matters. Play hard: the INPUT "
            "meter should peak around two-thirds of the way up. If even the clean channel sounds fuzzy, turn the "
            "interface gain or INPUT down; if the lead channel sounds thin and weak, turn it up. Active pickups (EMG) "
            "are hotter than passive ones."),
          note("Set INPUT once for your guitar and interface, then leave it - the presets assume a hot humbucker "
               "peaking at about a third of full scale.", LAV), PageBreak()]

# 4
story += [P("4  Quick start", "h1")]
story += bullets([
    "<b>1.</b> Get the guitar in (section 3).",
    "<b>2.</b> Click the arrows beside the preset LCD and try <b>DAHLIA RHYTHM</b>: Miasma Drive boost, gate, lead channel, Mesa 4x12.",
    "<b>3.</b> If the notes don't stop cleanly when you mute, raise the gate's THRESHOLD; if note tails get cut, lower it.",
    "<b>4.</b> Dial in: more or less gain on LEAD PRE, the bass with LOW and RESONANCE, the bite with HIGH and PRESENCE.",
    "<b>5.</b> Try the cabinets - each changes the voice a lot. Or LOAD IR... for one of your own.",
    "<b>6.</b> Click SAVE to keep your sound as a preset.",
])
story += [Spacer(1, 6), shot(CP["header"], caption="The header: preset LCD (click for the menu), SAVE, LOAD, tuner, MIDI LEARN."), PageBreak()]

# 5
story += [P("5  The editor", "h1"), shot("editor.png", caption="The whole rig with DAHLIA RHYTHM loaded."), P("The header", "h2")]
story += bullets([
    f"<b>Preset LCD</b> - {M('02 // DAHLIA RHYTHM')}; a {M('*')} means you changed it. Turning a knob shows its value "
    "here. Click it for the menu: every preset, Save, Save As, Delete, Load preset file, Export preset file, Open preset folder.",
    "<b>SAVE</b> - save the current settings as a preset (asks for a name). <b>LOAD</b> - load a preset file from anywhere.",
    "<b>Tuner</b> - always listening to the guitar: note, a needle (green when within 3 cents) and the frequency. "
    "<b>Click it to mute</b> the output while you tune; click again to unmute.",
    "<b>MIDI LEARN</b> - assign controller knobs (section 15).",
])
story += [P("Everywhere", "h2")]
story += bullets(["<b>Double-click</b> a knob to reset it. <b>Right-click</b> any control for MIDI learn or reset.",
                  "<b>Hover</b> for a description. <b>Resize</b> from the bottom-right corner (50-150%)."])
story += [PageBreak()]

# 6
story += [P("6  How it works", "h1"), KeepTogether([chain(), P("The signal chain.", "cap")])]
story += bullets([
    "<b>Pedal:</b> the OD808 / Tube Screamer clipping stage only amplifies the part of the signal above about 720 Hz, "
    "and clips it with two diodes in the op-amp's feedback loop; the dry signal is added back. Then a fixed 723 Hz "
    "low-pass with the TONE control blending treble back in, and LEVEL.",
    "<b>Gate:</b> a fast-opening, quickly-closing gate (like an ISP Decimator) that listens to the guitar itself, "
    "so it opens and closes on your playing, not on the amp's hiss.",
    "<b>Preamp:</b> cascaded 12AX7 triode stages. Each has its coupling capacitor, cathode-bypass shelf and plate "
    "roll-off, and a tube curve that clips softly on one side (grid conduction) and harder on the other (cut-off). "
    "Big low notes push the grids into conduction and shift their bias - the woolly \"flub\" of an unboosted high-gain "
    "amp, which the drive's bass cut in front avoids.",
    "<b>Lead channel:</b> a tiny 2 nF coupling capacitor into a middle stage keeps the low end tight; a cold-biased "
    "stage and a cathode follower finish the saturation.",
    "<b>Tone stack:</b> after the gain stages (as on the real amp), modelled exactly as the passive treble / mid / "
    "bass network it is, so the knobs interact like the hardware's.",
    "<b>Power amp:</b> push-pull soft clipping with power-supply sag; RESONANCE and PRESENCE work like the real "
    "controls, which reduce the negative feedback at the low and high end.",
    "Pedal, gate and amp run at four times the sample rate to keep the distortion clean; the cabinet convolution adds "
    "no latency.",
])
story += [PageBreak()]

# 7 pedal
story += [P("7  Miasma Drive", "h1"),
          side(img(CP["pedal"], 2.1 * inch),
               [P("The overdrive pedal. In front of a high-gain amp it's usually used as a <b>boost</b>: OVERDRIVE at 0, "
                  "LEVEL high. That cuts the bass going into the amp and pushes the mids, so palm mutes tighten up and "
                  "fast picking stays articulate."),
                controls([("od_on", "Footswitch: the big button. The LED shows on / off."),
                          ("od_drive", "How much the pedal itself distorts."),
                          ("od_tone", "Darker (low) to brighter (high)."),
                          ("od_level", "Output level - how hard it hits the amp.")],
                         accent=TEAL, widths=[0.95 * inch, 1.95 * inch, 0.75 * inch, 0.6 * inch])], 2.1 * inch),
          Spacer(1, 6),
          note("<b>The metal boost:</b> OVERDRIVE 0, TONE around 5, LEVEL 10 - a widely used setting with OD808s in "
               "front of 5150/6505 amps. Lower the amp's PRE a little when you add the boost.", TEAL)]

# 8 gate
story += [CondPageBreak(3.5 * inch), P("8  Noise gate", "h1"),
          side(img(CP["gate"], 1.5 * inch),
               [P("High gain amplifies everything, including the hum and hiss between notes. The gate closes when you "
                  "stop playing. It listens to the guitar (before the amp), so it reacts to your playing, and closes the "
                  "signal after the pedal."),
                controls([("gate_on", "Gate on / off."),
                          ("gate_thresh", "The level below which it closes. The lamp shows OPEN / SHUT.")],
                         accent=TEAL, widths=[1.0 * inch, 2.35 * inch, 0.95 * inch, 0.6 * inch]),
                Spacer(1, 4),
                P("Set it just above the noise you hear with the strings muted. Too high and note tails and quiet "
                  "notes get chopped.")], 1.5 * inch),
          PageBreak()]

# 9 amp
story += [P("9  Raven Amp", "h1"), shot(CP["amp"], caption="The head: rhythm and lead channels, EQ, power amp, channel switch.")]
story += [controls([
    ("amp_channel", "Click the switch: RHYTHM (clean to crunch) or LEAD (high gain). The unused channel's knobs dim."),
    ("rh_pre", "Rhythm channel gain."),
    ("rh_bright", "Treble boost on the rhythm channel - strongest at low PRE settings, like the real bright cap."),
    ("rh_crunch", "Turns the rhythm channel into a medium-gain crunch channel (extra gain and an extra stage)."),
    ("rh_post", "Rhythm channel volume (into the power amp)."),
    ("ld_pre", "Lead channel gain - the main gain control for metal."),
    ("ld_post", "Lead channel volume (into the power amp)."),
    ("eq_low", "Bass (the tone stack, after the gain stages)."),
    ("eq_mid", "Mids. The 5150 family scoops the mids at noon; turn MID up for leads and to cut through a mix."),
    ("eq_high", "Treble."),
    ("pa_res", "Low-end thump around 95 Hz from the power amp."),
    ("pa_pres", "Upper-mid and treble bite from the power amp."),
], accent=MAG)]
story += [Spacer(1, 4),
          note("POST sets how hard the power amp is driven, not just the volume: high POST adds power-amp saturation and "
               "sag. Use OUTPUT (Levels) for the plugin's final level.", MAG), PageBreak()]

# 10 cab
story += [P("10  Cabinet and IRs", "h1"),
          side(img(CP["cab"], 2.3 * inch),
               [P("The cabinet shapes the sound more than any knob. Pick one with the menu; the LCD shows where it "
                  "came from."),
                table([["CABINET", "WHAT IT IS"],
                       ["<b>4X12</b>", "A closed 4x12, upper-mid bite - the default."],
                       ["<b>MESA 4X12</b>", "A Mesa-style 4x12: scooped, big low end."],
                       ["<b>HIGH GAIN</b>", "Tight and focused."],
                       ["<b>2X12</b>", "Smaller and rounder - good for the clean channel."],
                       ["<b>BRIT</b>", "A British-style 4x12, brighter."],
                       ["<b>MODELLED 4X12</b>", "A built-in filter model, no IR."],
                       ["<b>USER IR</b>", "Your own IR (LOAD IR...)."],
                       ["<b>OFF</b>", "No cab - for an external IR loader or a real cab."]],
                      [1.1 * inch, 2.75 * inch], accent=LAV)], 2.3 * inch)]
story += [P("Your own IR", "h2")]
story += bullets([
    "Click <b>LOAD IR...</b> and pick a .wav or .aif impulse response (any sample rate, mono or stereo - the left "
    "channel is used, up to 2 seconds). CABINET switches to USER IR.",
    "Free cabinet IRs are easy to find online; 4x12 IRs with a Vintage 30-type speaker and an SM57 suit this rig.",
    "Presets you save while using your own IR remember its file path; keep the IR where it is.",
    "IRs are normalised when loaded, so different files land at about the same level.",
])
story += [P("Where the bundled IRs come from", "h2"),
          P("They were extracted from the cabinet data of <b>Guitarix</b>, the open-source Linux amp simulator "
            "(Hermann Meyer, Andreas Degert, Pete Shorthose, Steve Poskitt), licensed GPL-3.0-or-later - see "
            f"{M('Resources/IRs/CREDITS.md')}."), PageBreak()]

# 11 levels
story += [P("11  Levels", "h1"),
          side(img(CP["levels"], 1.75 * inch),
               [controls([("in_trim", "Matches your guitar / interface level to the models (section 3)."),
                          ("out_level", "Final output level.")], accent=MAG, widths=[0.9 * inch, 2.15 * inch, 1.05 * inch, 0.6 * inch]),
                Spacer(1, 4),
                P("The meters show the input (after INPUT) and the output. A safety clip keeps the output under "
                  "0 dBFS; it only acts on the very top of the loudest peaks.")], 1.75 * inch),
          Spacer(1, 6)]

# 12 presets
DESC = {
    "INIT": "Defaults: boost on, lead channel, 4x12.",
    "DAHLIA RHYTHM": "Black Dahlia Murder-style rhythm (section 13): Miasma Drive boost, gate, Mesa 4x12.",
    "DAHLIA NOCTURNAL": "Nocturnal-era settings from song-tone guides: more gain and treble.",
    "CLASSIC BOOSTED": "A published OD808 + 6505+ setting: bright boost, scooped mids, lots of presence.",
    "DOWNTUNED TIGHT": "Low and resonance maxed with treble tamed - for B and below.",
    "BRUTAL DEATH": "More gain, low mids: heavy death metal rhythm.",
    "DRIVE PUSHED": "The Miasma Drive used as an overdrive into a mid-heavy lead channel.",
    "MELODEATH LEAD": "More mids and a touch of Miasma Drive for solos and harmonised leads.",
    "UNBOOSTED LEAD": "The lead channel alone - hear what the boost does.",
    "RHYTHM CRUNCH": "Rhythm channel with CRUNCH: classic hard rock / thrash crunch.",
    "RHYTHM CLEAN": "Rhythm channel, BRIGHT on, 2x12: the clean sound.",
}
assert all(n in DESC for n, _ in PRESETS), [n for n, _ in PRESETS if n not in DESC]
rows = [["PRESET", "WHAT IT IS", "DRIVE D/T/L", "CH", "PRE/POST", "L/M/H", "RES/PR", "CAB"]]
for n, v in PRESETS:
    ch = int(pv(v, "amp_channel"))
    pre, post = (pv(v, "ld_pre"), pv(v, "ld_post")) if ch == 1 else (pv(v, "rh_pre"), pv(v, "rh_post"))
    od = f"{pv(v,'od_drive'):g}/{pv(v,'od_tone'):g}/{pv(v,'od_level'):g}" if pv(v, "od_on") >= 0.5 else "off"
    rows.append([f"<b>{n}</b>", DESC[n], od, "LEAD" if ch else "RHY" + (" +C" if pv(v, "rh_crunch") >= 0.5 else ""),
                 f"{pre:g} / {post:g}", f"{pv(v,'eq_low'):g} / {pv(v,'eq_mid'):g} / {pv(v,'eq_high'):g}",
                 f"{pv(v,'pa_res'):g} / {pv(v,'pa_pres'):g}", SPECS["cab_type"]["choices"][int(pv(v, "cab_type"))]])
story += [P("12  Presets", "h1"),
          P(f"{len(PRESETS)} factory presets. They are level-matched (within about 1 dB of each other with a typical guitar), "
            "so you can compare them by ear."),
          table(rows, [1.1 * inch, 1.62 * inch, 0.66 * inch, 0.48 * inch, 0.74 * inch, 0.74 * inch, 0.55 * inch, 0.61 * inch], style="cells"),
          P("Your own presets", "h2")]
story += bullets([
    "<b>SAVE</b> (header) asks for a name and saves to your preset folder. The preset LCD menu also has Save (update "
    "the user preset you loaded), Save As and Delete.",
    "<b>LOAD</b> loads a preset file from anywhere; <b>Export preset file...</b> (LCD menu) writes one anywhere - handy "
    "for sharing or backing up.",
    "A preset holds every control except the tuner mute, plus the path of your own IR if it uses one. MIDI CC "
    "assignments are saved with your project instead.",
])
story += [table([["SYSTEM", "PRESET FOLDER"], ["Windows", "%APPDATA%&#92;Nocturnal Rig&#92;Presets"], ["Linux", "~/.config/Nocturnal Rig/Presets"]],
                [1.1 * inch, 5.4 * inch]),
          P(f"Presets are small {M('.nocturnal')} XML files. Values are stored by control name in the knobs' own units, so "
            "they keep working in later versions."), PageBreak()]

# 13 BDM
story += [P("13  The Black Dahlia Murder tone", "h1"),
          P("The Black Dahlia Murder's guitar sound - tight, articulate, scooped but cutting, built for fast tremolo "
            "picking and gallops - comes from exactly this kind of rig. What public sources say:")]
story += bullets([
    "<b>Amps:</b> Peavey 5150 / 6505 heads are documented throughout the band's history, live and in the studio, "
    "usually into Mesa 4x12 cabinets.",
    "<b>Boost:</b> a Maxon OD808 in front of the amp, with an ISP Decimator noise gate, is listed for their guitarists.",
    "<b>Settings people post for the tone</b> (forums and song-tone guides, not official): Lead channel Pre around "
    "5.5-9, Low 6-8, Mid 4.5-5, High 5.5-7, Resonance and Presence 6.5-8; the OD808 with drive at 0, tone near noon "
    "and level at full.",
])
story += [P("Getting closer", "h2")]
story += bullets([
    "Start from <b>DAHLIA RHYTHM</b> (or NOCTURNAL for the brighter, gainier 2007-era version).",
    "Use the bridge humbucker; many of their records are in drop or standard tunings down to C - lower tunings want "
    "less LOW and RESONANCE.",
    "Record two takes and pan them hard left and right; most of the \"wall\" on the records is double tracking.",
    "Keep the gain lower than you think - definition matters at those tempos.",
    "The records also carry the guitars, pickups, mics, room and mixing - expect \"that rig\", not the album itself.",
])
story += [Spacer(1, 6), note("Nocturnal Rig is not affiliated with or endorsed by The Black Dahlia Murder, Maxon or "
                             "Peavey. The names describe the tone and gear that inspired the presets.", MUTED), PageBreak()]

# 14 recipes
story += [P("14  Recipes", "h1"),
          table([["GOAL", "TRY"],
                 ["<b>Tighter palm mutes</b>", "Miasma Drive on (OVERDRIVE 0, LEVEL 10), less LOW, less PRE."],
                 ["<b>More chug</b>", "RESONANCE up, LOW up a little, MESA 4X12."],
                 ["<b>Cut through a mix</b>", "MID up (5-6), PRESENCE up, HIGH no higher than 6."],
                 ["<b>Less fizz</b>", "HIGH and PRESENCE down, try 4X12 or HIGH GAIN cab, a little less PRE."],
                 ["<b>Leads that sing</b>", "LEAD PRE 6-7, MID 6-7, drive OVERDRIVE 1-3."],
                 ["<b>Low tunings</b>", "LOW 5-6 with RESONANCE lower, or DOWNTUNED TIGHT for a scooped modern feel."],
                 ["<b>Crunch</b>", "RHYTHM channel, CRUNCH on, PRE 5-7, drive off."],
                 ["<b>Clean</b>", "RHYTHM channel, PRE 2-3, BRIGHT on, gate off, 2X12."],
                 ["<b>Your own cab</b>", "LOAD IR... or OFF and an IR loader after the plugin."]],
                [1.6 * inch, 4.9 * inch], accent=LAV)]

# 15 MIDI learn
story += [P("15  MIDI learn", "h1")]
story += bullets([
    "Click <b>MIDI LEARN</b>: every control shows its controller number or --.",
    "Click a control, then move a knob or fader on your controller; repeat for the next one. <b>Esc</b> cancels.",
    "Or right-click any control and choose <b>Learn MIDI CC...</b>.",
    "Switches (channel, footswitch, gate) flip at the middle of the controller's travel - so a footswitch pedal "
    "sending CC can switch the drive or the channel.",
    "Your DAW has to send MIDI to the effect (route the controller or a MIDI track to it).",
])
story += [shot("learn_mode.png", width=5.4 * inch, caption="MIDI LEARN mode."), PageBreak()]

# 16 troubleshooting
trouble = [
    ("Fuzzy even on the clean channel", "Input too hot: lower INPUT or the interface gain (section 3)."),
    ("Thin, weak lead sound", "Input too low: raise INPUT or the interface gain. Check the bridge pickup is selected."),
    ("Hiss / hum between notes", "Raise the gate THRESHOLD. Check the guitar's cable and grounding."),
    ("Note tails get cut off", "Lower the gate THRESHOLD."),
    ("Delay between picking and hearing", "Lower the interface buffer (64-128 samples, ASIO on Windows). The plugin adds 4 samples."),
    ("Woolly, flubby low end", "Turn the Miasma Drive on (OVERDRIVE 0, LEVEL 10), lower LOW / RESONANCE, lower PRE."),
    ("Harsh, fizzy top", "Lower HIGH and PRESENCE, try another cab or IR."),
    ("No sound", "Tuner mute is on (the tuner says MUTED - click it). Check CABINET isn't USER IR without an IR loaded."),
    ("USER IR does nothing", "Click LOAD IR... and pick a .wav. If a preset points at a moved IR, load it again."),
    ("Feedback / howl in the Standalone", "Use headphones, or lower the volume - the mic or guitar is picking up the speakers."),
    ("DAW doesn't list it", "Check the .vst3 is in your VST3 folder, rescan; look under effects, not instruments."),
    ("Windows says the app is unsafe", "More info > Run anyway (unsigned app)."),
]
story += [P("16  Troubleshooting", "h1"), table([["PROBLEM", "WHAT TO DO"]] + [[f"<b>{a}</b>", b] for a, b in trouble], [2.2 * inch, 4.3 * inch]), PageBreak()]

# 17 credits
story += [P("17  Credits and license", "h1"),
          P(f"{NAME} is free software: you can redistribute it and/or modify it under the terms of the <b>GNU Affero "
            "General Public License</b>, version 3 or (at your option) any later version, without any warranty."),
          P("Built with", "h2")]
story += bullets([
    "<b>JUCE 8</b> (juce.com), under the AGPLv3.",
    "<b>Cabinet IRs</b> from <b>Guitarix</b> by Hermann Meyer, Andreas Degert, Pete Shorthose and Steve Poskitt (GPL-3.0-or-later).",
    "<b>VST 3 SDK</b> by Steinberg Media Technologies GmbH. VST is a trademark of Steinberg Media Technologies GmbH.",
    "Fonts: <b>Metal Mania</b> (Open Window), <b>Cinzel</b> (Natanael Gama), <b>Share Tech Mono</b> (Carrois Type Design) - SIL Open Font License 1.1.",
    "The tone stack follows D. T. Yeh and J. O. Smith, \"Discretization of the '59 Fender Bassman tone stack\", DAFx 2006.",
    "Inspired by the Maxon OD808, the Peavey 5150/6505 and 4x12 cabinets. Not affiliated with Maxon, Peavey, "
    "The Black Dahlia Murder or any other company or artist named here.",
])
story += [Spacer(1, 10), P(f"{NAME} - Copyright (C) 2026 LexLongcoding. Manual for version {VERSION}.", "cap")]

doc = BaseDocTemplate(OUT, pagesize=letter, leftMargin=inch, rightMargin=inch, topMargin=0.85 * inch, bottomMargin=0.8 * inch,
                      title=f"{NAME} User Manual", author="LexLongcoding")
frame = Frame(doc.leftMargin, doc.bottomMargin, doc.width, doc.height, id="f")
doc.addPageTemplates([PageTemplate(id="cover", frames=[frame], onPage=on_cover), PageTemplate(id="body", frames=[frame], onPage=on_page)])
doc.build(story)
print("wrote", OUT)
