/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (DAMPF) */
#include "PluginEditor.h"
#include "SwtdGesture.h"
#include "BinaryData.h"
#include "Art.h"
#include "Metal.h"
#include <cmath>
#include <cstring>
#include "../common/SwtdPicture.h"

using namespace dp_ui;
using juce::Colour;

namespace {
constexpr float PI = 3.14159265f;
const Colour INK(0xffeeece4), MINT(0xffc6f2cc), RED(0xffff2a1c), GREEN(0xff4dff74), AMBER(0xffffb020);
constexpr float ART = 2.0f;                  /* the materials' pixels per unit */

/* the two faces: the classic's (black, on its walnut cheek) and the monster's (gunmetal, stapled on, 3 units lower) */
constexpr float CHEEK = 78.0f, DF_X0 = CHEEK, DF_X1 = 1236.0f, SEAM = 1240.0f, ED_X0 = 1244.0f, ED_X1 = 2002.0f, ED_DY = 3.0f;
/* the classic's grid: ten columns, three rows (A, B and the switches) */
inline float cx(float i) { return 150.0f + 110.0f * i; }
constexpr float RA = 168.0f, RB = 322.0f, RC = 452.0f;
/* the steps */
inline float sx(float i) { return 412.0f + 105.0f * i; }
constexpr float Y_PITCH = 612.0f, Y_LED = 692.0f, Y_VEL = 772.0f, Y_SEL = 866.0f, Y_PAGE = 944.0f;
/* the monster's column */
inline float kx(float i) { return 1680.0f + 85.0f * i; }
/* the patchbay */
inline float jx(int c) { return 1318.0f + 80.0f * (float)c; }
inline float jy(int r) { return 128.0f + 86.0f * (float)r; }

const Colour CABLE[8] = { Colour(0xffd23a2e), Colour(0xffeec23a), Colour(0xff2f7fd6), Colour(0xff3fae52),
                          Colour(0xffe9782a), Colour(0xff9256c6), Colour(0xff262626), Colour(0xffe4e2da) };
const char *const CABLE_NAME[8] = { "RED", "YELLOW", "BLUE", "GREEN", "ORANGE", "PURPLE", "BLACK", "WHITE" };

/* a 5 x 7 dot-matrix character set (the display) */
struct Glyph { char c; juce::uint8 rows[7]; };
const Glyph GLYPHS[] = {
    { '0', { 14, 17, 19, 21, 25, 17, 14 } }, { '1', { 4, 12, 4, 4, 4, 4, 14 } }, { '2', { 14, 17, 1, 2, 4, 8, 31 } },
    { '3', { 31, 2, 4, 2, 1, 17, 14 } }, { '4', { 2, 6, 10, 18, 31, 2, 2 } }, { '5', { 31, 16, 30, 1, 1, 17, 14 } },
    { '6', { 6, 8, 16, 30, 17, 17, 14 } }, { '7', { 31, 1, 2, 4, 8, 8, 8 } }, { '8', { 14, 17, 17, 14, 17, 17, 14 } },
    { '9', { 14, 17, 17, 15, 1, 2, 12 } }, { 'A', { 14, 17, 17, 31, 17, 17, 17 } }, { 'B', { 30, 17, 17, 30, 17, 17, 30 } },
    { 'C', { 14, 17, 16, 16, 16, 17, 14 } }, { 'D', { 28, 18, 17, 17, 17, 18, 28 } }, { 'E', { 31, 16, 16, 30, 16, 16, 31 } },
    { 'F', { 31, 16, 16, 30, 16, 16, 16 } }, { 'G', { 14, 17, 16, 23, 17, 17, 15 } }, { 'H', { 17, 17, 17, 31, 17, 17, 17 } },
    { 'I', { 14, 4, 4, 4, 4, 4, 14 } }, { 'J', { 7, 2, 2, 2, 2, 18, 12 } }, { 'K', { 17, 18, 20, 24, 20, 18, 17 } },
    { 'L', { 16, 16, 16, 16, 16, 16, 31 } }, { 'M', { 17, 27, 21, 21, 17, 17, 17 } }, { 'N', { 17, 17, 25, 21, 19, 17, 17 } },
    { 'O', { 14, 17, 17, 17, 17, 17, 14 } }, { 'P', { 30, 17, 17, 30, 16, 16, 16 } }, { 'Q', { 14, 17, 17, 17, 21, 18, 13 } },
    { 'R', { 30, 17, 17, 30, 20, 18, 17 } }, { 'S', { 15, 16, 16, 14, 1, 1, 30 } }, { 'T', { 31, 4, 4, 4, 4, 4, 4 } },
    { 'U', { 17, 17, 17, 17, 17, 17, 14 } }, { 'V', { 17, 17, 17, 17, 17, 10, 4 } }, { 'W', { 17, 17, 17, 21, 21, 21, 10 } },
    { 'X', { 17, 17, 10, 4, 10, 17, 17 } }, { 'Y', { 17, 17, 17, 10, 4, 4, 4 } }, { 'Z', { 31, 1, 2, 4, 8, 16, 31 } },
    { '-', { 0, 0, 0, 31, 0, 0, 0 } }, { '.', { 0, 0, 0, 0, 0, 12, 12 } }, { ':', { 0, 12, 12, 0, 12, 12, 0 } },
    { '/', { 0, 1, 2, 4, 8, 16, 0 } }, { '%', { 24, 25, 2, 4, 8, 19, 3 } }, { '+', { 0, 4, 4, 31, 4, 4, 0 } },
    { '#', { 10, 10, 31, 10, 31, 10, 10 } }, { '>', { 8, 4, 2, 1, 2, 4, 8 } }, { '<', { 2, 4, 8, 16, 8, 4, 2 } },
    { '!', { 4, 4, 4, 4, 4, 0, 4 } }, { '?', { 14, 17, 1, 2, 4, 0, 4 } }, { '\'', { 12, 4, 8, 0, 0, 0, 0 } },
    { '(', { 2, 4, 8, 8, 8, 4, 2 } }, { ')', { 8, 4, 2, 2, 2, 4, 8 } }, { '*', { 0, 4, 21, 14, 21, 4, 0 } },
    { '=', { 0, 0, 31, 0, 31, 0, 0 } }, { '_', { 0, 0, 0, 0, 0, 0, 31 } }, { '&', { 12, 18, 20, 8, 21, 18, 13 } },
    { '\x02', { 4, 6, 7, 7, 7, 6, 4 } },
};
const juce::uint8 *glyph(char c)
{
    if (c >= 'a' && c <= 'z') c = (char)(c - 32);
    for (auto &g : GLYPHS) if (g.c == c) return g.rows;
    return nullptr;
}

/* a jagged arc between two points (the awakening, the bolt) */
void arc(juce::Graphics &g, P2 a, P2 b, juce::Random &r, float width, Colour c)
{
    juce::Path p;
    p.startNewSubPath(a);
    P2 d = b - a;
    float len = d.getDistanceFromOrigin();
    if (len < 1.0f) return;
    P2 n(-d.y / len, d.x / len);
    int seg = juce::jmax(3, (int)(len / 14.0f));
    for (int i = 1; i < seg; i++) {
        float t = (float)i / (float)seg;
        p.lineTo(a + d * t + n * (r.nextFloat() - 0.5f) * len * 0.16f);
    }
    p.lineTo(b);
    for (int k = 3; k >= 1; k--) {
        g.setColour(c.withAlpha(0.10f));
        g.strokePath(p, juce::PathStrokeType(width * (float)k * 2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    g.setColour(c.interpolatedWith(Colour(0xffffffff), 0.7f));
    g.strokePath(p, juce::PathStrokeType(width, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}
} // namespace

/* ------------------------------------------------------------------------------------ fonts --- */
static Fonts *fonts = nullptr;
Fonts &Fonts::get()
{
    if (fonts == nullptr) {
        fonts = new Fonts();
        fonts->regular = juce::Typeface::createSystemTypefaceFor(BinaryData::DejaVuSansCondensed_ttf, BinaryData::DejaVuSansCondensed_ttfSize);
        fonts->bold = juce::Typeface::createSystemTypefaceFor(BinaryData::DejaVuSansCondensedBold_ttf, BinaryData::DejaVuSansCondensedBold_ttfSize);
    }
    return *fonts;
}
void Fonts::release() { delete fonts; fonts = nullptr; }
void releaseBackground();
UiResources::~UiResources() { Fonts::release(); dp_art::releaseCaches(); dp_metal::release(); releaseBackground(); }
juce::Font Fonts::label(float h) const { return juce::Font(juce::FontOptions(regular).withHeight(h)); }
juce::Font Fonts::heavy(float h) const { return juce::Font(juce::FontOptions(bold).withHeight(h)); }

/* ---------------------------------------------------------------------------------- control --- */
Control::Control(Panel &p, Bind b, int o) : bind(b), off(o), panel(p) {}
int Control::param() const
{
    switch (bind) {
    case B_LAYER: return P_L(panel.layer(), off);
    case B_PITCH: return P_L(panel.layer(), L_PITCH + panel.page() * 8 + off);
    case B_VEL: return P_L(panel.layer(), L_VEL + panel.page() * 8 + off);
    default: return off;
    }
}
bool Control::monster() const { return dp_param_monster(param()) != 0; }
float Control::value() const
{
    if (panel.lockMode() && lockable())
        if (auto *lk = panel.findLock(panel.layer(), panel.selStep(), off)) return lk->v;
    return panel.proc.value(param());
}
float Control::lo() const { return dp_param_min(param()); }
float Control::hi() const { return dp_param_max(param()); }
void Control::setValue(float v)
{
    v = juce::jlimit(lo(), hi(), v);
    if (panel.lockMode() && lockable()) {
        if (!panel.writeLock(off, v)) panel.message("4 LOCKS ON THIS STEP");
        panel.touched(param());
        repaint();
        return;
    }
    panel.proc.setValue(param(), v);
    panel.touched(param());
}
bool Control::hostMenu(const juce::MouseEvent &e)
{
    menuClick = e.mods.isPopupMenu();
    if (!menuClick) return false;
    if (auto *ed = findParentComponentOfClass<juce::AudioProcessorEditor>())
        if (auto *host = ed->getHostContext())
            if (auto menu = host->getContextMenuForParameter(panel.proc.param(param())))
                menu->showNativeMenu(ed->getMouseXYRelative());
    return true;
}
void Control::begin()
{
    gesture = !(panel.lockMode() && lockable());
    if (gesture) swtd::gestureBegin(panel.proc.param(param()));
    panel.touched(param());
}
void Control::end() { if (gesture) swtd::gestureEnd(panel.proc.param(param())); gesture = false; }
bool Control::changed()
{
    float v = value();
    int p = param();
    int lk = panel.lockMode() && lockable() && panel.findLock(panel.layer(), panel.selStep(), off) ? 1 : 0;
    if (v == drawn && p == drawnParam && lk == drawnLock) return false;
    drawn = v; drawnParam = p; drawnLock = lk;
    return true;
}

/* ------------------------------------------------------------------------------------- knob --- */
Knob::Knob(Panel &p, Bind b, int o, Kind k, juce::uint32 v) : Control(p, b, o), kind(k), variant(v) {}
float Knob::diameter() const { return kind == MAIN ? 62.0f : kind == BIG ? 82.0f : 44.0f; }

void Knob::paint(juce::Graphics &g)
{
    float d = diameter();
    auto c = getBounds().toFloat().getCentre();
    auto imgs = dp_art::knob(d, c, variant, ART);
    float size = imgs.size;
    juce::Rectangle<float> r(((float)getWidth() - size) * 0.5f, ((float)getHeight() - size) * 0.5f, size, size);
    float cxx = r.getCentreX(), cyy = r.getCentreY(), R = d * 0.5f;
    /* a lock on this step: a green ring around the knob */
    bool locked = panel.lockMode() && lockable() && panel.findLock(panel.layer(), panel.selStep(), off) != nullptr;
    if (locked) {
        for (int i = 4; i >= 1; i--) { g.setColour(GREEN.withAlpha(0.07f)); g.drawEllipse(cxx - R - 4 - i, cyy - R - 4 - i, 2 * (R + 4 + i), 2 * (R + 4 + i), 2.0f); }
        g.setColour(GREEN.withAlpha(0.85f)); g.drawEllipse(cxx - R - 4, cyy - R - 4, 2 * (R + 4), 2 * (R + 4), 1.6f);
    }
    g.setOpacity(1.0f); g.drawImage(imgs.body, r, juce::RectanglePlacement::stretchToFit);
    float norm = (value() - lo()) / std::max(0.001f, hi() - lo());
    float a = -0.75f * PI + 1.5f * PI * norm;
    float s = std::sin(a), co = -std::cos(a);
    float wear = (float)((variant >> 7) & 255) / 255.0f;
    float w = d * 0.075f;
    g.setColour(Colour(0x60000000));
    g.drawLine(cxx + s * R * 0.16f, cyy + co * R * 0.16f + 0.5f, cxx + s * R * 0.8f, cyy + co * R * 0.8f + 0.5f, w + 0.8f);
    Colour paintC = Colour(0xfff6f5f0).interpolatedWith(Colour(0xffe4ddcc), wear * 0.7f);
    if (locked) paintC = paintC.interpolatedWith(GREEN, 0.55f);
    juce::Path ptr;
    ptr.startNewSubPath(cxx + s * R * 0.16f, cyy + co * R * 0.16f);
    ptr.lineTo(cxx + s * R * 0.71f, cyy + co * R * 0.71f);
    g.setColour(paintC.withAlpha(0.94f));
    g.strokePath(ptr, juce::PathStrokeType(w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour(paintC.withMultipliedBrightness(0.62f).withAlpha(0.85f - 0.4f * wear));
    g.drawLine(cxx + s * R * 0.71f, cyy + co * R * 0.71f, cxx + s * R * 0.8f, cyy + co * R * 0.8f, w * 0.9f);
    if (wear > 0.6f) {
        g.setColour(Colour(0xff161616));
        float t = 0.4f + 0.25f * wear;
        g.fillEllipse(cxx + s * R * t - w * 0.3f, cyy + co * R * t - w * 0.3f, w * 0.6f, w * 0.6f);
    }
    g.setOpacity(1.0f); g.drawImage(imgs.gloss, r, juce::RectanglePlacement::stretchToFit);
}

void Knob::mouseDown(const juce::MouseEvent &e) { if (hostMenu(e)) return; startV = value(); begin(); }
void Knob::mouseDrag(const juce::MouseEvent &e)
{
    if (menuClick || e.mods.isPopupMenu()) return;
    float range = hi() - lo();
    float sens = e.mods.isShiftDown() ? 900.0f : 220.0f;
    if (dp_param_info(param())->kind == PK_CHOICE) sens = juce::jmax(60.0f, 24.0f * range);
    setValue(startV - (float)e.getDistanceFromDragStartY() / sens * range);
}
void Knob::mouseUp(const juce::MouseEvent &) { if (!menuClick) end(); menuClick = false; }
void Knob::mouseDoubleClick(const juce::MouseEvent &e)
{
    if (e.mods.isPopupMenu()) return;
    begin(); setValue(panel.proc.param(param())->convertFrom0to1(panel.proc.param(param())->getDefaultValue())); end();
}
void Knob::mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w)
{
    float step = dp_param_info(param())->kind == PK_CHOICE ? ((float) swtd::wheelSteps(this, w)) : w.deltaY * 0.05f * (hi() - lo());
    begin(); setValue(value() + step); end();
}

/* ----------------------------------------------------------------------------------- toggle --- */
static int togglePositions(int p) { auto *d = dp_param_info(p); return d->kind == PK_CHOICE ? d->count : 2; }
/* the position from the top (0) of a value: a switch's ON is up, a choice's first is up */
static int togglePos(int p, float v)
{
    auto *d = dp_param_info(p);
    if (d->kind == PK_SWITCH) return v > 0.5f ? 0 : 1;
    return juce::jlimit(0, d->count - 1, (int)std::lround(v));
}
static float toggleValue(int p, int pos)
{
    auto *d = dp_param_info(p);
    if (d->kind == PK_SWITCH) return pos == 0 ? 1.0f : 0.0f;
    return (float)pos;
}
void Toggle::paint(juce::Graphics &g)
{
    int n = togglePositions(param()), k = togglePos(param(), value());
    sheet->load(BinaryData::togglechrome_png, BinaryData::togglechrome_pngSize);
    sheet->draw(g, getLocalBounds().toFloat().getCentre(), 0.88f, swtd::ToggleSheet::way(k, n, true), (int)(variant % 4));
}
void Toggle::mouseDown(const juce::MouseEvent &e)
{
    if (hostMenu(e)) return;
    int n = togglePositions(param()), k = togglePos(param(), value());
    bool up = e.position.y < (float)getHeight() * 0.5f;
    int nk = juce::jlimit(0, n - 1, k + (up ? -1 : 1));
    if (nk == k) nk = up ? n - 1 : 0;                 /* (at the end: a click goes round) */
    begin(); setValue(toggleValue(param(), nk)); end();
    repaint();
}

/* -------------------------------------------------------------------------------- LED switch --- */
void LedSwitch::paint(juce::Graphics &g)
{
    dp_art::led(g, getLocalBounds().toFloat().getCentre(), 4.6f, value() > 0.5f ? 1.0f : 0.0f, colour);
}
void LedSwitch::mouseDown(const juce::MouseEvent &e)
{
    if (hostMenu(e)) return;
    begin(); setValue(value() > 0.5f ? 0.0f : 1.0f); end();
    repaint();
}

/* ----------------------------------------------------------------------------------- HFader --- */
void HFader::paint(juce::Graphics &g)
{
    float v = juce::jlimit(0.0f, 1.0f, value());
    float x = 22.0f + v * TRAVEL;
    auto img = dp_art::faderCap(getBounds().toFloat().getCentre(), variant, ART);
    juce::Graphics::ScopedSaveState ss(g);
    g.addTransform(juce::AffineTransform::rotation(-PI * 0.5f, x, (float)getHeight() * 0.5f));
    g.setOpacity(1.0f);
    g.drawImage(img, juce::Rectangle<float>(x - 22.0f, (float)getHeight() * 0.5f - 17.0f, 44.0f, 34.0f), juce::RectanglePlacement::stretchToFit);
}
void HFader::mouseDown(const juce::MouseEvent &e) { if (hostMenu(e)) return; startV = value(); begin(); }
void HFader::mouseDrag(const juce::MouseEvent &e)
{
    if (menuClick || e.mods.isPopupMenu()) return;
    float sens = e.mods.isShiftDown() ? TRAVEL * 4.0f : TRAVEL;
    setValue(startV + (float)e.getDistanceFromDragStartX() / sens);
}
void HFader::mouseUp(const juce::MouseEvent &) { if (!menuClick) end(); menuClick = false; }
void HFader::mouseDoubleClick(const juce::MouseEvent &e) { if (e.mods.isPopupMenu()) return; begin(); setValue(0.0f); end(); }

/* --------------------------------------------------------------------------------- DataKnob --- */
void DataKnob::paint(juce::Graphics &g)
{
    const float d = 44.0f;
    auto c = getBounds().toFloat().getCentre();
    auto imgs = dp_art::knob(d, c, variant, ART);
    float size = imgs.size;
    juce::Rectangle<float> r(((float)getWidth() - size) * 0.5f, ((float)getHeight() - size) * 0.5f, size, size);
    g.setOpacity(1.0f); g.drawImage(imgs.body, r, juce::RectanglePlacement::stretchToFit);
    float v = get ? juce::jlimit(0.0f, 1.0f, get()) : 0.0f;
    float a = -0.75f * PI + 1.5f * PI * v, R = d * 0.5f, cxx = r.getCentreX(), cyy = r.getCentreY();
    float s = std::sin(a), co = -std::cos(a), w = d * 0.075f;
    juce::Path ptr;
    ptr.startNewSubPath(cxx + s * R * 0.16f, cyy + co * R * 0.16f);
    ptr.lineTo(cxx + s * R * 0.71f, cyy + co * R * 0.71f);
    g.setColour(Colour(0xf0f6f5f0));
    g.strokePath(ptr, juce::PathStrokeType(w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setOpacity(1.0f); g.drawImage(imgs.gloss, r, juce::RectanglePlacement::stretchToFit);
}
void DataKnob::mouseDown(const juce::MouseEvent &e)
{
    if (e.mods.isPopupMenu()) {
        juce::PopupMenu m;
        m.addItem(1, "Every step to this value");
        m.addItem(2, "Every step back to its default");
        m.showMenuAsync(juce::PopupMenu::Options(), [this](int r) { if (r > 0 && menu) menu(r); });
        return;
    }
    startV = get ? get() : 0.0f;
}
void DataKnob::mouseDrag(const juce::MouseEvent &e)
{
    if (e.mods.isPopupMenu() || !set) return;
    float sens = e.mods.isShiftDown() ? 900.0f : 220.0f;
    set(juce::jlimit(0.0f, 1.0f, startV - (float)e.getDistanceFromDragStartY() / sens));
    repaint();
}
void DataKnob::mouseDoubleClick(const juce::MouseEvent &) { if (set && def) { set(def()); repaint(); } }
void DataKnob::mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w)
{
    if (set && get) { set(juce::jlimit(0.0f, 1.0f, get() + w.deltaY * 0.05f)); repaint(); }
}

/* --------------------------------------------------------------------------------- HwButton --- */
HwButton::HwButton(Panel &p, float d, P2 lo, bool led, juce::uint32 v, Colour lc)
    : ledColour(lc), panel(p), capD(d), ledOff(lo), hasLed(led), variant(v) {}
P2 HwButton::capCentre() const
{
    float minX = hasLed ? std::min(0.0f, ledOff.x) : 0.0f, minY = hasLed ? std::min(0.0f, ledOff.y) : 0.0f;
    return { capD * 0.5f + 10.0f - minX, capD * 0.5f + 10.0f - minY };
}
void HwButton::paint(juce::Graphics &g)
{
    auto c = capCentre();
    if (capD > 0) {
        float size = capD + 18.0f;
        auto img = dp_art::buttonCap(capD, getPosition().toFloat() + c, variant, ART);
        auto r = juce::Rectangle<float>(c.x - size * 0.5f, c.y - size * 0.5f + (down ? 0.7f : 0.0f), size, size);
        g.setOpacity(1.0f); g.drawImage(img, r, juce::RectanglePlacement::stretchToFit);
        if (down) { g.setColour(Colour(0x30000000)); g.fillEllipse(c.x - capD * 0.5f, c.y - capD * 0.5f + 0.7f, capD, capD); }
    }
    if (hasLed) dp_art::led(g, c + ledOff, 4.2f, shown < 0 ? 0.0f : shown, ledColour);
}
void HwButton::mouseDown(const juce::MouseEvent &e)
{
    down = true; repaint();
    if (onPress) onPress(e);
}
void HwButton::mouseUp(const juce::MouseEvent &e) { down = false; repaint(); if (onRelease) onRelease(e); }

/* ------------------------------------------------------------------------------ FrankButton --- */
void FrankButton::paint(juce::Graphics &g)
{
    auto b = getLocalBounds().toFloat();
    auto c = b.getCentre();
    float R = 50.0f;
    float aw = juce::jlimit(0.0f, 1.0f, panel.proc.awake.load());
    if (panel.awake()) aw = std::max(aw, 0.25f);
    /* its bezel: a heavy chrome ring on a black collar */
    g.setColour(Colour(0x90000000)); g.fillEllipse(c.x - R - 9 + 3, c.y - R - 9 + 5, 2 * (R + 9), 2 * (R + 9));
    juce::ColourGradient bz(Colour(0xfff2f3f4), c.x - R, c.y - R, Colour(0xff2c2e31), c.x + R, c.y + R, false);
    bz.addColour(0.45, Colour(0xff8d9095)); bz.addColour(0.7, Colour(0xff505357));
    g.setGradientFill(bz); g.fillEllipse(c.x - R - 9, c.y - R - 9, 2 * (R + 9), 2 * (R + 9));
    g.setColour(Colour(0xff060606)); g.fillEllipse(c.x - R - 2, c.y - R - 2, 2 * (R + 2), 2 * (R + 2));
    /* the glass: deep green, lit from inside - faint and slow asleep, bright and restless awake */
    float t = phase;
    float breathe = 0.5f + 0.5f * std::sin(t * (0.9f + 5.0f * aw));
    float glow = 0.18f + 0.12f * breathe + aw * (0.62f + 0.12f * std::sin(t * 17.0f) * std::sin(t * 5.3f));
    glow = juce::jlimit(0.0f, 1.0f, glow);
    Colour deep(0xff04170a), lit(0xff3dff6a);
    juce::ColourGradient gl(lit.interpolatedWith(Colour(0xffeaffef), glow * 0.55f).withMultipliedBrightness(0.35f + 0.65f * glow),
                            c.x - R * 0.1f, c.y - R * 0.05f, deep, c.x + R * 0.9f, c.y + R * 0.95f, true);
    g.setGradientFill(gl); g.fillEllipse(c.x - R, c.y - R, 2 * R, 2 * R);
    /* the shimmer: slow caustics moving in the glass */
    {
        juce::Graphics::ScopedSaveState ss(g);
        juce::Path clip; clip.addEllipse(c.x - R, c.y - R, 2 * R, 2 * R);
        g.reduceClipRegion(clip);
        for (int i = 0; i < 7; i++) {
            float a = t * (0.35f + 0.11f * (float)i) + (float)i * 1.7f;
            float rr = R * (0.25f + 0.55f * (0.5f + 0.5f * std::sin(a * 1.3f + (float)i)));
            P2 p(c.x + std::cos(a) * rr * 0.8f, c.y + std::sin(a * 0.8f) * rr * 0.7f);
            float s = R * (0.22f + 0.1f * std::sin(a * 2.1f));
            juce::ColourGradient cg(Colour(0xffb8ffc8).withAlpha(0.10f + 0.22f * glow), p.x, p.y, Colour(0x0000ff40), p.x + s, p.y + s, true);
            g.setGradientFill(cg); g.fillEllipse(p.x - s, p.y - s, 2 * s, 2 * s);
        }
        /* the filament inside: a little coil, glowing with the monster */
        g.setColour(Colour(0xffd9ffe0).withAlpha(0.18f + 0.7f * aw));
        juce::Path coil;
        for (int i = 0; i <= 40; i++) {
            float u = (float)i / 40.0f;
            P2 p(c.x - R * 0.42f + u * R * 0.84f, c.y + R * 0.08f + std::sin(u * PI * 9.0f) * R * 0.07f);
            if (i == 0) coil.startNewSubPath(p); else coil.lineTo(p);
        }
        g.strokePath(coil, juce::PathStrokeType(1.3f));
        /* its reflection of the lamp, top left; the dust on the glass */
        juce::ColourGradient hl(Colour(0x90ffffff), c.x - R * 0.45f, c.y - R * 0.55f, Colour(0x00ffffff), c.x - R * 0.05f, c.y - R * 0.1f, true);
        g.setGradientFill(hl); g.fillEllipse(c.x - R * 0.8f, c.y - R * 0.85f, R * 0.85f, R * 0.55f);
        juce::Random dr(4711);
        for (int i = 0; i < 26; i++) {
            float x = c.x + (dr.nextFloat() - 0.5f) * 1.8f * R, y = c.y + (dr.nextFloat() - 0.5f) * 1.8f * R, s = 0.3f + dr.nextFloat() * 0.8f;
            g.setColour(Colour(0xffe6e2d6).withAlpha(0.15f + 0.25f * dr.nextFloat()));
            g.fillEllipse(x, y, s, s);
        }
    }
    /* the light it throws on the bezel */
    if (glow > 0.2f) {
        g.setColour(lit.withAlpha(0.12f * glow));
        g.drawEllipse(c.x - R - 5, c.y - R - 5, 2 * (R + 5), 2 * (R + 5), 5.0f);
    }
}
void FrankButton::mouseDown(const juce::MouseEvent &e)
{
    if (hostMenu(e)) return;
    begin(); setValue(value() > 0.5f ? 0.0f : 1.0f); end();
    panel.message(value() > 0.5f ? "IT'S ALIVE!" : "THE MONSTER SLEEPS");
}

void BoltButton::paint(juce::Graphics &g)
{
    auto c = getLocalBounds().toFloat().getCentre();
    float R = 31.0f;
    float lv = juce::jlimit(0.0f, 1.0f, panel.proc.bolt.load());
    if (value() > 0.5f) lv = std::max(lv, 0.8f);
    g.setColour(Colour(0x90000000)); g.fillEllipse(c.x - R - 6 + 2, c.y - R - 6 + 4, 2 * (R + 6), 2 * (R + 6));
    juce::ColourGradient bz(Colour(0xffe8e9ea), c.x - R, c.y - R, Colour(0xff2c2e31), c.x + R, c.y + R, false);
    bz.addColour(0.5, Colour(0xff7c7f84));
    g.setGradientFill(bz); g.fillEllipse(c.x - R - 6, c.y - R - 6, 2 * (R + 6), 2 * (R + 6));
    juce::ColourGradient lens(Colour(0xff3a2a08).interpolatedWith(Colour(0xfffff1c2), lv), c.x - R * 0.2f, c.y - R * 0.3f,
                              Colour(0xff120b02).interpolatedWith(AMBER, lv), c.x + R, c.y + R, true);
    g.setGradientFill(lens); g.fillEllipse(c.x - R, c.y - R, 2 * R, 2 * R);
    /* the bolt itself, printed on the lens */
    juce::Path z;
    z.startNewSubPath(c.x + 5, c.y - 19); z.lineTo(c.x - 9, c.y + 2); z.lineTo(c.x - 1, c.y + 2);
    z.lineTo(c.x - 6, c.y + 19); z.lineTo(c.x + 9, c.y - 4); z.lineTo(c.x + 1, c.y - 4); z.closeSubPath();
    g.setColour(Colour(0xff141008).interpolatedWith(Colour(0xffffffff), lv * 0.9f).withAlpha(0.85f));
    g.fillPath(z);
    g.setColour(Colour(0x70ffffff)); g.fillEllipse(c.x - R * 0.6f, c.y - R * 0.72f, R * 0.7f, R * 0.4f);
}
void BoltButton::mouseDown(const juce::MouseEvent &e) { if (hostMenu(e)) return; begin(); setValue(1.0f); repaint(); }
void BoltButton::mouseUp(const juce::MouseEvent &) { if (menuClick) { menuClick = false; return; } setValue(0.0f); end(); repaint(); }

/* ---------------------------------------------------------------------------------- display --- */
void Display::paint(juce::Graphics &g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour(Colour(0x50ffffff)); g.fillRoundedRectangle(r.translated(0, 1.0f), 4.0f);
    g.setColour(Colour(0xff020202)); g.fillRoundedRectangle(r, 4.0f);
    auto in = r.reduced(5.0f);
    juce::ColourGradient gl(Colour(0xff031006), in.getX(), in.getY(), Colour(0xff010502), in.getRight(), in.getBottom(), false);
    g.setGradientFill(gl); g.fillRoundedRectangle(in, 2.5f);
    const int cols = 24, rows = 2;
    float pitch = std::min((in.getWidth() - 8.0f) / (float)(cols * 6 - 1), (in.getHeight() - 8.0f) / (float)(rows * 8 - 1));
    float ox = in.getX() + (in.getWidth() - pitch * (float)(cols * 6 - 1)) * 0.5f;
    float oy = in.getY() + (in.getHeight() - pitch * (float)(rows * 8 - 1)) * 0.5f;
    float dot = pitch * 0.8f;
    for (int line = 0; line < rows; line++) {
        auto text = (line == 0 ? line1 : line2).toUpperCase();
        for (int ch = 0; ch < cols; ch++) {
            char c = ch < text.length() ? (char)text[ch] : ' ';
            auto *gl7 = glyph(c);
            for (int y = 0; y < 7; y++)
                for (int x = 0; x < 5; x++) {
                    bool on = gl7 && ((gl7[y] >> (4 - x)) & 1);
                    float px = ox + pitch * (float)(ch * 6 + x), py = oy + pitch * (float)(line * 8 + y);
                    if (on) {
                        g.setColour(GREEN.withAlpha(0.16f)); g.fillEllipse(px - dot * 0.5f, py - dot * 0.5f, dot * 2.0f, dot * 2.0f);
                        g.setColour(Colour(0xff7dff98)); g.fillEllipse(px, py, dot, dot);
                    } else {
                        g.setColour(Colour(0xff06210c)); g.fillEllipse(px, py, dot, dot);
                    }
                }
        }
    }
    juce::Path refl;
    refl.startNewSubPath(in.getX(), in.getY());
    refl.lineTo(in.getX() + in.getWidth() * 0.5f, in.getY());
    refl.lineTo(in.getX() + in.getWidth() * 0.32f, in.getBottom());
    refl.lineTo(in.getX(), in.getBottom());
    refl.closeSubPath();
    g.setColour(Colour(0x0affffff)); g.fillPath(refl);
    g.setColour(Colour(0x22ffffff)); g.drawHorizontalLine((int)in.getY() + 1, in.getX() + 4, in.getRight() - 4);
}

/* ---------------------------------------------------------------------------------- JackHot --- */
void JackHot::mouseDown(const juce::MouseEvent &e) { panel.jackDown(idx, e); }
void JackHot::mouseDrag(const juce::MouseEvent &e) { panel.jackDrag(idx, e); }
void JackHot::mouseUp(const juce::MouseEvent &e) { panel.jackUp(idx, e); }
void JackHot::mouseDoubleClick(const juce::MouseEvent &) { panel.jackDouble(idx); }
void JackHot::mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w) { panel.jackWheel(idx, w.deltaY); }
void JackHot::mouseEnter(const juce::MouseEvent &) { panel.hoverJack = idx; panel.repaint(getBounds().expanded(6)); }
void JackHot::mouseExit(const juce::MouseEvent &) { if (panel.hoverJack == idx) panel.hoverJack = -1; panel.repaint(getBounds().expanded(6)); }

/* ------------------------------------------------------------------------------------ panel --- */
std::function<juce::uint32()> Panel::clock;

Panel::Panel(DpProcessor &p) : proc(p)
{
    setSize(W, H);
    for (int l = 0; l < DP_LAYERS; l++) lastHits[l] = proc.hits[l].load();
    build();
    phone = proc.remote.makeButton(juce::Colour(0xffdcdcd8), juce::Colour(0xff26272a));
    phone->setBounds(336, 1030, 104, 30);
    addAndMakeVisible(*phone);
    /* WAV / MIDI beside PHONE: pressed they render the sequence, dragged it goes into the DAW (swtd-drag/) */
    auto make = [this](swtd::drag::Take &t) { return proc.dragTake(t); };
    dragWav = std::make_unique<swtd::drag::Key>(swtd::drag::Key::WAV, "DAMPF", make);
    dragMidi = std::make_unique<swtd::drag::Key>(swtd::drag::Key::MIDI, "DAMPF", make);
    for (auto *k : { dragWav.get(), dragMidi.get() }) {
        k->body = juce::Colour(0xff34363a);
        k->text = juce::Colour(0xffdcdcd8);
        k->lit = juce::Colour(0xff58ff7a);
        k->fontFn = [](float h) { return Fonts::get().heavy(h); };
        addAndMakeVisible(*k);
    }
    dragWav->setBounds(452, 1030, 78, 30);
    dragMidi->setBounds(538, 1030, 78, 30);
    wasAwake = awake();
    shownAwake = awake() ? 1.0f : 0.0f;
    startTimerHz(30);
}
Panel::~Panel() { stopTimer(); }

void Panel::touched(int i) { lastTouched = i; touchedAt = Panel::now(); }
void Panel::message(const juce::String &m) { msg = m; messageAt = Panel::now(); }

dp_lock_t *Panel::findLock(int lyr, int st, int o)
{
    auto *d = proc.layerData(lyr);
    if (!d || st < 0 || st >= DP_STEPS) return nullptr;
    for (auto &lk : d->locks[st]) if (lk.off == o) return &lk;
    return nullptr;
}
bool Panel::writeLock(int o, float v)
{
    auto *d = proc.layerData(layer());
    int st = selStep();
    if (auto *lk = findLock(layer(), st, o)) { lk->v = v; return true; }
    for (auto &lk : d->locks[st])
        if (lk.off < 0) { lk.v = v; lk.off = (juce::int16)o; return true; }
    return false;
}

Knob *Panel::knob(Bind b, int o, Knob::Kind k, P2 c, const juce::String &label, bool monsterPart)
{
    juce::uint32 v = (juce::uint32)((int)(c.x * 7.0f + c.y * 13.0f) * 2654435761u) ^ 0xD4A3u;
    auto *kn = new Knob(*this, b, o, k, v);
    owned.emplace_back(kn); controls.push_back(kn); addAndMakeVisible(kn);
    float s = kn->diameter() + 34.0f;
    kn->setBounds(juce::Rectangle<float>(c.x - s * 0.5f, c.y - s * 0.5f, s, s).toNearestInt());
    float d = kn->diameter();
    bool bip = b != B_PITCH && dp_param_info(kn->param())->kind == PK_BIPOLAR;
    if (b == B_PITCH) bip = true;
    if (k == Knob::SMALL) {
        scales.push_back({ c, d * 0.5f + 6.0f, bip, true, 9 });
        if (label.isNotEmpty()) prints.push_back({ label, { c.x - 44, c.y + d * 0.5f + 7, 88, 16 }, 14.0f, false, juce::Justification::centredTop, true, monsterPart });
    } else {
        scales.push_back({ c, d * 0.5f + 8.0f, bip, true, k == Knob::BIG ? 21 : 11 });
        if (label.isNotEmpty())
            prints.push_back({ label, { c.x - 56, c.y - d * 0.5f - 52, 112, 34 }, 14.5f, true, juce::Justification::centredBottom, true, monsterPart });
    }
    return kn;
}

Toggle *Panel::toggle(Bind b, int o, P2 c, const juce::String &label, std::initializer_list<const char *> pos)
{
    auto *t = new Toggle(*this, b, o, (juce::uint32)(c.x * 31.0f + c.y));
    owned.emplace_back(t); controls.push_back(t); addAndMakeVisible(t);
    t->setBounds(juce::Rectangle<float>(c.x - 23, c.y - 27, 46, 54).toNearestInt());
    bool m = dp_param_monster(t->param()) != 0;
    if (label.isNotEmpty()) prints.push_back({ label, { c.x - 56, c.y - 62, 112, 30 }, 14.5f, true, juce::Justification::centredBottom, true, m });
    int n = (int)pos.size(), i = 0;
    for (auto *p : pos) {
        float y = n == 3 ? c.y - 22.0f + 22.0f * (float)i : c.y - 20.0f + 40.0f * (float)i;
        prints.push_back({ p, { c.x + 16, y - 8, 52, 16 }, 12.5f, false, juce::Justification::centredLeft, true, m });
        i++;
    }
    return t;
}

HwButton *Panel::button(P2 c, float d, P2 ledOff, bool hasLed, Colour led)
{
    auto *b = new HwButton(*this, d, ledOff, hasLed, (juce::uint32)(c.x * 131.0f + c.y * 17.0f), led);
    owned.emplace_back(b); buttons.push_back(b); addAndMakeVisible(b);
    float minX = std::min(0.0f, ledOff.x), minY = std::min(0.0f, ledOff.y);
    float maxX = std::max(0.0f, ledOff.x), maxY = std::max(0.0f, ledOff.y);
    float w = d + 20.0f + (hasLed ? maxX - minX : 0.0f), h = d + 20.0f + (hasLed ? maxY - minY : 0.0f);
    if (!hasLed) minX = minY = 0;
    b->setBounds(juce::Rectangle<float>(c.x - d * 0.5f - 10.0f + minX, c.y - d * 0.5f - 10.0f + minY, w, h).toNearestInt());
    return b;
}

DataKnob *Panel::dataKnob(P2 c, const juce::String &label)
{
    auto *k = new DataKnob(*this, (juce::uint32)(c.x * 977.0f + c.y));
    owned.emplace_back(k); dataKnobs.push_back(k); addAndMakeVisible(k);
    k->setBounds(juce::Rectangle<float>(c.x - 39, c.y - 39, 78, 78).toNearestInt());
    scales.push_back({ c, 28.0f, false, true, 9 });
    prints.push_back({ label, { c.x - 44, c.y + 29, 88, 16 }, 14.0f, false, juce::Justification::centredTop, true, true });
    return k;
}

void Panel::box(const juce::String &name, juce::Rectangle<float> a, bool m, bool dark)
{
    auto f = Fonts::get().heavy(15.0f);
    float tw = juce::GlyphArrangement::getStringWidth(f, name) + 16.0f;
    boxes.push_back({ name, a, { a.getX() + 8.0f, a.getY() - 9.0f, tw, 18.0f }, m, dark });
    if (m && dark) dormant.push_back(a);
}

void Panel::build()
{
    using K = Knob::Kind;
    auto print = [&](const juce::String &t, juce::Rectangle<float> r, float h, bool bold, bool m = false, juce::Justification j = juce::Justification::centred) {
        prints.push_back({ t, r, h, bold, j, true, m });
    };
    /* ------------------------------------------------------------------- the classic: the voice --- */
    box("VCO", { 95, 64, 330, 446 }, false, false);
    box("MIXER", { 425, 64, 220, 446 }, false, false);
    box("FILTER", { 645, 64, 330, 446 }, false, false);
    box("VCA", { 975, 64, 230, 446 }, false, false);
    knob(B_LAYER, L_VCO_DECAY, K::MAIN, { cx(0), RA }, "VCO\nDECAY");
    knob(B_LAYER, L_VCO1_EG, K::MAIN, { cx(1), RA }, "VCO 1\nEG AMOUNT");
    knob(B_LAYER, L_VCO1_FREQ, K::MAIN, { cx(2), RA }, "VCO 1\nFREQUENCY");
    knob(B_LAYER, L_VCO1_LEVEL, K::MAIN, { cx(3), RA }, "VCO 1\nLEVEL");
    knob(B_LAYER, L_NOISE_LEVEL, K::MAIN, { cx(4), RA }, "NOISE / EXT\nLEVEL");
    knob(B_LAYER, L_CUTOFF, K::MAIN, { cx(5), RA }, "CUTOFF");
    knob(B_LAYER, L_RES, K::MAIN, { cx(6), RA }, "RESONANCE");
    knob(B_LAYER, L_NOISE_VCF, K::MAIN, { cx(7), RA }, "NOISE / VCF\nMOD");
    knob(B_LAYER, L_VCA_DECAY, K::MAIN, { cx(8), RA }, "VCA\nDECAY");
    knob(B_GLOBAL, P_VOLUME, K::MAIN, { cx(9), RA }, "VOLUME");
    knob(B_LAYER, L_FM, K::MAIN, { cx(0), RB }, "1-2 FM\nAMOUNT");
    knob(B_LAYER, L_VCO2_EG, K::MAIN, { cx(1), RB }, "VCO 2\nEG AMOUNT");
    knob(B_LAYER, L_VCO2_FREQ, K::MAIN, { cx(2), RB }, "VCO 2\nFREQUENCY");
    knob(B_LAYER, L_VCO2_LEVEL, K::MAIN, { cx(3), RB }, "VCO 2\nLEVEL");
    knob(B_LAYER, L_VCF_EG, K::MAIN, { cx(5), RB }, "VCF EG\nAMOUNT");
    knob(B_LAYER, L_VCF_DECAY, K::MAIN, { cx(6), RB }, "VCF\nDECAY");
    toggle(B_LAYER, L_SEQ_PITCH, { cx(0), RC }, "SEQ PITCH\nMOD", { "1&2", "OFF", "2" });
    toggle(B_LAYER, L_VCO1_WAVE, { cx(1), RC }, "VCO 1\nWAVE", { "TRI", "SQR" });
    toggle(B_LAYER, L_VCO2_WAVE, { cx(2), RC }, "VCO 2\nWAVE", { "TRI", "SQR" });
    toggle(B_LAYER, L_SYNC, { cx(3), RC }, "HARD\nSYNC", { "ON", "OFF" });
    toggle(B_GLOBAL, P_EXT, { cx(4), RB + 8.0f }, "NOISE / EXT", { "NOISE", "EXT" });
    toggle(B_LAYER, L_VCF_MODE, { cx(5), RC }, "VCF\nMODE", { "LP", "HP" });
    toggle(B_LAYER, L_VCA_ATTACK, { cx(8), RB + 8.0f }, "VCA EG\nATTACK", { "FAST", "SLOW" });
    print("THE SEQUENCER'S PITCH", { cx(0) - 50, RC + 36, 160, 14 }, 11.0f, false);

    /* ------------------------------------------------------------------- the classic: the clock --- */
    box("CLOCK", { 95, 545, 240, 445 }, false, false);
    knob(B_GLOBAL, P_TEMPO, K::BIG, { 215, 655 }, "TEMPO");
    const char *bn[3] = { "TRIGGER", "RUN / STOP", "ADVANCE" };
    for (int i = 0; i < 3; i++) {
        P2 c(145.0f + 70.0f * (float)i, 800.0f);
        auto *b = button(c, 30.0f, { 0.0f, -28.0f }, i == 1, RED);
        print(bn[i], { c.x - 36, c.y + 22, 72, 16 }, 13.0f, true);
        if (i == 0) {
            b->onPress = [this](const juce::MouseEvent &) { proc.triggerRequest.store(1); };
        } else if (i == 1) {
            b->onPress = [this](const juce::MouseEvent &) {
                bool on = proc.running.load() != 0;
                proc.runRequest.store(on ? 0 : 1);
                message(on ? "STOP" : "RUN");
            };
            b->ledLevel = [this] { int r = proc.running.load(); return r == 0 ? 0.0f : r == 2 ? 1.0f : ((Panel::now() / 250) % 2 ? 1.0f : 0.35f); };
        } else {
            b->onPress = [this](const juce::MouseEvent &) { proc.advanceRequest.store(1); };
        }
    }
    knob(B_GLOBAL, P_SEQ_MODE, K::SMALL, { 160, 905 }, "SYNC");
    knob(B_GLOBAL, P_CLOCK_DIV, K::SMALL, { 270, 905 }, "STEP");

    /* ------------------------------------------------------------------- the classic: the steps --- */
    box("SEQUENCER", { 345, 545, 860, 445 }, false, false);
    print("PITCH", { 356, Y_PITCH - 58, 80, 16 }, 13.0f, true, false, juce::Justification::centredLeft);
    print("VELOCITY", { 356, Y_VEL - 58, 100, 16 }, 13.0f, true, false, juce::Justification::centredLeft);
    for (int i = 0; i < 8; i++) {
        knob(B_PITCH, i, K::MAIN, { sx((float)i), Y_PITCH }, "");
        knob(B_VEL, i, K::MAIN, { sx((float)i), Y_VEL }, "");
        auto *led = button({ sx((float)i), Y_LED }, 0.0f, { 0.0f, 0.0f }, true, RED);
        led->ledLevel = [this, i] {
            int st = proc.step[layer()].load();
            int shown = page() * 8 + i;
            float on = st == shown && proc.running.load() ? 1.0f : st == shown ? 0.55f : 0.0f;
            if (Panel::now() - flashAt[layer()] < 70 && st == shown) on = 1.0f;
            return on;
        };
        led->setInterceptsMouseClicks(false, false);
        print(juce::String(i + 1), { sx((float)i) - 30, Y_LED - 8, 22, 16 }, 13.0f, true);
        /* the monster's: the step's own button (select; with LOCK its knobs are locked to it) */
        auto *sel = button({ sx((float)i), Y_SEL }, 24.0f, { -24.0f, 0.0f }, true, GREEN);
        sel->onPress = [this, i](const juce::MouseEvent &e) {
            int st = page() * 8 + i;
            auto *d = proc.layerData(layer());
            if (e.mods.isPopupMenu()) {
                juce::PopupMenu m;
                m.addItem(1, "Clear this step's locks");
                m.addItem(2, "Clear this step's chance, ratchets, timing");
                m.addItem(3, "Clear every lock of this layer");
                m.showMenuAsync(juce::PopupMenu::Options(), [this, d, st](int r) {
                    if (r == 1) for (auto &lk : d->locks[st]) lk.off = -1;
                    if (r == 2) { d->prob[st] = 100; d->ratchet[st] = 1; d->micro[st] = 0; }
                    if (r == 3) for (auto &s : d->locks) for (auto &lk : s) lk.off = -1;
                    if (r > 0) message(r == 3 ? "LOCKS CLEARED" : "STEP " + juce::String(st + 1) + " CLEARED");
                });
                return;
            }
            if (!awake()) { message("WAKE THE MONSTER FIRST"); return; }
            if (e.mods.isShiftDown()) { for (auto &lk : d->locks[st]) lk.off = -1; message("STEP " + juce::String(st + 1) + ": NO LOCKS"); }
            proc.selStep.store(st);
            message("STEP " + juce::String(st + 1));
        };
        sel->ledLevel = [this, i] {
            if (!awake()) return 0.0f;
            int st = page() * 8 + i;
            auto *d = proc.layerData(layer());
            bool extra = d->prob[st] < 100 || d->ratchet[st] > 1 || d->micro[st] != 0;
            for (auto &lk : d->locks[st]) if (lk.off >= 0) extra = true;
            if (selStep() == st) return 1.0f;
            return extra ? 0.3f : 0.0f;
        };
    }
    print("STEP", { 352, Y_SEL - 8, 44, 16 }, 10.5f, true, true, juce::Justification::centredLeft);
    print("PAGE", { 352, Y_PAGE - 8, 44, 16 }, 10.5f, true, true, juce::Justification::centredLeft);
    const char *pn[4] = { "1 - 8", "9 - 16", "17 - 24", "25 - 32" };
    for (int k = 0; k < 4; k++) {
        P2 c(sx(0.5f + 2.0f * (float)k), Y_PAGE);
        auto *b = button(c, 24.0f, { -24.0f, 0.0f }, true, GREEN);
        print(pn[k], { c.x + 16, c.y - 8, 60, 16 }, 13.0f, true, true, juce::Justification::centredLeft);
        b->onPress = [this, k](const juce::MouseEvent &) {
            if (!awake()) { message("WAKE THE MONSTER FIRST"); return; }
            proc.page.store(k);
            proc.selStep.store(k * 8 + selStep() % 8);
            message("STEPS " + juce::String(k * 8 + 1) + " - " + juce::String(k * 8 + 8));
        };
        b->ledLevel = [this, k] {
            if (!awake()) return 0.0f;
            int st = proc.step[layer()].load(), len = proc.length[layer()].load();
            if (k * 8 >= len) return page() == k ? 0.5f : 0.0f;
            if (page() == k) return 1.0f;
            return st >= k * 8 && st < k * 8 + 8 && proc.running.load() ? 0.35f : 0.0f;
        };
    }
    dormant.push_back({ 352, Y_SEL - 22, 846, Y_PAGE - Y_SEL + 46 });

    /* ------------------------------------------------------------------------- the patchbay --- */
    box("PATCHBAY", { 1272, 62, 332, 728 }, false, false);
    for (int i = 0; i < DP_NDST + DP_NSRC; i++) {
        int col = i / 8, row = i % 8;
        bool out = i >= DP_NDST;
        int id = out ? i - DP_NDST : i;
        bool m = out ? id >= DP_SRC_CLASSIC : id >= DP_DST_CLASSIC;
        jacks.push_back({ { jx(col), jy(row) }, out, id, m });
        auto *h = new JackHot(*this, i);
        owned.emplace_back(h); addAndMakeVisible(h);
        h->setBounds(juce::Rectangle<float>(jx(col) - 20, jy(row) - 20, 40, 40).toNearestInt());
        if (m) dormant.push_back({ jx(col) - 30, jy(row) - 22, 60, 64 });
    }
    print("IN", { 1290, 74, 140, 14 }, 12.0f, true);
    print("OUT", { 1450, 74, 140, 14 }, 12.0f, true);

    /* --------------------------------------------------------------------------- the monster --- */
    box("MONSTER", { 1622, 40, 368, 270 }, true, false);
    frank = new FrankButton(*this);
    owned.emplace_back(frank); controls.push_back(frank); addAndMakeVisible(frank);
    frank->setBounds(juce::Rectangle<float>(1715 - 64, 132 - 64, 128, 128).toNearestInt());
    print("FRANKENSTEIN", { 1640, 196, 150, 20 }, 16.5f, true, true);
    boltBtn = new BoltButton(*this);
    owned.emplace_back(boltBtn); controls.push_back(boltBtn); addAndMakeVisible(boltBtn);
    boltBtn->setBounds(juce::Rectangle<float>(1895 - 42, 132 - 42, 84, 84).toNearestInt());
    print("BOLT", { 1850, 196, 90, 20 }, 16.5f, true, true);
    dormant.push_back({ 1846, 86, 98, 132 });
    addAndMakeVisible(display);
    display.setBounds(juce::Rectangle<float>(1640, 228, 332, 70).toNearestInt());
    display.onClick = [this](const juce::MouseEvent &) {
        juce::PopupMenu m, fac, mon;
        for (int i = 0; i < DP_NPRESETS; i++) (DP_PRESETS[i].monster ? mon : fac).addItem(1 + i, DP_PRESETS[i].name, true, proc.getCurrentProgram() == i);
        m.addSubMenu("Classic", fac);
        m.addSubMenu("Monster", mon);
        if (!proc.userPresets.empty()) {
            juce::PopupMenu us;
            for (size_t i = 0; i < proc.userPresets.size(); i++)
                us.addItem(1 + DP_NPRESETS + (int)i, proc.userPresets[i].name, true, proc.getCurrentProgram() == DP_NPRESETS + (int)i);
            m.addSubMenu("Yours", us);
        }
        m.addSeparator();
        m.addItem(1000, "Save as ...");
        m.addSeparator();                              /* (the drum update's settings, kept with the project) */
        m.addItem(1001, "DAW mode (the sequencer stays quiet, the DAW plays the notes)", true, proc.dawMode.load());
        m.addItem(1002, "Outs SPLIT (a layer with its own output leaves the main mix)", true, proc.splitOuts.load());
        m.addItem(1003, "MIDI: General MIDI map (snare 38 plays layer 2)", true, proc.gmMap.load());
        m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&display), [this](int r) {
            if (r == 1001) { proc.dawMode = !proc.dawMode.load(); message(proc.dawMode.load() ? "DAW MODE" : "DAWLESS"); return; }
            if (r == 1002) { proc.splitOuts = !proc.splitOuts.load(); message(proc.splitOuts.load() ? "OUTS SPLIT" : "OUTS MIX"); return; }
            if (r == 1003) { proc.gmMap = !proc.gmMap.load(); message(proc.gmMap.load() ? "MIDI MAP GM" : "MIDI MAP OLD"); return; }
            if (r > 0 && r < 1000) { proc.setCurrentProgram(r - 1); message("PRESET " + proc.getProgramName(r - 1)); }
            if (r == 1000) {
                auto *w = new juce::AlertWindow("Save preset", "A name for it (16 letters):", juce::MessageBoxIconType::NoIcon);
                w->addTextEditor("name", proc.getProgramName(proc.getCurrentProgram()));
                w->addButton("Save", 1, juce::KeyPress(juce::KeyPress::returnKey));
                w->addButton("Cancel", 0, juce::KeyPress(juce::KeyPress::escapeKey));
                w->enterModalState(true, juce::ModalCallbackFunction::create([this, w](int res) {
                    if (res == 1) {
                        int p = proc.savePreset(w->getTextEditorContents("name"));
                        message(p >= 0 ? "SAVED " + proc.getProgramName(p) : "COULD NOT SAVE");
                    }
                }), true);
            }
        });
    };

    box("LAYERS", { 1622, 322, 368, 156 }, true, true);
    static const char *const ln[4] = { "I", "II", "III", "IV" };
    for (int l = 0; l < DP_LAYERS; l++) {
        P2 c(kx((float)l), 360.0f);
        auto *b = button(c, 26.0f, { -24.0f, 0.0f }, true, GREEN);
        print(ln[l], { c.x + 14, c.y - 9, 26, 18 }, 15.0f, true, true, juce::Justification::centredLeft);
        b->onPress = [this, l](const juce::MouseEvent &) {
            if (!awake()) { message("WAKE THE MONSTER FIRST"); return; }
            proc.setValue(P_LAYER_SEL, (float)l);
            message("LAYER " + juce::String(ln[l]));
        };
        b->ledLevel = [this, l] {
            if (!awake()) return 0.0f;
            float hit = Panel::now() - flashAt[l] < 80 ? 0.6f : 0.0f;
            return layer() == l ? 1.0f : std::max(hit, 0.12f);
        };
    }
    knob(B_LAYER, L_LEVEL, K::SMALL, { kx(0), 428 }, "LEVEL", true);
    knob(B_LAYER, L_PAN, K::SMALL, { kx(1), 428 }, "PAN", true);
    knob(B_LAYER, L_LENGTH, K::SMALL, { kx(2), 428 }, "LENGTH", true);
    knob(B_LAYER, L_QUANT, K::SMALL, { kx(3), 428 }, "SCALE", true);

    box("VOICE +", { 1622, 490, 368, 98 }, true, true);
    knob(B_LAYER, L_FOLD, K::SMALL, { kx(0), 530 }, "FOLD", true);
    toggle(B_LAYER, L_TZFM, { kx(1) - 10, 536 }, "", { "TZ", "EXP" });
    print("FM", { kx(1) - 40, 497, 60, 14 }, 12.5f, true, true);
    knob(B_LAYER, L_FMORPH, K::SMALL, { kx(2), 530 }, "LP-BP-HP", true);
    knob(B_LAYER, L_DRIVE, K::SMALL, { kx(3), 530 }, "DRIVE", true);

    box("BODY", { 1622, 600, 368, 98 }, true, true);
    knob(B_LAYER, L_BODY_TYPE, K::SMALL, { kx(0), 640 }, "TYPE", true);
    knob(B_LAYER, L_BODY_MIX, K::SMALL, { kx(1), 640 }, "MIX", true);
    knob(B_LAYER, L_BODY_TUNE, K::SMALL, { kx(2), 640 }, "TUNE", true);
    knob(B_LAYER, L_BODY_DECAY, K::SMALL, { kx(3), 640 }, "DECAY", true);

    box("ENVELOPES", { 1622, 710, 368, 98 }, true, true);
    knob(B_LAYER, L_EG3_ATTACK, K::SMALL, { kx(0), 750 }, "EG 3 ATK", true);
    knob(B_LAYER, L_EG3_DECAY, K::SMALL, { kx(1), 750 }, "EG 3 DEC", true);
    knob(B_LAYER, L_CURVE, K::SMALL, { kx(2), 750 }, "CURVE", true);
    knob(B_LAYER, L_LOOP, K::SMALL, { kx(3), 750 }, "LOOP", true);

    box("STEP", { 1622, 820, 368, 98 }, true, true);
    {
        auto *pr = dataKnob({ kx(0), 860 }, "CHANCE");
        pr->get = [this] { return (float)proc.layerData(layer())->prob[selStep()] / 100.0f; };
        pr->set = [this](float v) { proc.layerData(layer())->prob[selStep()] = (juce::uint8)std::lround(v * 100.0f); message("STEP " + juce::String(selStep() + 1) + " CHANCE " + juce::String((int)std::lround(v * 100.0f)) + "%"); };
        pr->def = [] { return 1.0f; };
        pr->menu = [this](int r) { auto *d = proc.layerData(layer()); int v = r == 1 ? d->prob[selStep()] : 100; for (auto &p : d->prob) p = (juce::uint8)v; message("EVERY STEP " + juce::String(v) + "%"); };
        auto *ra = dataKnob({ kx(1), 860 }, "RATCHET");
        ra->get = [this] { return (float)(proc.layerData(layer())->ratchet[selStep()] - 1) / 3.0f; };
        ra->set = [this](float v) { int r = 1 + (int)std::lround(v * 3.0f); proc.layerData(layer())->ratchet[selStep()] = (juce::uint8)r; message("STEP " + juce::String(selStep() + 1) + " RATCHET x" + juce::String(r)); };
        ra->def = [] { return 0.0f; };
        ra->menu = [this](int r) { auto *d = proc.layerData(layer()); int v = r == 1 ? d->ratchet[selStep()] : 1; for (auto &p : d->ratchet) p = (juce::uint8)v; message("EVERY STEP x" + juce::String(v)); };
        auto *mi = dataKnob({ kx(2), 860 }, "TIMING");
        mi->get = [this] { return ((float)proc.layerData(layer())->micro[selStep()] + 50.0f) / 100.0f; };
        mi->set = [this](float v) { int m = juce::jlimit(-50, 50, (int)std::lround(v * 100.0f - 50.0f)); proc.layerData(layer())->micro[selStep()] = (juce::int8)m; message("STEP " + juce::String(selStep() + 1) + " TIMING " + (m > 0 ? "+" : "") + juce::String(m) + "%"); };
        mi->def = [] { return 0.5f; };
        mi->menu = [this](int r) { auto *d = proc.layerData(layer()); int v = r == 1 ? d->micro[selStep()] : 0; for (auto &p : d->micro) p = (juce::int8)v; message("EVERY STEP " + juce::String(v) + "%"); };
        auto *lk = button({ kx(3), 856 }, 26.0f, { 0.0f, -24.0f }, true, GREEN);
        print("LOCK", { kx(3) - 40, 879, 80, 16 }, 14.0f, false, true, juce::Justification::centredTop);
        lk->onPress = [this](const juce::MouseEvent &) {
            if (!awake()) { message("WAKE THE MONSTER FIRST"); return; }
            proc.lockMode.store(proc.lockMode.load() ? 0 : 1);
            message(proc.lockMode.load() ? "LOCK: KNOBS TO STEP " + juce::String(selStep() + 1) : "LOCK OFF");
        };
        lk->ledLevel = [this] { return lockMode() ? ((Panel::now() / 400) % 2 ? 1.0f : 0.6f) : 0.0f; };
    }

    box("PERFORM", { 1272, 812, 332, 318 }, true, true);
    {
        auto *f = new HFader(*this, P_MORPH, 0x5151u);
        owned.emplace_back(f); controls.push_back(f); addAndMakeVisible(f);
        f->setBounds(juce::Rectangle<float>(1313 - 22, 880 - 24, HFader::TRAVEL + 44, 48).toNearestInt());
        print("A", { 1283, 872, 20, 18 }, 15.0f, true, true);
        print("B", { 1583, 872, 20, 18 }, 15.0f, true, true);
        print("MORPH", { 1388, 838, 100, 18 }, 15.0f, true, true);
        auto *sb = button({ 1320, 990 }, 26.0f, { 0.0f, -24.0f }, false);
        /* (UNDO, REDO: under the name's line) */
        for (int k = 0; k < 2; k++) {
            auto *u = button({ 491.0f + 86.0f * (float)k, 1100.0f }, 26.0f, { 0.0f, -22.0f }, false);
            print(k == 0 ? "UNDO" : "REDO", { 451.0f + 86.0f * (float)k, 1122.0f, 80, 16 }, 13.0f, true, false, juce::Justification::centredTop);
            u->onPress = [this, k](const juce::MouseEvent &) {
                const auto what = k == 0 ? proc.history.undoLabel() : proc.history.redoLabel();
                const bool any = k == 0 ? proc.history.undo() : proc.history.redo();
                message(any ? (k == 0 ? "UNDO: " : "REDO: ") + what : juce::String(k == 0 ? "NOTHING TO UNDO" : "NOTHING TO REDO"));
            };
        }
        print("STORE B", { 1280, 1013, 80, 16 }, 13.0f, false, true, juce::Justification::centredTop);
        sb->onPress = [this](const juce::MouseEvent &) {
            if (!awake()) { message("WAKE THE MONSTER FIRST"); return; }
            proc.storeBRequest.store(2 + layer()); message("B = THESE STEPS (LAYER " + juce::String(layer() + 1) + ")");
        };
        knob(B_GLOBAL, P_MUTATE, K::SMALL, { 1408, 990 }, "MUTATE", true);
        auto *clr = button({ 1490, 990 }, 26.0f, { 0.0f, -24.0f }, false);
        print("CLEAR", { 1450, 1013, 80, 16 }, 13.0f, false, true, juce::Justification::centredTop);
        clr->onPress = [this](const juce::MouseEvent &) { proc.mutateClearRequest.store(2 + layer()); message("PITCHES BACK ON THE KNOBS"); };
        knob(B_GLOBAL, P_AGE, K::SMALL, { 1568, 990 }, "AGE", true);
        auto *mo = new LedSwitch(*this, B_GLOBAL, P_MIDI_OUT, GREEN);
        owned.emplace_back(mo); controls.push_back(mo); addAndMakeVisible(mo);
        mo->setBounds(juce::Rectangle<float>(1320 - 12, 1085 - 12, 24, 24).toNearestInt());
        print("MIDI OUT", { 1336, 1077, 90, 16 }, 13.0f, false, true, juce::Justification::centredLeft);
    }
}

/* ------------------------------------------------------------------------------- the display --- */
void Panel::updateDisplay()
{
    auto now = Panel::now();
    int prog = proc.getCurrentProgram();
    static const char *roman[4] = { "I", "II", "III", "IV" };
    juce::String right = awake() ? juce::String("LAYER ") + roman[layer()] : juce::String("ZZZ");
    juce::String name = proc.getProgramName(prog).substring(0, 23 - right.length());
    juce::String l1 = name.paddedRight(' ', 24 - right.length()) + right;
    juce::String l2;
    if (msg.isNotEmpty() && now - messageAt < 1800) l2 = msg;
    else if (lastTouched >= 0 && now - touchedAt < 2200) {
        juce::String n = dpParamName(lastTouched), v;
        int lo = dp_param_offset(lastTouched);
        bool lk = lockMode() && dp_param_layer(lastTouched) >= 0 && lo < DP_NVOICE && findLock(layer(), selStep(), lo);
        if (lk) { v = dpValueText(lastTouched, findLock(layer(), selStep(), lo)->v); n = "S" + juce::String(selStep() + 1) + " " + n.fromFirstOccurrenceOf(" ", false, false); }
        else v = dpValueText(lastTouched, proc.value(lastTouched));
        if (n.startsWith("L") && n.length() > 3 && n[2] == ' ' && !awake()) n = n.substring(3);
        l2 = n.substring(0, 23 - v.length()).paddedRight(' ', 24 - v.length()) + v;
    } else {
        int r = proc.running.load();
        int sm = (int)std::lround(proc.value(P_SEQ_MODE));
        juce::String s = juce::String(sm == SM_DAW ? "DAW " : sm == SM_FREE ? "FREE " : "TRIG ") + juce::String((int)std::lround(proc.bpm.load())) + (r ? "\x02" : " ");
        int st = proc.step[layer()].load();
        juce::String stp = "STEP " + juce::String(st < 0 ? 0 : st + 1).paddedLeft('0', 2) + "/" + juce::String(proc.length[layer()].load());
        l2 = stp.paddedRight(' ', 24 - s.length()) + s;
    }
    l1 = l1.substring(0, 24); l2 = l2.substring(0, 24);
    if (l1 != display.line1 || l2 != display.line2) { display.line1 = l1; display.line2 = l2; display.repaint(); }
}

void Panel::timerCallback()
{
    if (int p = watch.poll(proc); p >= 0 && p < DP_NPARAM) touched(p);
    auto now = Panel::now();
    for (int l = 0; l < DP_LAYERS; l++) {
        auto h = proc.hits[l].load();
        if (h != lastHits[l]) { lastHits[l] = h; flashAt[l] = now; }
    }
    for (auto *c : controls) if (c->changed()) c->repaint();
    for (auto *k : dataKnobs) {
        float v = k->get ? k->get() : 0.0f;
        if (v != k->drawn) { k->drawn = v; k->repaint(); }
    }
    for (auto *b : buttons) {
        float v = b->ledLevel ? b->ledLevel() : 0.0f;
        if (std::abs(v - b->shown) > 0.01f) { b->shown = v; b->repaint(); }
    }
    /* the monster: waking (its parts light up, lightning runs along the seam), the glass's shimmer, the bolt */
    bool aw = awake();
    if (aw && !wasAwake) wokeAt = now;
    if (aw != wasAwake) { proc.lockMode.store(0); }
    wasAwake = aw;
    float target = aw ? 1.0f : 0.0f;
    if (std::abs(shownAwake - target) > 0.002f) {
        shownAwake += (target - shownAwake) * 0.12f;
        if (std::abs(shownAwake - target) < 0.01f) shownAwake = target;
        for (auto &r : dormant) repaint(r.expanded(2).toNearestInt());
    }
    if (now - wokeAt < 1600) repaint(juce::Rectangle<float>(SEAM - 70, 0, 140, (float)H).toNearestInt()), repaint(frank->getBounds().expanded(40));
    frank->phase += 1.0f / 30.0f;
    frank->repaint();
    float b = proc.bolt.load();
    if (proc.value(P_BOLT) > 0.5f) b = std::max(b, 0.8f);
    if (b > 0.01f || shownBolt > 0.01f) {
        repaint(juce::Rectangle<float>(SEAM - 70, 0, 140, (float)H).toNearestInt());
        repaint(boltBtn->getBounds().expanded(60));
        boltBtn->repaint();
    }
    shownBolt = b;
    {
        /* the cables: repainted when the layer changes, and when a preset (or the DAW) brings other ones */
        juce::uint32 h = 2166136261u;
        if (auto *d = proc.layerData(juce::jmax(0, layer())))
            for (auto &c : d->cables) for (juce::uint32 v : { (juce::uint32)c.used, (juce::uint32)c.src, (juce::uint32)c.dst, (juce::uint32)c.colour })
                h = (h ^ v) * 16777619u;
        if (layer() != shownLayer || h != shownCables) { shownLayer = layer(); shownCables = h; repaint(cableBounds().toNearestInt()); }
    }
    /* the cable in the hand swings on its spring; new cables swing a little */
    if (dragging) {
        auto before = cableBounds();
        handV = handV * 0.6f + (mouse - hand) * 0.32f;
        hand += handV;
        repaint(before.getUnion(cableBounds()).toNearestInt());
    }
    for (auto it = wobbleAt.begin(); it != wobbleAt.end();) {
        if (now - it->second > 1200) { it = wobbleAt.erase(it); repaint(cableBounds().toNearestInt()); }
        else { repaint(cableBounds().toNearestInt()); ++it; }
    }
    updateDisplay();
}

/* ------------------------------------------------------------------------ the static picture --- */
void Panel::paintBackground(juce::Graphics &g)
{
    using namespace dp_art;
    auto &F = Fonts::get();
    g.fillAll(Colour(0xff09090a));
    /* the classic's face: black powder coat; fingerprints where the hands go (the steps, TEMPO, the buttons) */
    {
        std::vector<dp_art::Print> pr = { { { 140, 640 }, 10.0f, 0.5f, 21 }, { { 520, 890 }, 9.0f, -0.4f, 22 }, { { 880, 700 }, 9.5f, 1.0f, 23 },
                                          { { 70, 800 }, 9.0f, 0.3f, 24 }, { { 1050, 260 }, 8.5f, -0.9f, 25 }, { { 300, 330 }, 8.0f, 1.3f, 26 } };
        auto face = powderCoat((int)(DF_X1 - DF_X0), H, ART, Colour(0xff1a1a1c), 0xDA11u, DF_X0, 0.0f, pr);
        g.setOpacity(1.0f); g.drawImage(face, { DF_X0, 0, DF_X1 - DF_X0, (float)H }, juce::RectanglePlacement::stretchToFit);
        g.setColour(Colour(0x40ffffff)); g.drawVerticalLine((int)DF_X1 - 1, 0, (float)H);
        scratches(g, { DF_X0, 0, DF_X1 - DF_X0, (float)H }, 0x5C5Du, Colour(0x30ffffff), Colour(0x40000000));
    }
    /* the seam: a dark gap, the monster's plate a little lower */
    {
        juce::ColourGradient sg(Colour(0xff000000), SEAM - 4, 0, Colour(0xff121212), SEAM + 4, 0, false);
        g.setGradientFill(sg); g.fillRect(DF_X1, 0.0f, ED_X0 - DF_X1, (float)H);
    }
    /* the monster's face: ground gunmetal; polished by the FRANKENSTEIN and BOLT buttons and the patchbay */
    {
        auto loc = [](float x, float y) { return P2(x - ED_X0, y - ED_DY); };
        std::vector<juce::Rectangle<float>> wear = { { loc(1650, 70).x, loc(1650, 70).y, 140, 130 }, { loc(1850, 90).x, loc(1850, 90).y, 90, 90 },
                                                     { loc(1290, 100).x, loc(1290, 100).y, 300, 660 } };
        std::vector<dp_art::Print> pr = { { loc(1760, 210), 10.0f, 0.4f, 31 }, { loc(1915, 205), 9.0f, -0.6f, 32 }, { loc(1330, 1010), 9.0f, 0.9f, 33 },
                                          { loc(1520, 470), 8.5f, -0.2f, 34 }, { loc(1700, 870), 9.0f, 1.2f, 35 } };
        auto face = groundMetal((int)(ED_X1 - ED_X0), H, ART, Colour(0xff4c5056), 0xED6Eu, ED_X0, ED_DY, wear, pr);
        g.setOpacity(1.0f); g.drawImage(face, { ED_X0, ED_DY, ED_X1 - ED_X0, (float)H }, juce::RectanglePlacement::stretchToFit);
        g.setColour(Colour(0x70ffffff)); g.drawVerticalLine((int)ED_X0, ED_DY, (float)H);
        g.setColour(Colour(0x60ffffff)); g.drawHorizontalLine((int)ED_DY, ED_X0, ED_X1);
        scratches(g, { ED_X0, ED_DY, ED_X1 - ED_X0, (float)H }, 0x3A3Bu, Colour(0x40ffffff), Colour(0x30000000));
        /* its shadow on the classic's edge (it is screwed on top) */
        juce::ColourGradient sh(Colour(0x90000000), ED_X0, 0, Colour(0x00000000), ED_X0 - 14, 0, false);
        g.setGradientFill(sh); g.fillRect(ED_X0 - 14, 0.0f, 14.0f, (float)H);
    }
    /* the staples sewing the two together */
    {
        juce::Random r(0x5EA3);
        for (float y = 44.0f; y < (float)H - 30.0f; y += 72.0f + r.nextFloat() * 10.0f) {
            float j = (r.nextFloat() - 0.5f) * 10.0f;
            staple(g, { SEAM - 16.0f + r.nextFloat() * 3.0f, y + j }, { SEAM + 15.0f + r.nextFloat() * 3.0f, y + j + (r.nextFloat() - 0.5f) * 12.0f },
                   (juce::uint32)(y * 7.0f));
        }
    }
    juce::Random rnd(0xDA4F);
    auto ink = [&](bool m, float a) { return (m ? MINT : INK).withAlpha(juce::jlimit(0.0f, 1.0f, a)); };
    /* the boxes: a thin frame, broken where its name is */
    for (auto &b : boxes) {
        auto a = b.area;
        g.setColour(ink(b.monster, 0.55f));
        float tx0 = b.tab.getX() - 3, tx1 = b.tab.getRight() + 3, rr = 6.0f;
        juce::Path p;
        p.startNewSubPath(tx1, a.getY());
        p.lineTo(a.getRight() - rr, a.getY()); p.quadraticTo(a.getRight(), a.getY(), a.getRight(), a.getY() + rr);
        p.lineTo(a.getRight(), a.getBottom() - rr); p.quadraticTo(a.getRight(), a.getBottom(), a.getRight() - rr, a.getBottom());
        p.lineTo(a.getX() + rr, a.getBottom()); p.quadraticTo(a.getX(), a.getBottom(), a.getX(), a.getBottom() - rr);
        p.lineTo(a.getX(), a.getY() + rr); p.quadraticTo(a.getX(), a.getY(), a.getX() + rr, a.getY());
        p.lineTo(tx0, a.getY());
        g.strokePath(p, juce::PathStrokeType(1.3f));
        g.setFont(F.heavy(15.0f)); g.setColour(ink(b.monster, 0.95f));
        g.drawText(b.name, b.tab, juce::Justification::centred);
    }
    /* the scales: ticks round each knob, the ends and the middle longer */
    for (auto &s : scales) {
        int n = s.count;
        for (int i = 0; i < n; i++) {
            float a = -0.75f * PI + 1.5f * PI * (float)i / (float)(n - 1);
            bool major = i == 0 || i == n - 1 || i == (n - 1) / 2 || (n == 21 && i % 5 == 0);
            float r0 = s.r - (major ? 5.0f : 3.0f), r1 = s.r;
            g.setColour(INK.withAlpha(major ? 0.9f : 0.55f));
            g.drawLine(s.c.x + std::sin(a) * r0, s.c.y - std::cos(a) * r0, s.c.x + std::sin(a) * r1, s.c.y - std::cos(a) * r1, major ? 1.5f : 1.0f);
        }
        if (n >= 11) {
            g.setFont(F.label(12.5f)); g.setColour(INK.withAlpha(0.85f));
            const char *lo = s.bipolar ? "-" : "0", *hi = s.bipolar ? "+" : "10";
            float rr = s.r + 10.0f, a0 = -0.75f * PI, a1 = 0.75f * PI;
            g.drawText(lo, juce::Rectangle<float>(s.c.x + std::sin(a0) * rr - 12, s.c.y - std::cos(a0) * rr - 4, 24, 16), juce::Justification::centred);
            g.drawText(hi, juce::Rectangle<float>(s.c.x + std::sin(a1) * rr - 12, s.c.y - std::cos(a1) * rr - 4, 24, 16), juce::Justification::centred);
        }
    }
    /* the MORPH fader's slot and its scale */
    {
        float y = 880.0f, x0 = 1313.0f, x1 = 1313.0f + HFader::TRAVEL;
        g.setColour(Colour(0xff000000)); g.fillRoundedRectangle(x0 - 6, y - 3, x1 - x0 + 12, 6, 3);
        g.setColour(Colour(0x30ffffff)); g.drawLine(x0 - 6, y + 3.6f, x1 + 6, y + 3.6f, 0.8f);
        for (int t = 0; t <= 10; t++) {
            float x = x0 + (x1 - x0) * (float)t / 10.0f;
            bool major = t % 5 == 0;
            g.setColour(MINT.withAlpha(major ? 0.85f : 0.5f));
            g.drawLine(x, y - 22, x, y - (major ? 13.0f : 16.0f), 1.0f);
            g.drawLine(x, y + (major ? 13.0f : 16.0f), x, y + 22, 1.0f);
        }
    }
    /* the print */
    for (auto &p : prints) {
        /* (printed a size up: readable on a 1080p screen, the window at ~76 %; the box grows away from its anchored
           edge, so the print stays where it was) */
        const float h = p.h < 16.0f ? p.h * 1.3f : p.h, grow = (h - p.h) * 2.2f;
        auto r = p.r;
        if (p.j.testFlags(juce::Justification::horizontallyCentred)) {
            /* (no wider than the room to its neighbours on the same line) */
            float w = r.getWidth();
            for (auto &o : prints)
                if (&o != &p && o.j.testFlags(juce::Justification::horizontallyCentred) && std::abs(o.r.getY() - p.r.getY()) < 6.0f
                    && std::abs(o.r.getCentreX() - p.r.getCentreX()) > 1.0f)
                    w = juce::jmin(w, std::abs(o.r.getCentreX() - p.r.getCentreX()) - 6.0f);
            r = r.withSizeKeepingCentre(juce::jmax(24.0f, w), r.getHeight());
        }
        if (p.j.testFlags(juce::Justification::top)) r.setHeight(r.getHeight() + grow);
        else if (p.j.testFlags(juce::Justification::bottom)) r.setTop(r.getY() - grow);
        else r = r.withSizeKeepingCentre(r.getWidth(), r.getHeight() + grow);
        g.setFont(p.bold ? F.heavy(h) : F.label(h));
        g.setColour(ink(p.monster, 0.86f + 0.14f * rnd.nextFloat()));
        g.drawFittedText(p.text, r.toNearestInt(), p.j, 2, 0.8f);
    }
    /* where the cables go in and out all day: the plugs' metal tips have scratched the gunmetal round each jack - arcs
       where a plug slid round looking for the hole, short scrapes outward, the paint polished bright near the nut;
       the classic's jacks more than the monster's (they have been there longer) */
    for (size_t i = 0; i < jacks.size(); i++) {
        auto &j = jacks[i];
        juce::Random wr((juce::int64)(i * 7919 + 17));
        float use = (j.monster ? 0.55f : 1.0f) * (0.6f + 0.6f * wr.nextFloat());
        /* the polish: a soft brighter ring round the nut */
        juce::ColourGradient pg(Colour(0x00ffffff), j.c.x, j.c.y, Colour(0x00ffffff), j.c.x + 24.0f, j.c.y, true);
        pg.addColour(0.6, Colour(0xffffffff).withAlpha(0.05f * use));
        pg.addColour(0.7, Colour(0xffffffff).withAlpha(0.025f * use));
        g.setGradientFill(pg); g.fillEllipse(j.c.x - 24, j.c.y - 24, 48, 48);
        int nArc = (int)(4 + 7 * use), nScr = (int)(2 + 5 * use);
        for (int k = 0; k < nArc; k++) {
            float r = 12.5f + wr.nextFloat() * 5.0f, a0 = wr.nextFloat() * 2.0f * PI, span = 0.1f + wr.nextFloat() * 0.6f;
            juce::Path p;
            p.addCentredArc(j.c.x, j.c.y, r, r * (0.95f + 0.1f * wr.nextFloat()), 0.0f, a0, a0 + span, true);
            g.setColour(Colour(0xffe8ecf0).withAlpha((0.1f + 0.22f * wr.nextFloat()) * use));
            g.strokePath(p, juce::PathStrokeType(0.25f + 0.25f * wr.nextFloat()));
            g.setColour(Colour(0x40000000));
            g.strokePath(p, juce::PathStrokeType(0.3f), juce::AffineTransform::translation(0.3f, 0.45f));
        }
        for (int k = 0; k < nScr; k++) {
            float a = wr.nextFloat() * 2.0f * PI, r0 = 12.0f + wr.nextFloat() * 3.0f, len = 1.5f + wr.nextFloat() * wr.nextFloat() * 6.0f;
            float bend = (wr.nextFloat() - 0.5f) * 0.5f;
            P2 p0 = j.c + P2(std::cos(a), std::sin(a)) * r0, p1 = j.c + P2(std::cos(a + bend), std::sin(a + bend)) * (r0 + len);
            g.setColour(Colour(0xfff2f4f6).withAlpha((0.14f + 0.22f * wr.nextFloat()) * use));
            g.drawLine(p0.x, p0.y, p1.x, p1.y, 0.25f + 0.25f * wr.nextFloat());
            g.setColour(Colour(0x38000000)); g.drawLine(p0.x + 0.3f, p0.y + 0.45f, p1.x + 0.3f, p1.y + 0.45f, 0.3f);
        }
        /* a few nicks where a tip hit hard */
        for (int k = 0; k < (int)(2 + 4 * use); k++) {
            float a = wr.nextFloat() * 2.0f * PI, r = 12.5f + wr.nextFloat() * 5.0f;
            P2 c = j.c + P2(std::cos(a), std::sin(a)) * r;
            g.setColour(Colour(0xffd8dce0).withAlpha(0.35f * use)); g.fillEllipse(c.x - 0.6f, c.y - 0.5f, 1.2f, 1.0f);
            g.setColour(Colour(0x50000000)); g.fillEllipse(c.x - 0.3f, c.y + 0.2f, 0.9f, 0.7f);
        }
    }
    /* the patchbay's jacks: the ins plain, the outs on a light tag (as on the old synths); the monster's ringed in green */
    for (size_t i = 0; i < jacks.size(); i++) {
        auto &j = jacks[i];
        if (j.monster) { g.setColour(MINT.withAlpha(0.7f)); g.drawEllipse(j.c.x - 18.5f, j.c.y - 18.5f, 37, 37, 1.4f); }
        g.setOpacity(1.0f);
        g.drawImage(dp_metal::jack((int)i, Colour(0xff4c5056), ART), juce::Rectangle<float>(j.c.x - 16.0f, j.c.y - 15.0f, 32.0f, 32.0f),
                    juce::RectanglePlacement::stretchToFit);
        juce::String n = j.out ? DP_SRC_NAME[j.id] : DP_DST_NAME[j.id];
        auto f = F.heavy(12.0f);
        float tw = juce::GlyphArrangement::getStringWidth(f, n) + 10.0f;
        juce::Rectangle<float> t(j.c.x - tw * 0.5f, j.c.y + 22, tw, 16);
        if (j.out) {
            g.setColour(ink(j.monster, 0.92f)); g.fillRoundedRectangle(t, 3.0f);
            g.setColour(Colour(0xff121314)); g.setFont(f); g.drawText(n, t, juce::Justification::centred);
        } else {
            g.setColour(ink(j.monster, 0.93f)); g.setFont(f); g.drawText(n, t, juce::Justification::centred);
        }
    }
    /* the classic's name plate */
    {
        g.setFont(F.heavy(66.0f)); g.setColour(INK.withAlpha(0.97f));
        g.drawText("DAMPF", juce::Rectangle<float>(110, 1020, 330, 70), juce::Justification::centredLeft);
        g.setFont(F.heavy(17.0f)); g.setColour(INK.withAlpha(0.9f));
        g.drawText("PERCUSSION SYNTHESIZER", juce::Rectangle<float>(114, 1088, 400, 22), juce::Justification::centredLeft);
        g.setColour(INK.withAlpha(0.55f)); g.drawLine(630, 1056, 1180, 1056, 1.2f);   /* (after PHONE, WAV and MIDI) */
        g.setFont(F.label(14.0f)); g.setColour(INK.withAlpha(0.75f));
        g.drawText("TWO VCOs  -  LADDER FILTER  -  8-STEP SEQUENCER  -  PATCHBAY", juce::Rectangle<float>(450, 1064, 730, 20), juce::Justification::centredRight);
        g.setFont(F.label(13.0f)); g.setColour(INK.withAlpha(0.5f));
        g.drawText("swtdr34mz", juce::Rectangle<float>(1050, 1096, 130, 16), juce::Justification::centredRight);
    }
    /* the monster's plate under its column: a warning sticker, old and scuffed */
    {
        juce::Rectangle<float> st(1640, 942, 334, 176);
        g.setColour(Colour(0x80000000)); g.fillRoundedRectangle(st.translated(2, 3), 6.0f);
        g.setColour(Colour(0xffd9b52a)); g.fillRoundedRectangle(st, 6.0f);
        {
            juce::Graphics::ScopedSaveState ss(g);
            g.reduceClipRegion(st.withHeight(26).toNearestInt());
            g.setColour(Colour(0xff15130e));
            for (float x = st.getX() - 40; x < st.getRight() + 40; x += 26) {
                juce::Path s; s.addQuadrilateral(x, st.getY(), x + 13, st.getY(), x + 13 + 26, st.getY() + 26, x + 26, st.getY() + 26);
                g.fillPath(s);
            }
            g.reduceClipRegion(st.toNearestInt());
        }
        {
            juce::Graphics::ScopedSaveState ss(g);
            g.reduceClipRegion(juce::Rectangle<float>(st.getX(), st.getBottom() - 22, st.getWidth(), 22).toNearestInt());
            g.setColour(Colour(0xff15130e));
            for (float x = st.getX() - 40; x < st.getRight() + 40; x += 26) {
                juce::Path s; s.addQuadrilateral(x, st.getBottom() - 22, x + 13, st.getBottom() - 22, x + 13 + 22, st.getBottom(), x + 22, st.getBottom());
                g.fillPath(s);
            }
        }
        g.setColour(Colour(0xff15130e));
        g.setFont(F.heavy(25.0f)); g.drawText("FRANKENSTEIN MODE", st.withTrimmedTop(34).withHeight(30), juce::Justification::centred);
        g.setFont(F.heavy(14.5f)); g.drawText("PRESS THE GREEN BUTTON TO WAKE IT", st.withTrimmedTop(70).withHeight(20), juce::Justification::centred);
        g.setFont(F.label(14.0f)); g.drawText("4 LAYERS  -  32 STEPS  -  LOCKS  -  BODY  -  BOLT", st.withTrimmedTop(96).withHeight(18), juce::Justification::centred);
        g.drawText("DO NOT FEED AFTER MIDNIGHT", st.withTrimmedTop(118).withHeight(18), juce::Justification::centred);
        /* worn: the paint rubbed off at the corners, dust in the scratches */
        juce::Random wr(0x51C4);
        for (int i = 0; i < 70; i++) {
            float x = st.getX() + wr.nextFloat() * st.getWidth(), y = st.getY() + wr.nextFloat() * st.getHeight();
            float edge = std::min({ x - st.getX(), st.getRight() - x, y - st.getY(), st.getBottom() - y });
            if (edge > 14 && wr.nextFloat() > 0.25f) continue;
            float s = 0.8f + wr.nextFloat() * 3.5f;
            g.setColour(Colour(0xff4c5056).withAlpha(0.5f + 0.5f * wr.nextFloat()));
            g.fillEllipse(x, y, s, s * (0.5f + wr.nextFloat()));
        }
        scratches(g, st, 0x7171u, Colour(0x50ffffff), Colour(0x40000000));
        for (P2 c : { P2(st.getX() + 12, st.getY() + 13), P2(st.getRight() - 12, st.getY() + 13), P2(st.getX() + 12, st.getBottom() - 11), P2(st.getRight() - 12, st.getBottom() - 11) })
            screw(g, c, 4.5f, (juce::uint32)(c.x + c.y), false);
    }
    /* screws: the faces' corners */
    for (P2 c : { P2(DF_X0 + 16, 16), P2(DF_X1 - 18, 16), P2(DF_X0 + 16, (float)H - 16), P2(DF_X1 - 18, (float)H - 16) })
        screw(g, c, 5.5f, (juce::uint32)(c.x * 3 + c.y), true);
    for (P2 c : { P2(ED_X0 + 16, 18), P2(ED_X1 - 16, 18), P2(ED_X0 + 16, (float)H - 14), P2(ED_X1 - 16, (float)H - 14) })
        screw(g, c, 5.5f, (juce::uint32)(c.x * 5 + c.y), false);
    /* the cheeks, over the faces' edges */
    auto cl = woodCheek((int)CHEEK, H, ART, false, 0.0f);
    auto cr = woodCheek((int)(W - ED_X1), H, ART, true, ED_X1);
    for (int s = 0; s < 2; s++) {
        float x0 = s ? ED_X1 : CHEEK;
        juce::ColourGradient sh(Colour(0xa0000000), x0, 0, Colour(0x00000000), x0 + (s ? -16.0f : 16.0f), 0, false);
        g.setGradientFill(sh);
        g.fillRect(s ? juce::Rectangle<float>(x0 - 16, 0, 16, (float)H) : juce::Rectangle<float>(x0, 0, 16, (float)H));
    }
    g.setOpacity(1.0f); g.drawImage(cl, { 0, 0, CHEEK, (float)H }, juce::RectanglePlacement::stretchToFit);
    g.setOpacity(1.0f); g.drawImage(cr, { ED_X1, 0, (float)W - ED_X1, (float)H }, juce::RectanglePlacement::stretchToFit);
}

static juce::Image *backgroundCache = nullptr;
void Panel::paint(juce::Graphics &g)
{
    if (backgroundCache == nullptr) {
        backgroundCache = new juce::Image(swtd::picture(juce::Image::RGB, (int)(W * ART), (int)(H * ART), true));
        juce::Graphics bg(*backgroundCache);
        bg.addTransform(juce::AffineTransform::scale(ART));
        paintBackground(bg);
    }
    g.setOpacity(1.0f); g.drawImage(*backgroundCache, getLocalBounds().toFloat(), juce::RectanglePlacement::stretchToFit);
}
void releaseBackground() { delete backgroundCache; backgroundCache = nullptr; }

/* --------------------------------------------------------------------------- over the parts --- */
void Panel::paintOverChildren(juce::Graphics &g)
{
    auto now = Panel::now();
    /* the monster's parts: dark while it sleeps; awake, a faint green in their frames */
    if (shownAwake < 0.999f) {
        g.setColour(Colour(0xff040404).withAlpha(0.62f * (1.0f - shownAwake)));
        for (auto &r : dormant) g.fillRoundedRectangle(r, r.getWidth() < 110.0f ? std::min(r.getWidth(), r.getHeight()) * 0.5f : 5.0f);
    }
    if (shownAwake > 0.001f)
        for (auto &b : boxes)
            if (b.monster) { g.setColour(GREEN.withAlpha(0.10f * shownAwake)); g.drawRoundedRectangle(b.area.expanded(2.0f), 7.0f, 3.0f); }
    drawCables(g);
    if (hoverJack >= 0 && hoverJack < (int)jacks.size()) {
        auto c = jacks[(size_t)hoverJack].c;
        bool ok = !dragging || (jacks[(size_t)hoverJack].out != jacks[(size_t)dragFrom].out);
        g.setColour((ok ? GREEN : RED).withAlpha(0.6f));
        g.drawEllipse(c.x - 17, c.y - 17, 34, 34, 2.0f);
    }
    /* waking: lightning runs along the seam, from staple to staple, and out of the green button */
    juce::Random r((juce::int64)now);
    float wake = now - wokeAt < 1600 ? 1.0f - (float)(now - wokeAt) / 1600.0f : 0.0f;
    if (wake > 0.0f) {
        for (int k = 0; k < 4; k++) {
            float y0 = r.nextFloat() * (float)H, y1 = juce::jlimit(0.0f, (float)H, y0 + 60.0f + r.nextFloat() * 160.0f);
            arc(g, { SEAM + (r.nextFloat() - 0.5f) * 20.0f, y0 }, { SEAM + (r.nextFloat() - 0.5f) * 20.0f, y1 }, r, 1.4f, GREEN.withAlpha(wake));
        }
        if (r.nextFloat() < 0.7f) arc(g, frank->getBounds().toFloat().getCentre(), { SEAM, 60.0f + r.nextFloat() * 300.0f }, r, 1.2f, GREEN.withAlpha(wake));
    }
    /* the bolt: held, it crackles */
    float b = shownBolt;
    if (b > 0.01f) {
        auto c = boltBtn->getBounds().toFloat().getCentre();
        for (int k = 0; k < 3; k++) {
            float a = r.nextFloat() * 2.0f * PI, len = 40.0f + r.nextFloat() * 50.0f;
            arc(g, c + P2(std::cos(a), std::sin(a)) * 34.0f, c + P2(std::cos(a), std::sin(a)) * len, r, 1.0f, Colour(0xffbfe0ff).withAlpha(b));
        }
        float y0 = r.nextFloat() * (float)H;
        arc(g, { SEAM, y0 }, { SEAM + (r.nextFloat() - 0.5f) * 30.0f, y0 + 80.0f + r.nextFloat() * 120.0f }, r, 1.2f, Colour(0xffbfe0ff).withAlpha(b));
    }
}

/* -------------------------------------------------------------------------------- the cables --- */
void Panel::drawCable(juce::Graphics &g, P2 a, P2 b, Colour col, float sag, bool dead, float wobble)
{
    P2 d = b - a;
    float dist = d.getDistanceFromOrigin();
    float s = sag + 24.0f + dist * 0.3f + wobble;
    juce::Path p;
    p.startNewSubPath(a);
    p.cubicTo(a + P2(d.x * 0.12f, s), b + P2(-d.x * 0.12f, s), b);
    if (dead) col = col.withSaturation(col.getSaturation() * 0.25f).withMultipliedBrightness(0.6f);
    g.setColour(Colour(0x4c000000));
    g.strokePath(p, juce::PathStrokeType(9.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded), juce::AffineTransform::translation(5.0f, 10.0f));
    g.setColour(col.darker(0.75f));
    g.strokePath(p, juce::PathStrokeType(7.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour(col);
    g.strokePath(p, juce::PathStrokeType(5.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour(Colour(0xffffffff).withAlpha(dead ? 0.12f : 0.32f));
    g.strokePath(p, juce::PathStrokeType(1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded), juce::AffineTransform::translation(-1.0f, -1.4f));
    dp_art::plug(g, a, col, 0.0f);
    dp_art::plug(g, b, col, 0.0f);
}

void Panel::drawCables(juce::Graphics &g)
{
    int lyr = layer();
    auto *d = proc.layerData(lyr);
    auto now = Panel::now();
    bool aw = awake();
    for (int c = 0; c < DP_CABLES; c++) {
        const auto &cb = d->cables[c];
        if (!cb.used || cb.src >= DP_NSRC || cb.dst >= DP_NDST) continue;
        if (dragging && c == dragMoving) continue;
        P2 a = jacks[(size_t)(DP_NDST + cb.src)].c, b = jacks[cb.dst].c;
        float wob = 0.0f;
        if (auto it = wobbleAt.find(lyr * 64 + c); it != wobbleAt.end()) {
            float t = (float)(now - it->second) / 1000.0f;
            wob = std::sin(t * 15.0f) * std::exp(-t * 4.0f) * 22.0f;
        }
        bool dead = !aw && (cb.src >= DP_SRC_CLASSIC || cb.dst >= DP_DST_CLASSIC);
        drawCable(g, a, b, CABLE[cb.colour % 8], 0.0f, dead, wob);
    }
    if (dragging && dragFrom >= 0) {
        Colour col = dragMoving >= 0 ? CABLE[d->cables[dragMoving].colour % 8] : CABLE[(lyr * 3 + (int)std::count_if(std::begin(d->cables), std::end(d->cables), [](const dp_cable_t &c) { return c.used != 0; })) % 8];
        drawCable(g, jacks[(size_t)dragFrom].c, hand, col, -handV.y * 1.5f, false, 0.0f);
    }
}

juce::Rectangle<float> Panel::cableBounds() const
{
    juce::Rectangle<float> r(1262, 90, 360, 1040);
    if (dragging && dragFrom >= 0) {
        P2 a = jacks[(size_t)dragFrom].c;
        float sag = 24.0f + a.getDistanceFrom(hand) * 0.3f + std::abs(handV.y) * 1.5f;
        r = r.getUnion(juce::Rectangle<float>(a, hand).withBottom(std::max(a.y, hand.y) + sag + 20.0f).expanded(30.0f));
    }
    return r;
}

int Panel::jackAt(P2 p) const
{
    for (size_t i = 0; i < jacks.size(); i++) if (jacks[i].c.getDistanceFrom(p) < 22.0f) return (int)i;
    return -1;
}
int Panel::cableAt(int j, int lyr) const
{
    if (j < 0) return -1;
    auto *d = proc.layerData(lyr);
    for (int c = 0; c < DP_CABLES; c++) {
        const auto &cb = d->cables[c];
        if (!cb.used) continue;
        if (jacks[(size_t)j].out ? cb.src == jacks[(size_t)j].id : cb.dst == jacks[(size_t)j].id) return c;
    }
    return -1;
}

void Panel::addCable(int from, int to)
{
    int o = jacks[(size_t)from].out ? from : to, in = jacks[(size_t)from].out ? to : from;
    int src = jacks[(size_t)o].id, dst = jacks[(size_t)in].id;
    auto *d = proc.layerData(layer());
    for (auto &cb : d->cables) if (cb.used && cb.dst == dst) cb.used = 0;     /* (an in takes one cable) */
    int n = 0;
    for (auto &cb : d->cables) n += cb.used ? 1 : 0;
    for (int c = 0; c < DP_CABLES; c++) {
        auto &cb = d->cables[c];
        if (cb.used) continue;
        cb.src = (juce::uint8)src; cb.dst = (juce::uint8)dst; cb.fn = CF_THRU; cb.amount = 1.0f; cb.slew = 0.0f;
        cb.colour = (juce::uint8)((layer() * 3 + n) % 8);
        cb.used = 1;
        wobbleAt[layer() * 64 + c] = Panel::now();
        message(juce::String(DP_SRC_NAME[src]) + " > " + DP_DST_NAME[dst]);
        return;
    }
    message("16 CABLES - NO MORE");
}

void Panel::jackDown(int idx, const juce::MouseEvent &e)
{
    if (e.mods.isPopupMenu()) { jackMenu(idx); return; }
    mouse = e.getEventRelativeTo(this).position;
    handV = {};
    int c = jacks[(size_t)idx].out ? -1 : cableAt(idx, layer());
    if (c >= 0) {
        auto *d = proc.layerData(layer());
        dragMoving = c;
        dragFrom = DP_NDST + d->cables[c].src;
        hand = jacks[(size_t)idx].c;
    } else {
        dragMoving = -1;
        dragFrom = idx;
        hand = jacks[(size_t)idx].c;
    }
    dragging = false;
}
void Panel::jackDrag(int, const juce::MouseEvent &e)
{
    if (e.mods.isPopupMenu() || dragFrom < 0) return;
    mouse = e.getEventRelativeTo(this).position;
    if (!dragging && e.getDistanceFromDragStart() > 4) dragging = true;
    int j = jackAt(mouse);
    if (j != hoverJack) { hoverJack = j; }
}
void Panel::jackUp(int, const juce::MouseEvent &e)
{
    if (e.mods.isPopupMenu()) return;
    auto before = cableBounds();
    if (dragging) {
        int t = jackAt(mouse);
        auto *d = proc.layerData(layer());
        if (dragMoving >= 0) {
            auto &cb = d->cables[dragMoving];
            if (t >= 0 && !jacks[(size_t)t].out) {
                for (int c = 0; c < DP_CABLES; c++) if (c != dragMoving && d->cables[c].used && d->cables[c].dst == jacks[(size_t)t].id) d->cables[c].used = 0;
                cb.dst = (juce::uint8)jacks[(size_t)t].id;
                wobbleAt[layer() * 64 + dragMoving] = Panel::now();
                message(juce::String(DP_SRC_NAME[cb.src]) + " > " + DP_DST_NAME[cb.dst]);
            } else if (t < 0) {
                cb.used = 0;
                message("CABLE PULLED OUT");
            }
        } else if (t >= 0 && t != dragFrom && jacks[(size_t)t].out != jacks[(size_t)dragFrom].out) {
            addCable(dragFrom, t);
        }
    }
    dragging = false; dragMoving = -1; dragFrom = -1;
    hoverJack = -1;
    repaint(before.getUnion(cableBounds()).toNearestInt());
}
void Panel::jackDouble(int idx)
{
    auto *d = proc.layerData(layer());
    auto &j = jacks[(size_t)idx];
    for (auto &cb : d->cables) if (cb.used && (j.out ? cb.src == j.id : cb.dst == j.id)) cb.used = 0;
    message("CABLES OUT");
    repaint(cableBounds().toNearestInt());
}
void Panel::jackWheel(int idx, float delta)
{
    int c = cableAt(idx, layer());
    if (c < 0 || jacks[(size_t)idx].out) return;
    if (!awake()) { message("AMOUNT: WAKE THE MONSTER"); return; }
    auto &cb = proc.layerData(layer())->cables[c];
    cb.amount = juce::jlimit(-1.0f, 1.0f, std::round((cb.amount + (delta > 0 ? 0.05f : -0.05f)) * 20.0f) / 20.0f);
    message(juce::String(DP_DST_NAME[cb.dst]) + " AMOUNT " + (cb.amount >= 0 ? "+" : "") + juce::String((int)std::lround(cb.amount * 100.0f)) + "%");
}
void Panel::jackMenu(int idx)
{
    auto *d = proc.layerData(layer());
    auto &j = jacks[(size_t)idx];
    juce::PopupMenu m;
    m.addSectionHeader(juce::String(j.out ? "OUT  " : "IN  ") + (j.out ? DP_SRC_NAME[j.id] : DP_DST_NAME[j.id]) + (j.monster ? "  (the monster's)" : ""));
    bool any = false, aw = awake();
    for (int c = 0; c < DP_CABLES; c++) {
        auto &cb = d->cables[c];
        if (!cb.used || (j.out ? cb.src != j.id : cb.dst != j.id)) continue;
        any = true;
        juce::PopupMenu s, am, sl, fn, co;
        const int amounts[9] = { 100, 75, 50, 25, 10, -10, -25, -50, -100 };
        for (int k = 0; k < 9; k++) am.addItem(c * 100 + 1 + k, (amounts[k] > 0 ? "+" : "") + juce::String(amounts[k]) + " %", aw, std::lround(cb.amount * 100.0f) == amounts[k]);
        const char *sn[4] = { "OFF", "SHORT", "MEDIUM", "LONG" };
        const float sv[4] = { 0.0f, 0.25f, 0.5f, 0.8f };
        for (int k = 0; k < 4; k++) sl.addItem(c * 100 + 11 + k, sn[k], aw, std::abs(cb.slew - sv[k]) < 0.01f);
        for (int k = 0; k < CF_COUNT; k++) fn.addItem(c * 100 + 21 + k, DP_CF_NAME[k], aw, cb.fn == k);
        for (int k = 0; k < 8; k++) co.addItem(c * 100 + 31 + k, CABLE_NAME[k], true, cb.colour % 8 == k);
        s.addSubMenu("Amount" + juce::String(aw ? "" : " (awake)"), am);
        s.addSubMenu("Slew" + juce::String(aw ? "" : " (awake)"), sl);
        s.addSubMenu("Function" + juce::String(aw ? "" : " (awake)"), fn);
        s.addSubMenu("Colour", co);
        s.addSeparator();
        s.addItem(c * 100 + 50, "Pull it out");
        m.addSubMenu(juce::String(DP_SRC_NAME[cb.src]) + "  >  " + DP_DST_NAME[cb.dst], s);
    }
    if (!any) m.addItem(-1, "Drag from here to a jack to patch", false);
    m.showMenuAsync(juce::PopupMenu::Options(), [this, d](int r) {
        if (r <= 0) return;
        int c = r / 100, k = r % 100;
        if (c < 0 || c >= DP_CABLES) return;
        auto &cb = d->cables[c];
        const float amounts[9] = { 1.0f, 0.75f, 0.5f, 0.25f, 0.1f, -0.1f, -0.25f, -0.5f, -1.0f };
        const float sv[4] = { 0.0f, 0.25f, 0.5f, 0.8f };
        if (k >= 1 && k <= 9) cb.amount = amounts[k - 1];
        else if (k >= 11 && k <= 14) cb.slew = sv[k - 11];
        else if (k >= 21 && k < 21 + CF_COUNT) cb.fn = (juce::uint8)(k - 21);
        else if (k >= 31 && k <= 38) cb.colour = (juce::uint8)(k - 31);
        else if (k == 50) cb.used = 0;
        repaint(cableBounds().toNearestInt());
    });
}

std::vector<szoom::Section> Panel::zoomSections() const
{
    std::vector<szoom::Section> v;
    for (auto &b : boxes) v.push_back({ b.area.expanded(6.0f), b.tab });
    return v;
}

/* ----------------------------------------------------------------------------------- editor --- */
DpEditor::DpEditor(DpProcessor &p) : AudioProcessorEditor(&p), proc(p), panel(p)
{
    setWantsKeyboardFocus(true);
    panel.addMouseListener(&hands, true);
    float s = proc.uiScale.load();
    if (s <= 0.0f) {
        auto area = juce::Rectangle<int>(0, 0, 1920, 1080);
        if (auto *d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
            area = d->userArea;
        /* at most 100 %, ~70 % of the screen: hosts add their own frame */
        s = juce::jmin(0.72f * (float)(area.getWidth() - 40) / (float)dp_ui::Panel::W, 0.72f * (float)(area.getHeight() - 90) / (float)dp_ui::Panel::H, 1.0f);
    }
    s = juce::jlimit(0.35f, 1.5f, s);
    addAndMakeVisible(panel);
    zoom.setSections(panel.zoomSections());
    setResizable(true, true);
    getConstrainer()->setFixedAspectRatio((double)dp_ui::Panel::W / dp_ui::Panel::H);
    setResizeLimits(dp_ui::Panel::W * 7 / 20, dp_ui::Panel::H * 7 / 20, dp_ui::Panel::W * 3 / 2, dp_ui::Panel::H * 3 / 2);
    ready = true;
    setSize((int)std::lround(dp_ui::Panel::W * s), (int)std::lround(dp_ui::Panel::H * s));
    help.withManual(kManual, juce::String::fromUTF8("DAMPF"));
    addAndMakeVisible(help);
    help.place(0.91f, 0.016f, 0.013f);
    swtd::fitToScreen(*this);   /* never larger than the screen it opens on */
    tips.setFinder([this](juce::Component &c, juce::Point<int> pt) -> swtd::Found {
        juce::ignoreUnused(c, pt);
        swtd::Found f;
        if (auto *k = dynamic_cast<dp_ui::Control *>(&c)) { int i = k->param(); if (i >= 0 && i < (int)proc.getParameters().size()) f.param = proc.param(i); }
        return f;
    });
}

DpEditor::~DpEditor() { panel.removeMouseListener(&hands); hands.finish(); DpProcessor::rememberScale(proc.uiScale.load()); }

void DpEditor::resized()
{
    help.place(0.91f, 0.016f, 0.013f);
    float s = (float)getWidth() / (float)dp_ui::Panel::W;
    zoom.resized();
    if (ready) proc.uiScale.store(s);
}
