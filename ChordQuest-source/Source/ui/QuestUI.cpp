#include "QuestUI.h"
#include "../core/Engine.h"
#include "../core/Params.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <utility>

namespace cq
{

static const char* bankFlavour (int bank)
{
    static const char* text[] = {
        "Simple triads, true to the chosen scale.",
        "Rich seventh chords drawn from the scale.",
        "Lush ninth chords drawn from the scale.",
        "Brave chords for a hero's long journey.",
        "Lush, dreamy colours of an enchanted wood.",
        "Folk chords. Another round, barkeep!",
        "A sad farewell... minor chords and tears.",
        "Dark, unstable harmony. Beware, traveller!",
        "Banners, trumpets and a royal procession.",
        "Hot sands and forgotten exotic temples.",
        "Frozen halls glitter under a pale sky.",
        "Creaking doors... something lurks inside.",
        "Floating shrines high above the clouds.",
        "Warm jazzy chords by the inn fireplace.",
        "Your own grimoire of learned chords.",
    };
    return text[std::clamp (bank, 0, kNumBanks - 1)];
}

static const char* kTips[] = {
    "Tip: click a value to open its list.",
    "Tip: wheel or arrows change any value.",
    "Tip: double-click a bar to reset it.",
    "Tip: LEARN saves a played chord on a key.",
    "Tip: white keys = I..VII, black = borrowed.",
};

QuestUI::QuestUI() {}

//==============================================================================
std::string QuestUI::paramText (UIHost& host, int param) const
{
    const auto& info = paramInfo (param);
    const float v = host.getParam (param);
    char buf[32];
    switch (info.type)
    {
        case ParamType::Choice:
        {
            const int idx = std::clamp ((int) std::lround (v), 0, info.numChoices - 1);
            return info.choices[idx];
        }
        case ParamType::Int:
        {
            const int iv = (int) std::lround (v);
            if (param == ArpOct) { std::snprintf (buf, sizeof (buf), "%d", iv); return buf; }
            std::snprintf (buf, sizeof (buf), iv > 0 ? "+%d" : "%d", iv);
            return buf;
        }
        case ParamType::Float:
            std::snprintf (buf, sizeof (buf), "%d%s", (int) std::lround (v), info.unit);
            return buf;
        case ParamType::Bool:
        default:
            return v >= 0.5f ? "ON" : "OFF";
    }
}

//==============================================================================
static uint32_t hash2 (int a, int b)
{
    uint32_t x = (uint32_t) a * 73856093u ^ (uint32_t) b * 19349663u;
    x ^= x >> 13; x *= 0x5bd1e995u; x ^= x >> 15;
    return x;
}

static const int kBayer4[4][4] = { { 0, 8, 2, 10 }, { 12, 4, 14, 6 }, { 3, 11, 1, 9 }, { 15, 7, 13, 5 } };

static Colour warmTint (Colour c, int amount)
{
    const int r = std::min (255, (int) ((c >> 16) & 0xFF) + amount * 2);
    const int g = std::min (255, (int) ((c >> 8) & 0xFF) + amount);
    const int b = std::max (0, (int) (c & 0xFF) - amount / 2);
    return 0xFF000000u | ((uint32_t) r << 16) | ((uint32_t) g << 8) | (uint32_t) b;
}

void QuestUI::drawBackground()
{
    // Old dungeon wall: offset grey bricks, dithered shading, chips and moss.
    const int bw = 22, bh = 9;
    for (int y = 0; y < cv.h(); ++y)
    {
        const int row = y / bh, by = y % bh;
        const int offset = (row & 1) ? bw / 2 : 0;
        for (int x = 0; x < cv.w(); ++x)
        {
            const int col = (x + offset) / bw, bx = (x + offset) % bw;
            if (by == bh - 1 || bx == bw - 1) { cv.set (x, y, pal::Mortar); continue; }
            const uint32_t hb = hash2 (row, col);
            static const Colour tones[] = { pal::Stone1, pal::Stone2, pal::Stone3, pal::Stone2 };
            Colour base = tones[hb & 3];
            Colour dark = base == pal::Stone1 ? pal::Stone2 : (base == pal::Stone2 ? pal::Stone3 : pal::StoneLo);
            Colour c = kBayer4[y & 3][x & 3] < (int) ((hb >> 4) % 5) ? dark : base;
            if (by == 0 || bx == 0) c = kBayer4[y & 3][x & 3] < 10 ? pal::StoneHi : base;
            if (by == bh - 2 || bx == bw - 2) c = kBayer4[y & 3][x & 3] < 11 ? pal::StoneLo : dark;
            const uint32_t hp = hash2 (x * 7 + 3, y * 13 + 5);
            if (hp % 61 == 0) c = pal::StoneLo;                 // chips
            if ((hb >> 9) % 7 == 0 && bx > 3 && bx < 12 && by == 3 + (bx & 1)) c = pal::StoneLo; // crack
            // moss growing on the top edge of some bricks, more towards the floor
            const int mossChance = y > cv.h() * 5 / 7 ? 3 : 9;
            if ((hb >> 12) % mossChance == 0 && by <= 1 && (hp % 3) != 0)
                c = (hp & 4) ? pal::Moss : pal::MossD;
            cv.set (x, y, c);
        }
    }
    // darker vignette at the very top and bottom (torchlight falls off)
    for (int y = 0; y < 6; ++y)
        for (int x = 0; x < cv.w(); ++x)
            if (kBayer4[y & 3][x & 3] < 12 - y * 2) cv.set (x, y, pal::Mortar);
}

void QuestUI::drawWindow (int x, int y, int w, int h)
{
    // drop shadow on the wall
    for (int yy = y + 2; yy < y + h + 2; ++yy)
        for (int xx = x + 2; xx < x + w + 2; ++xx)
            if ((xx >= x + w || yy >= y + h) && kBayer4[yy & 3][xx & 3] < 10) cv.set (xx, yy, pal::Mortar);

    // recessed dark slate panel
    cv.ditherGradient (x + 4, y + 4, w - 8, h - 8, pal::WinB, pal::WinA);
    // slate grain so the panel reads as stone, not as a flat UI box
    for (int yy = y + 4; yy < y + h - 4; ++yy)
        for (int xx = x + 4; xx < x + w - 4; ++xx)
        {
            const uint32_t g = hash2 (xx * 3 + 1, yy * 5 + 2);
            if (g % 13 == 0) cv.set (xx, yy, 0xFF30343F);
            else if (g % 17 == 0) cv.set (xx, yy, 0xFF15171E);
        }

    // carved stone frame (3 px bevel) with ink outline
    for (int yy = y; yy < y + h; ++yy)
        for (int xx = x; xx < x + w; ++xx)
        {
            const int dl = xx - x, dr = x + w - 1 - xx, dt = yy - y, db = y + h - 1 - yy;
            const int d = std::min (std::min (dl, dr), std::min (dt, db));
            if (d > 3) continue;
            if ((dl + dt <= 1) || (dr + dt <= 1) || (dl + db <= 1) || (dr + db <= 1)) continue; // round corners
            Colour c;
            if (d == 0 || d == 3) c = pal::Ink;
            else
            {
                const bool lit = (dt == d || dl == d) && ! (db == d || dr == d);
                const bool bayer = kBayer4[yy & 3][xx & 3] < 6;
                const uint32_t hp = hash2 (xx, yy);
                if (lit) c = d == 1 ? (bayer ? pal::Stone1 : pal::StoneHi) : (bayer ? pal::Stone2 : pal::Stone1);
                else     c = d == 1 ? (bayer ? pal::Stone3 : pal::StoneLo) : (bayer ? pal::StoneLo : pal::Stone3);
                if (hp % 29 == 0) c = pal::StoneLo; // chisel marks
                // masonry joints: the frame is built from small stone blocks
                const bool horizontalBand = (dt <= 3 || db <= 3) && dl > 3 && dr > 3;
                if (horizontalBand ? ((xx - x) % 11 == 0) : ((yy - y) % 9 == 0)) c = pal::Mortar;
            }
            cv.set (xx, yy, c);
        }

    // stone blocks on the corners
    auto corner = [this] (int cx, int cy)
    {
        cv.fill (cx, cy, 6, 6, pal::Ink);
        cv.fill (cx + 1, cy + 1, 4, 4, pal::Stone2);
        cv.hline (cx + 1, cy + 1, 4, pal::StoneHi);
        cv.vline (cx + 1, cy + 1, 4, pal::StoneHi);
        cv.hline (cx + 1, cy + 4, 4, pal::StoneLo);
        cv.set (cx + 3, cy + 3, pal::Stone3);
    };
    corner (x - 1, y - 1);
    corner (x + w - 5, y - 1);
    corner (x - 1, y + h - 5);
    corner (x + w - 5, y + h - 5);
}

//==============================================================================
void QuestUI::leaf (int x, int y, int dir, uint32_t seed)
{
    // ivy leaf (5 px cluster) pointing up / down / left / right
    static const int dxs[4] = { 0, 0, -1, 1 }, dys[4] = { -1, 1, 0, 0 };
    const int dx = dxs[dir & 3], dy = dys[dir & 3];
    const int cx = x + dx * 2, cy = y + dy * 2;
    cv.set (x + dx, y + dy, pal::Vine);                 // petiole
    cv.set (cx, cy, pal::Leaf);
    cv.set (cx + 1, cy, pal::Leaf);
    cv.set (cx, cy + 1, pal::Leaf);
    cv.set (cx + 1, cy + 1, pal::Vine);
    cv.set (cx + (dx < 0 ? -1 : (dx > 0 ? 2 : (seed & 1 ? -1 : 2))), cy + (dy < 0 ? -1 : (dy > 0 ? 2 : 0)), pal::Leaf);
    cv.set (cx, cy, (seed & 2) ? pal::LeafL : pal::Leaf);
    if (seed % 19 == 0) cv.set (cx + 1, cy, (seed & 4) ? pal::Pink : pal::Yellow); // tiny flower
}

void QuestUI::ivyClump (int cx, int cy, int r, uint32_t seed)
{
    for (int k = 0; k < r * 3; ++k)
    {
        const uint32_t h = hash2 ((int) seed, k);
        const int x = cx + (int) (h % (uint32_t) (2 * r + 1)) - r;
        const int y = cy + (int) ((h >> 8) % (uint32_t) (2 * r + 1)) - r;
        leaf (x, y, (int) ((h >> 16) & 3), h >> 3);
    }
}

void QuestUI::vineH (int x0, int x1, int y, uint32_t seed, int leafDir)
{
    int next = 2 + (int) (seed % 4);
    bool flip = false;
    for (int x = x0; x <= x1; ++x)
    {
        const int wave = ((x + (int) seed) / 5) % 3 == 0 ? 1 : 0;
        cv.set (x, y + wave, pal::VineD);
        cv.set (x, y + wave - 1, (x & 1) ? pal::Vine : pal::VineD);
        if (--next <= 0)
        {
            const uint32_t h = hash2 (x, (int) seed);
            const int dir = leafDir >= 0 ? (flip ? leafDir : (leafDir == 0 ? 1 : 0)) : (flip ? 0 : 1);
            leaf (x, y + wave, dir, h);
            flip = ! flip;
            next = 2 + (int) (h % 3);
        }
    }
}

void QuestUI::vineV (int x, int y0, int y1, uint32_t seed)
{
    int next = 2 + (int) (seed % 3);
    bool flip = (seed & 1) != 0;
    for (int y = y0; y <= y1; ++y)
    {
        const int wave = ((y + (int) seed) / 4) % 4 == 1 ? 1 : (((y + (int) seed) / 4) % 4 == 3 ? -1 : 0);
        cv.set (x + wave, y, pal::VineD);
        cv.set (x + wave + 1, y, (y & 1) ? pal::Vine : pal::VineD);
        if (--next <= 0 && y < y1 - 1)
        {
            const uint32_t h = hash2 ((int) seed, y);
            leaf (x + wave, y, flip ? 2 : 3, h);
            flip = ! flip;
            next = 2 + (int) (h % 3);
        }
    }
    // curled tip
    cv.set (x + 1, y1 + 1, pal::Vine);
    cv.set (x + 2, y1, pal::Leaf);
}

void QuestUI::drawTorch (int tx, int ty, uint32_t seed)
{
    const int f = (int) ((frame / 4 + seed) % 3);
    // warm flickering glow on the bricks
    const int radius = 16 + (f == 1 ? 1 : 0);
    const int gcx = tx + 3, gcy = ty + 5;
    for (int y = gcy - radius; y <= gcy + radius; ++y)
        for (int x = gcx - radius; x <= gcx + radius; ++x)
        {
            const int dx = x - gcx, dy = y - gcy;
            const int d2 = dx * dx + dy * dy;
            if (d2 > radius * radius) continue;
            const int level = 16 - (d2 * 16) / (radius * radius);
            if (kBayer4[y & 3][x & 3] < level) cv.set (x, y, warmTint (cv.get (x, y), 14));
        }

    static const char* flames[3][8] = {
        { "...o...", "...o...", "..oyo..", "..oyo..", ".oyWyo.", ".oyWyo.", ".oyWyo.", "..ooo.." },
        { "....o..", "...oo..", "..oyo..", "..oyyo.", ".oyWyo.", ".oyWyo.", ".oyWyo.", "..ooo.." },
        { "..o....", "..oo...", "..oyo..", ".oyyo..", ".oyWyo.", ".oyWWo.", ".oyWyo.", "..ooo.." },
    };
    static const char* bracket[] = {
        "kbbbbbk",
        ".kbbbk.",
        "..kbk..",
        "..kbk..",
        "..kbk..",
        "...k...",
    };
    const char keys[] = "oyWkb";
    const Colour cols[] = { pal::Orange, pal::Yellow, pal::Flame, pal::Ink, pal::Brown };
    cv.sprite (tx, ty, flames[f], 8, keys, cols);
    cv.sprite (tx, ty + 8, bracket, 6, keys, cols);
}

void QuestUI::drawVines()
{
    // ivy hanging from the header ledge, in the gaps between the stone panels
    vineV (1, 23, 84, 11);
    vineV (180, 23, 112, 5);
    vineV (357, 23, 66, 17);
    // garlands on the top frames (frame band only, the titles stay readable)
    vineH (2, 76, 24, 7, 0);
    vineH (112, 160, 25, 21, 0);
    vineH (184, 252, 24, 9, 0);
    vineH (284, 334, 25, 31, 0);
    for (int x : { 24, 58, 132, 206, 238, 306 })
        vineV (x, 25, 26, (uint32_t) x);
    // ivy climbing the outer sides of the panels from the floor
    vineV (4, 104, 160, 41);
    vineV (355, 88, 160, 43);
    vineV (179, 128, 162, 47);
    // clumps on the panel corners
    ivyClump (5, 24, 4, 1);
    ivyClump (178, 26, 3, 2);
    ivyClump (355, 25, 4, 3);
    ivyClump (6, 158, 4, 4);
    ivyClump (354, 158, 4, 5);
    ivyClump (180, 160, 4, 6);
    // around the message box
    vineH (2, 70, 163, 13, 0);
    vineH (236, 356, 163, 27, 0);
    vineH (40, 170, 207, 33, 1);
    vineH (250, 350, 207, 37, 1);
    ivyClump (5, 205, 4, 7);
    ivyClump (354, 205, 4, 8);
}

void QuestUI::drawLabel (int x, int y, const char* s, int hintId)
{
    const int w = Canvas::textWidth (s);
    const bool hv = hintId >= 0 && hotAt (x - 1, y - 2, w + 2, 11);
    cv.text (x, y, s, hv ? pal::Yellow : pal::TextDim);
    if (hintId >= 0) hits.push_back ({ x - 1, y - 2, w + 2, 11, HitKind::Label, hintId, 0 });
}

int QuestUI::drawSelector (UIHost& host, int x, int y, int fieldW, int param, const std::string& value, bool menuEnabled, bool dim)
{
    const Hit left  { x - 3, y - 3, 10, 13, HitKind::StepParam, param, -1 };
    const Hit field { x + 7, y - 3, fieldW + 2, 13, menuEnabled ? HitKind::MenuParam : HitKind::StepParam, param, +1 };
    const Hit right { x + fieldW + 9, y - 3, 10, 13, HitKind::StepParam, param, +1 };
    const bool hl = hotAt (left.x, left.y, left.w, left.h);
    const bool hv = hotAt (field.x, field.y, field.w, field.h);
    const bool hr = hotAt (right.x, right.y, right.w, right.h);

    if (hl) cv.fill (x - 1, y - 1, 7, 9, pal::WinDeep);
    if (hr) cv.fill (x + fieldW + 9, y - 1, 7, 9, pal::WinDeep);
    cv.text (x, y, std::string (1, glyph::Left), hl ? pal::Yellow : pal::TextDim);
    const int tw = Canvas::textWidth (value);
    const int tx = x + 8 + std::max (0, (fieldW - tw) / 2);
    if (hv && menuEnabled)
        cv.hline (x + 8, y + 8, fieldW, pal::BorderLo);
    cv.textShadow (tx, y, value, hv ? pal::Yellow : (dim ? pal::TextDim : pal::Text), pal::Ink);
    cv.text (x + fieldW + 10, y, std::string (1, glyph::Right), hr ? pal::Yellow : pal::TextDim);

    // field first: arrows overlap its edges only by a pixel and win via order below
    hits.push_back (left);
    hits.push_back (right);
    hits.push_back (field);
    (void) host;
    return x + fieldW + 16;
}

void QuestUI::drawBar (UIHost& host, int x, int y, int w, int param, const std::string& valueText)
{
    const auto& info = paramInfo (param);
    const float v = host.getParam (param);
    const float norm = std::clamp ((v - info.minValue) / (info.maxValue - info.minValue), 0.0f, 1.0f);
    const bool hv = hotAt (x - 2, y - 2, w + 4, 11) || dragParam == param;

    cv.rect (x, y, w, 7, pal::Ink);
    cv.fill (x + 1, y + 1, w - 2, 5, pal::WinDeep);
    const int fw = (int) std::lround (norm * (float) (w - 2));
    if (fw > 0)
    {
        cv.fill (x + 1, y + 1, fw, 5, hv ? pal::Yellow : pal::Cyan);
        cv.hline (x + 1, y + 1, fw, pal::BorderHi);
        cv.dither (x + 1, y + 4, fw, 2, hv ? pal::Yellow : pal::Cyan, hv ? pal::Orange : pal::CyanD, 8);
    }
    // tick marks
    for (int k = 1; k < 4; ++k)
        cv.set (x + (w * k) / 4, y + 5, pal::BorderLo);

    cv.textShadow (x + w + 4, y - 1, valueText, hv ? pal::Yellow : pal::Text, pal::Ink);
    hits.push_back ({ x - 2, y - 2, w + 4, 11, HitKind::Bar, param, 0 });
}

void QuestUI::drawToggle (UIHost& host, int x, int y, int param)
{
    const bool on = host.getParam (param) >= 0.5f;
    const bool hv = hotAt (x, y, 26, 10);
    cv.rect (x, y, 26, 10, pal::Ink);
    cv.fill (x + 1, y + 1, 24, 8, on ? pal::GreenD : pal::GrayDD);
    cv.hline (x + 1, y + 1, 24, on ? pal::Green : pal::GrayD);
    const std::string t = on ? "ON" : "OFF";
    cv.textShadow (x + 13 - Canvas::textWidth (t) / 2, y + 1, t, hv ? pal::Yellow : (on ? pal::Text : pal::TextDim), pal::Ink);
    hits.push_back ({ x, y, 26, 10, HitKind::Toggle, param, 0 });
}

//==============================================================================
void QuestUI::drawHeader (UIHost& host)
{
    // stone ledge under the title
    cv.hline (0, 19, kWidth, pal::Ink);
    cv.dither (0, 20, kWidth, 2, pal::StoneHi, pal::Stone1, 6);
    cv.hline (0, 22, kWidth, pal::StoneLo);
    cv.hline (0, 23, kWidth, pal::Ink);

    drawTorch (162, 2, 0);
    drawTorch (194, 2, 1);

    // little sword icon
    static const char* sword[] = {
        "......kk",
        ".....kwk",
        "....kwk.",
        "k..kwk..",
        ".kkwk...",
        "..ykk...",
        ".yk.k...",
        "k...k...",
    };
    const char keys[] = "kwy";
    const Colour cols[] = { pal::Ink, pal::BorderHi, pal::Yellow };
    cv.sprite (7, 6, sword, 8, keys, cols);

    cv.textOutline (19, 3, "CHORD QUEST", pal::Yellow, pal::Ink, 2);

    char buf[48];
    std::snprintf (buf, sizeof (buf), "BPM %.1f", host.getBpm());
    const std::string bpm = buf;
    hits.push_back ({ kWidth - 8 - Canvas::textWidth (bpm) - 1, 2, Canvas::textWidth (bpm) + 2, 10, HitKind::Label, HintTempo, 0 });
    cv.textShadow (kWidth - 8 - Canvas::textWidth (bpm), 3, bpm, pal::Text, pal::Ink);

    const int held = host.getHeldNotes();
    std::string notes = std::string (1, glyph::Note) + " " + std::to_string (held);
    const bool playing = held > 0;
    cv.textShadow (kWidth - 8 - Canvas::textWidth (notes), 11, notes, playing ? pal::Yellow : pal::TextDim, pal::Ink);
}

void QuestUI::drawKeyboard (UIHost& host, int x, int y)
{
    const uint32_t active = host.getActiveSlots();
    const int learn = host.getLearnSlot();
    const bool blink = (frame / 8) % 2 == 0;
    static const int whitePcs[] = { 0, 2, 4, 5, 7, 9, 11 };
    static const int blackPcs[] = { 1, 3, 6, 8, 10 };
    static const int blackAfter[] = { 0, 1, 3, 4, 5 };
    const int kw = 13, kh = 26, bw = 8, bh = 16;

    // black key hits first (they sit on top)
    for (int i = 0; i < 5; ++i)
        hits.push_back ({ x + (blackAfter[i] + 1) * kw - bw / 2 - 1, y, bw + 2, bh, HitKind::SlotKey, -1, blackPcs[i] });
    for (int i = 0; i < 7; ++i)
        hits.push_back ({ x + i * kw, y, kw, kh, HitKind::SlotKey, -1, whitePcs[i] });

    for (int i = 0; i < 7; ++i)
    {
        const int pc = whitePcs[i];
        const int kx = x + i * kw;
        Colour c = 0xFFE6DEC6; // old ivory keys
        if (pc == selectedSlot) c = pal::Cyan;
        if (active & (1u << pc)) c = pal::Yellow;
        if (learn == pc && blink) c = pal::Red;
        cv.fill (kx, y, kw, kh, c);
        cv.dither (kx + 1, y + kh - 5, kw - 2, 4, c, pal::BorderMid, 6);
        cv.rect (kx, y, kw + 1, kh, pal::Ink);
        if (hotAt (kx, y, kw, kh)) cv.rect (kx + 1, y + 1, kw - 1, kh - 2, pal::Orange);
    }
    for (int i = 0; i < 5; ++i)
    {
        const int pc = blackPcs[i];
        const int kx = x + (blackAfter[i] + 1) * kw - bw / 2;
        Colour c = pal::Ink;
        if (pc == selectedSlot) c = pal::Cyan;
        if (active & (1u << pc)) c = pal::Orange;
        if (learn == pc && blink) c = pal::RedD;
        cv.fill (kx, y, bw, bh, pal::Ink);
        cv.fill (kx + 1, y, bw - 2, bh - 1, c);
        cv.vline (kx + 2, y + 1, bh - 4, c == pal::Ink ? pal::GrayDD : pal::BorderHi);
        if (hotAt (kx - 1, y, bw + 2, bh)) cv.rect (kx, y, bw, bh, pal::Orange);
    }
    // cursor under the selected key
    int cx = 0;
    for (int i = 0; i < 7; ++i) if (whitePcs[i] == selectedSlot) cx = x + i * kw + kw / 2;
    for (int i = 0; i < 5; ++i) if (blackPcs[i] == selectedSlot) cx = x + (blackAfter[i] + 1) * kw;
    cv.text (cx - 3, y + kh + (blink ? 0 : 1) - 2, std::string (1, glyph::Down), pal::Yellow);
}

void QuestUI::drawChordsPanel (UIHost& host, int x, int y, int w, int h)
{
    drawWindow (x, y, w, h);
    cv.textShadow (x + 8, y + 5, "CHORDS", hotAt (x + 6, y + 3, 38, 11) ? pal::Orange : pal::Yellow, pal::Ink);
    hits.push_back ({ x + 6, y + 3, 38, 11, HitKind::Label, HintChordPanel, 0 });
    drawToggle (host, x + w - 34, y + 4, ChordOn);
    cv.hline (x + 6, y + 16, w - 12, pal::BorderLo);

    int ry = y + 21;
    drawLabel (x + 8, ry, "BANK", Bank);
    drawSelector (host, x + 40, ry, 102, Bank, paramText (host, Bank), true);

    ry = y + 33;
    drawLabel (x + 8, ry, "KEY", Key);
    drawSelector (host, x + 28, ry, 12, Key, paramText (host, Key), true);
    const bool customBank = (int) std::lround (host.getParam (Bank)) == BankCustom;
    {
        const bool hv = hotAt (x + 57, ry - 2, 32, 11);
        cv.text (x + 58, ry, "SCALE", hv ? pal::Yellow : (customBank ? pal::BorderLo : pal::TextDim));
        hits.push_back ({ x + 57, ry - 2, 32, 11, HitKind::Label, Scale, 0 });
    }
    drawSelector (host, x + 90, ry, 60, Scale, paramText (host, Scale), true, customBank);

    // keyboard + slot info
    const int ky = y + 46;
    drawKeyboard (host, x + 8, ky);

    const Chord c = host.getSlotChord (selectedSlot);
    const int ix = x + 106;
    cv.text (ix, ky, "SLOT", pal::TextDim);
    const int keyPc = (int) std::lround (host.getParam (Key));
    cv.textShadow (ix + 28, ky, pitchClassName (selectedSlot), pal::Text, pal::Ink);
    {
        const std::string deg = degreeLabel (host.getSlotChord (selectedSlot), keyPc);
        if (! deg.empty())
            cv.textShadow (ix + 58 - Canvas::textWidth (deg), ky, deg, pal::Cyan, pal::Ink);
    }
    const std::string name = chordNameInKey (c, keyPc);
    cv.textShadow (ix, ky + 10, name, pal::Yellow, pal::Ink);
    std::string tones;
    const auto spelled = chordTonesInKey (c, keyPc);
    for (size_t k = 0; k < spelled.size() && k < 5; ++k)
    {
        if (k) tones += "-";
        tones += spelled[k];
    }
    if (Canvas::textWidth (tones) > 58) tones = std::to_string (c.n) + " notes";
    cv.text (ix, ky + 20, tones, pal::TextDim);

    // slot editor
    int root = 0, qi = 0, bass = 0;
    const bool known = analyseChord (c, root, qi, bass);
    ry = y + 79;
    drawLabel (x + 8, ry, "ROOT", HintRoot);
    {
        const int sx = x + 34, fw = 12;
        const std::string v = known ? spellNote (root, keyPc) : "?";
        const size_t before = hits.size();
        drawSelector (host, sx, ry, fw, -1, v, true);
        hits[before].kind = HitKind::SlotRoot;     hits[before].value = -1;
        hits[before + 1].kind = HitKind::SlotRoot; hits[before + 1].value = +1;
        hits[before + 2].kind = HitKind::SlotRootMenu;
    }
    drawLabel (x + 68, ry, "TYPE", HintType);
    {
        const int sx = x + 94, fw = 44;
        std::string v = known ? chordQualities()[(size_t) qi].name : "?";
        if (known && v.empty()) v = "Maj";
        const size_t before = hits.size();
        drawSelector (host, sx, ry, fw, -1, v, true);
        hits[before].kind = HitKind::SlotType;     hits[before].value = -1;
        hits[before + 1].kind = HitKind::SlotType; hits[before + 1].value = +1;
        hits[before + 2].kind = HitKind::SlotTypeMenu;
    }

    ry = y + 91;
    {
        const bool armed = host.getLearnSlot() >= 0;
        const bool blink = (frame / 8) % 2 == 0;
        const bool hv = hotAt (x + 8, ry, 40, 11);
        cv.rect (x + 8, ry, 40, 11, pal::Ink);
        cv.fill (x + 9, ry + 1, 38, 9, armed ? (blink ? pal::Red : pal::RedD) : pal::WinDeep);
        cv.hline (x + 9, ry + 1, 38, armed ? pal::Orange : pal::BorderLo);
        const std::string t = armed ? "LEARN!" : "LEARN";
        cv.textShadow (x + 28 - Canvas::textWidth (t) / 2, ry + 2, t, hv ? pal::Yellow : pal::Text, pal::Ink);
        hits.push_back ({ x + 8, ry, 40, 11, HitKind::Learn, -1, 0 });
        cv.text (x + 54, ry + 2, armed ? "Play a chord..." : (host.getParam (Bank) >= BankCustom ? "Custom bank" : "Edit = Custom"),
                 armed ? pal::Yellow : pal::TextDim);
    }

    ry = y + 106;
    drawLabel (x + 8, ry, "VOICE", Voicing);
    drawSelector (host, x + 40, ry, 36, Voicing, paramText (host, Voicing), true);
    drawLabel (x + 100, ry, "INV", Inversion);
    drawSelector (host, x + 120, ry, 14, Inversion, paramText (host, Inversion), false);

    ry = y + 119;
    drawLabel (x + 8, ry, "OCT", ChordOct);
    drawSelector (host, x + 28, ry, 14, ChordOct, paramText (host, ChordOct), false);
    drawLabel (x + 64, ry, "STRUM", Strum);
    drawBar (host, x + 96, ry, 40, Strum, paramText (host, Strum));
}

void QuestUI::drawArpPanel (UIHost& host, int x, int y, int w, int h)
{
    drawWindow (x, y, w, h);
    cv.textShadow (x + 8, y + 5, "ARPEGGIO", hotAt (x + 6, y + 3, 50, 11) ? pal::Orange : pal::Yellow, pal::Ink);
    hits.push_back ({ x + 6, y + 3, 50, 11, HitKind::Label, HintArpPanel, 0 });
    drawToggle (host, x + w - 34, y + 4, ArpOn);
    cv.hline (x + 6, y + 16, w - 12, pal::BorderLo);

    const int mode = (int) std::lround (host.getParam (ArpMode));
    const bool rpg = mode >= kFirstRpgMode;

    int ry = y + 21;
    drawLabel (x + 8, ry, "MODE", ArpMode);
    drawSelector (host, x + 34, ry, 80, ArpMode, paramText (host, ArpMode), true);
    {
        const std::string tag = rpg ? "RPG" : "STD";
        cv.rect (x + 140, ry - 2, 23, 11, pal::Ink);
        cv.fill (x + 141, ry - 1, 21, 9, rpg ? pal::CyanD : pal::GrayDD);
        cv.textShadow (x + 152 - Canvas::textWidth (tag) / 2, ry, tag, rpg ? pal::Text : pal::TextDim, pal::Ink);
    }

    ry = y + 33;
    drawLabel (x + 8, ry, "RATE", Rate);
    drawSelector (host, x + 34, ry, 30, Rate, paramText (host, Rate), true);
    drawLabel (x + 96, ry, "OCT", ArpOct);
    drawSelector (host, x + 116, ry, 8, ArpOct, paramText (host, ArpOct), false);

    ry = y + 46;
    drawLabel (x + 8, ry, "GATE", Gate);
    drawBar (host, x + 42, ry, 92, Gate, paramText (host, Gate));
    ry = y + 57;
    drawLabel (x + 8, ry, "SWING", Swing);
    drawBar (host, x + 42, ry, 92, Swing, paramText (host, Swing));

    // melody map
    const int mx = x + 8, my = y + 70, mw = w - 16, mh = 50;
    hits.push_back ({ mx, my, mw, mh, HitKind::Label, HintMap, 0 });
    cv.rect (mx, my, mw, mh, pal::Ink);
    cv.fill (mx + 1, my + 1, mw - 2, mh - 2, pal::WinDeep);
    for (int gy = my + 6; gy < my + mh - 2; gy += 6)
        for (int gx = mx + 2; gx < mx + mw - 2; gx += 3)
            cv.set (gx, gy, pal::WinA);

    int pc = selectedSlot;
    const int lt = host.getLastTrigger();
    if (lt >= 0 && (host.getActiveSlots() & (1u << (lt % 12)))) pc = lt % 12;
    std::vector<int> chordNotes;
    if (host.getParam (ChordOn) >= 0.5f)
        chordNotes = renderChord (host.getSlotChord (pc), 60, 0,
                                  (int) std::lround (host.getParam (Inversion)),
                                  (int) std::lround (host.getParam (Voicing)));
    if (chordNotes.empty()) chordNotes = { 60, 64, 67 };

    int cells = 16;
    if (rpg)
    {
        cells = 0;
        for (const auto& s : rpgPattern (mode)) cells += std::max (1, s.len);
    }
    const auto preview = previewArp (mode, chordNotes, (int) std::lround (host.getParam (ArpOct)),
                                     (int) std::lround (host.getParam (Key)),
                                     (int) std::lround (host.getParam (Scale)), cells);
    int lo = 127, hi = 0;
    for (int p : preview) if (p >= 0) { lo = std::min (lo, p); hi = std::max (hi, p); }
    if (lo > hi) { lo = 60; hi = 72; }
    if (hi - lo < 12) { const int mid = (hi + lo) / 2; lo = mid - 6; hi = mid + 6; }

    const int step = host.getArpStep();
    const int cur = (step >= 0 && host.getParam (ArpOn) >= 0.5f) ? step % cells : -1;
    const int innerW = mw - 6;
    const int colW = std::max (3, innerW / cells);
    const int ox = mx + 3 + (innerW - colW * cells) / 2;
    const int usableH = mh - 12;
    int prevY = -1;
    for (int k = 0; k < cells; ++k)
    {
        const int cx = ox + k * colW;
        if (k == cur)
            cv.dither (cx, my + 2, colW, mh - 4, pal::WinDeep, pal::WinB, 10);
        const int p = preview[(size_t) k];
        if (p >= 0)
        {
            const int py = my + 4 + usableH - (int) std::lround ((double) (p - lo) / (double) (hi - lo) * usableH);
            const Colour c = k == cur ? pal::Yellow : pal::Cyan;
            cv.fill (cx, py, colW - 1, 3, c);
            cv.hline (cx, py, colW - 1, k == cur ? pal::BorderHi : pal::BorderMid);
            prevY = py;
        }
        else if (p == -2 && prevY >= 0)
        {
            cv.fill (cx - 1, prevY + 1, colW, 1, pal::CyanD);
            cv.fill (cx - 1, prevY, colW, 1, pal::CyanD);
        }
        else
        {
            cv.set (cx + colW / 2, my + mh - 4, pal::BorderLo);
            prevY = -1;
        }
    }

    char buf[32];
    if (cur >= 0) std::snprintf (buf, sizeof (buf), "STEP %02d/%02d", cur + 1, cells);
    else std::snprintf (buf, sizeof (buf), "STEP --/%02d", cells);
    cv.text (x + 8, y + 124, buf, pal::TextDim);
    const std::string prevLabel = std::string ("MAP ") + pitchClassName (pc);
    cv.text (x + w - 8 - Canvas::textWidth (prevLabel), y + 124, prevLabel, pal::TextDim);
}

void QuestUI::drawMageSprite (Canvas& target, int x, int y, int scale, bool glow, int mouth)
{
    // Little mage seen slightly from above: the wide hat brim hides the eyes. (24x26, generated by tools/gen_mage.py)
    static const char* mage[] = {
    "...kBbdk...........kCck.",
    "..kbBBbdkk........kcCcmk",
    "..kdkBBbydk.......kcccmk",
    "...kkBByCydk.......kmmk.",
    "....kByyyoodk.....kttttk",
    "....kBByoobddk.....kTtk.",
    ".....kBoBobbddk....kTtk.",
    "....kBBBbbbddddk...kTtk.",
    "....kgggggyyggggk..kTtk.",
    "...kkGGGGGooGGGGkk.kTtk.",
    "..kBBBddddddddddbbkkTtk.",
    ".kBbbbbbBBbddbbbbbbbTtk.",
    "kBdbbbbbbbbbbbbbbbddTtk.",
    ".kddbdbdbdbdbdbdbdddTtk.",
    "..kddbdddbdddbdddbdkTtk.",
    "...kkDdDdkdkdkdDkkkkTtk.",
    "....kkRRvwsSvvRrkk.kTtk.",
    "...krRrwwwwwwvvrrekkTtk.",
    "..krRrRwwwwwvvvrreesssk.",
    "..krryrrvwwwvvyeeeeSSSk.",
    "..krerRGvwvvvvGGeeeeetk.",
    "..kerRrrevwvverreeekTtk.",
    ".keeeoyrewvveeeyeeeeTtk.",
    ".krerereeevGrereeeeeTtk.",
    ".kgGgGgGgGgGgGgGgGgGTtk.",
    "..kkkkkkkkkkkkkkkkkkkk..",
    };
    const char keys[] = "kbBdDyogGwvsSrReTtcCm";
    const Colour gem   = glow ? 0xFFFFF2A8 : pal::Cyan;
    const Colour gemHi = glow ? 0xFFFFFFFF : 0xFFFFF2A8;
    const Colour star  = glow ? 0xFFFFF2A8 : pal::Yellow;
    const Colour cols[] = { pal::Ink, 0xFF2E5BC8, 0xFF6FA0F0, 0xFF1F3C8C, 0xFF162A64, star, pal::Orange, 0xFFE0B040, 0xFF9A6A20,
                            0xFFF0F0F4, 0xFFB4B8CC, pal::Skin, 0xFFC89070, 0xFF4A3FA8, 0xFF7068D8, 0xFF2E2870,
                            0xFFC08A52, 0xFF8C5A34, gem, gemHi, pal::CyanD };
    const size_t nk = std::strlen (keys);
    for (int r = 0; r < 26; ++r)
        for (int c = 0; mage[r][c]; ++c)
        {
            if (mage[r][c] == '.') continue;
            for (size_t i = 0; i < nk; ++i)
                if (keys[i] == mage[r][c]) { target.fill (x + c * scale, y + r * scale, scale, scale, cols[i]); break; }
        }
    if (mouth > 0) // mouth opens and closes between the moustache and the beard
    {
        const Colour inner = 0xFF4A1C2A;
        const int my = 17;
        target.fill (x + 10 * scale, y + my * scale, 2 * scale, scale, inner);            // small opening
        if (mouth >= 2)                                                                   // wide open
        {
            target.fill (x + 9 * scale, y + my * scale, 4 * scale, scale, inner);
            target.fill (x + 10 * scale, y + (my + 1) * scale, 2 * scale, scale, 0xFFC8506A); // tongue
        }
    }
}

void QuestUI::drawBard (int x, int y, bool playing, bool talking)
{
    // While talking only the mouth moves: the mage stays perfectly still (no bob, no glow).
    const int phase = (frame / 3) % 4;
    const bool alt = ! talking && playing && (frame / 6) % 2 == 1;
    drawMageSprite (cv, x, y + (alt ? 1 : 0), 1, alt, talking ? phase : 0);
    if (playing && ! talking) // magic sparks around the gem
    {
        const int gx = x + 20, gy = y + 1 + (alt ? 1 : 0);
        const int ph = (frame / 3) % 4;
        const int sx[4] = { -3, 4, -2, 5 }, sy[4] = { 1, -1, -3, 3 };
        cv.set (gx + sx[ph], gy + sy[ph], pal::Flame);
        cv.set (gx + sx[(ph + 2) % 4], gy + sy[(ph + 2) % 4], pal::Cyan);
    }
}

void QuestUI::renderWall (Canvas& target)
{
    std::swap (cv, target);
    drawBackground();
    const int w = cv.w(), h = cv.h();
    // ivy: hanging from the top, creeping along the bottom, climbing the sides
    vineV (2, 0, h / 4, 11);
    vineV (w - 4, 0, h / 3, 17);
    vineV (w / 3, 0, 6 + h / 30, 23);
    vineV (2 * w / 3, 0, 5 + h / 40, 29);
    vineH (4, w / 4, h - 3, 7, 0);
    vineH (w / 2, w - 6, h - 3, 13, 0);
    vineV (4, h - h / 3, h - 3, 41);
    vineV (w - 5, h - h / 4, h - 3, 43);
    ivyClump (4, 4, 4, 1);
    ivyClump (w - 5, 4, 4, 2);
    ivyClump (4, h - 5, 4, 3);
    ivyClump (w - 5, h - 5, 4, 4);
    std::swap (cv, target);
}

void QuestUI::renderLogo (Canvas& target)
{
    std::swap (cv, target);
    const int w = cv.w(), h = cv.h();
    drawBackground();
    // vignette: darker towards the border, like torchlight
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x)
        {
            const int d = std::min (std::min (x, w - 1 - x), std::min (y, h - 1 - y));
            if (d < 10 && kBayer4[y & 3][x & 3] < (10 - d)) cv.set (x, y, pal::Mortar);
        }
    drawWindow (7, 7, w - 14, h - 14);

    // glowing runic circle behind the mage
    const int cx = w / 2, cy = 40;
    for (int y = cy - 26; y <= cy + 26; ++y)
        for (int x = cx - 26; x <= cx + 26; ++x)
        {
            const int d2 = (x - cx) * (x - cx) + (y - cy) * (y - cy);
            if (d2 < 26 * 26 && kBayer4[y & 3][x & 3] < 12 - (d2 * 12) / (26 * 26)) cv.set (x, y, 0xFF22305C);
            if (d2 >= 24 * 24 && d2 < 26 * 26 && ((x + y) & 1) == 0) cv.set (x, y, 0xFF3F5BA0);
        }
    drawMageSprite (cv, cx - 24 + 4, cy - 26, 2, true, 0);

    // sparkles
    auto sparkle = [this] (int x, int y, Colour c)
    {
        cv.set (x, y, c); cv.set (x - 1, y, c); cv.set (x + 1, y, c); cv.set (x, y - 1, c); cv.set (x, y + 1, c);
    };
    sparkle (22, 22, pal::Yellow);
    sparkle (97, 30, pal::Cyan);
    sparkle (20, 52, pal::Cyan);
    sparkle (100, 58, pal::Yellow);
    cv.set (30, 15, pal::Flame); cv.set (90, 16, pal::Flame); cv.set (28, 62, pal::Flame);

    // title
    cv.textOutline (w / 2 - Canvas::textWidth ("CHORD", 2) / 2, 71, "CHORD", pal::Yellow, pal::Ink, 2);
    cv.textOutline (w / 2 - Canvas::textWidth ("QUEST", 2) / 2, 86, "QUEST", pal::Yellow, pal::Ink, 2);
    // little chord / arp motif under the title
    for (int k = 0; k < 7; ++k)
    {
        const int hh = 3 + ((k * 5) % 4);
        cv.fill (w / 2 - 21 + k * 6, 110 - hh, 4, hh, k % 2 ? pal::Cyan : pal::CyanD);
        cv.hline (w / 2 - 21 + k * 6, 110 - hh, 4, pal::BorderHi);
    }
    // ivy around the frame
    vineV (9, 9, 60, 3);
    vineV (w - 10, 9, 76, 5);
    vineH (14, 46, 9, 7, 0);
    vineH (w - 52, w - 14, 9, 21, 0);
    vineH (14, 40, h - 9, 13, 0);
    vineH (w - 46, w - 14, h - 9, 31, 0);
    ivyClump (10, 10, 4, 1);
    ivyClump (w - 11, 10, 4, 2);
    ivyClump (10, h - 11, 4, 3);
    ivyClump (w - 11, h - 11, 4, 4);
    drawTorch (13, 30, 0);
    drawTorch (w - 20, 30, 1);
    std::swap (cv, target);
}

void QuestUI::drawMessageBox (UIHost& host, int x, int y, int w, int h)
{
    drawWindow (x, y, w, h);
    hits.push_back ({ x + 5, y + 5, 30, 34, HitKind::Label, HintMage, 0 });

    const int arpOn = host.getParam (ArpOn) >= 0.5f;
    const int learn = host.getLearnSlot();
    std::string title, l1, l2;
    const bool explain = learn < 0 && hintFor (host, title, l1, l2);

    // ---- what the mage says
    std::string key, line1, line2;
    if (explain)
    {
        key = title + "|" + l1 + "|" + l2;
    }
    else if (learn >= 0)
    {
        line1 = std::string ("Teach me a chord for the ") + pitchClassName (learn) + " key!";
        line2 = "Play it, then release every key.";
        key = line1;
    }
    else if (menu.open)
    {
        line1 = "Choose wisely, adventurer.";
        line2 = "Click outside the list to cancel.";
        key = line1;
    }
    else
    {
        line1 = arpOn ? arpModeFlavour ((int) std::lround (host.getParam (ArpMode)))
                      : bankFlavour ((int) std::lround (host.getParam (Bank)));
        const int lt = host.getLastTrigger();
        if (lt >= 0 && (host.getActiveSlots() & (1u << (lt % 12))))
            line2 = noteName (lt) + " " + glyph::Right + " " + chordNameInKey (host.getSlotChord (lt % 12), (int) std::lround (host.getParam (Key)));
        else
            line2 = kTips[(frame / 180) % 5];
        key = line1;
    }

    if (key != shownMessage) { shownMessage = key; typed = 0; }
    const int total = explain ? (int) (l1.size() + l2.size()) : (int) line1.size();
    if (explain) { if (frame % 2 == 0) typed = std::min (total, typed + 1); }   // calm, readable typing speed
    else         typed = std::min (total, typed + 1);

    // the mage chatters while he is still explaining, then keeps nodding for a moment
    const bool talking = explain && typed < total;
    if (talking) talkFrames = frame;

    // ---- portrait
    cv.rect (x + 5, y + 5, 30, 34, explain ? pal::Yellow : pal::StoneHi);
    cv.rect (x + 6, y + 6, 28, 32, pal::Ink);
    cv.ditherGradient (x + 7, y + 7, 26, 30, 0xFF1D2438, pal::WinDeep);
    const bool playing = host.getHeldNotes() > 0;
    drawBard (x + 8, y + 9, playing, talking);
    if (explain) // speech tail pointing from the mage to the text
    {
        cv.set (x + 36, y + 19, pal::Ink); cv.set (x + 37, y + 18, pal::Ink); cv.set (x + 37, y + 20, pal::Ink);
        cv.set (x + 37, y + 19, pal::Yellow);
        cv.vline (x + 38, y + 17, 5, pal::Ink);
    }

    // ---- text
    const int tx = x + 42;
    cv.text (tx, y + 6, "Mage:", pal::Yellow);
    if (explain)
    {
        cv.textShadow (tx + 34, y + 6, title, pal::Cyan, pal::Ink);
        const int n1 = std::min ((int) l1.size(), typed);
        const int n2 = std::max (0, std::min ((int) l2.size(), typed - (int) l1.size()));
        cv.textShadow (tx, y + 18, l1.substr (0, (size_t) n1), pal::Text, pal::Ink);
        cv.textShadow (tx, y + 30, l2.substr (0, (size_t) n2), pal::Text, pal::Ink);
        if (talking && (frame / 4) % 2 == 0) // text cursor
        {
            const int cx = typed < (int) l1.size() ? tx + n1 * 6 : tx + n2 * 6;
            const int cy = typed < (int) l1.size() ? y + 18 : y + 30;
            cv.fill (cx, cy, 4, 7, pal::Yellow);
        }
    }
    else
    {
        cv.textShadow (tx + 34, y + 6, shownMessage.substr (0, (size_t) typed), pal::Text, pal::Ink);
        cv.text (tx, y + 18, line2, learn >= 0 ? pal::Yellow : pal::Cyan);
        char buf[64];
        std::snprintf (buf, sizeof (buf), "%s %s  %s %s", "CHORDS", host.getParam (ChordOn) >= 0.5f ? "ON" : "OFF",
                       "ARP", arpOn ? "ON" : "OFF");
        cv.text (tx, y + 30, buf, pal::TextDim);
    }

    if (typed >= total && (frame / 10) % 2 == 0)
        cv.text (x + w - 12, y + h - 11, std::string (1, glyph::Down), pal::Yellow);

    // floating notes
    for (auto& s : sparkles)
    {
        const Colour c = s.life > 12 ? pal::Yellow : (s.life > 6 ? pal::Cyan : pal::CyanD);
        cv.text ((int) s.x, (int) s.y, std::string (1, glyph::Note), c);
    }
}

void QuestUI::drawMenu()
{
    if (! menu.open) return;

    // darken everything behind
    for (int y = 0; y < kHeight; ++y)
        for (int x = (y & 1); x < kWidth; x += 2)
            cv.set (x, y, pal::Ink);
    hits.clear();

    // columns
    std::vector<std::pair<int, int>> cols; // [begin, end)
    if (! menu.columnBreaks.empty())
    {
        int b = 0;
        for (int br : menu.columnBreaks) { cols.push_back ({ b, br }); b = br; }
        cols.push_back ({ b, (int) menu.items.size() });
    }
    else
    {
        const int n = (int) menu.items.size();
        const int perCol = n > 12 ? (n + 1) / 2 : n;
        for (int b = 0; b < n; b += perCol) cols.push_back ({ b, std::min (n, b + perCol) });
    }

    int maxTw = 0;
    for (auto& s : menu.items) maxTw = std::max (maxTw, Canvas::textWidth (s));
    for (auto& s : menu.columnTitles) maxTw = std::max (maxTw, Canvas::textWidth (s) - 10);
    const int colW = maxTw + 18;
    int rows = 0;
    for (auto& c : cols) rows = std::max (rows, c.second - c.first);
    const bool titles = ! menu.columnTitles.empty();
    const int itemH = 10;
    const int w = std::max ((int) cols.size() * colW + 14, Canvas::textWidth (menu.title) + 24);
    const int h = 22 + (titles ? 11 : 0) + rows * itemH + 6;
    const int x = (kWidth - w) / 2;
    const int y = std::max (2, (kHeight - h) / 2);

    drawWindow (x, y, w, h);
    cv.textShadow (x + 8, y + 6, menu.title, pal::Yellow, pal::Ink);
    cv.hline (x + 6, y + 16, w - 12, pal::BorderLo);

    const bool blink = (frame / 8) % 2 == 0;
    for (size_t ci = 0; ci < cols.size(); ++ci)
    {
        const int cx = x + 7 + (int) ci * colW;
        int cy = y + 21;
        if (titles && ci < menu.columnTitles.size())
        {
            cv.text (cx + 2, cy, menu.columnTitles[ci], pal::Cyan);
            cy += 11;
        }
        for (int i = cols[ci].first; i < cols[ci].second; ++i)
        {
            const int iy = cy + (i - cols[ci].first) * itemH;
            const bool hv = hotAt (cx, iy - 1, colW - 2, itemH);
            if (hv)
            {
                cv.dither (cx, iy - 1, colW - 4, itemH, pal::WinA, pal::WinB, 12);
                cv.text (cx + 1 + (blink ? 0 : 1), iy, std::string (1, glyph::Right), pal::Yellow);
            }
            const bool isCur = i == menu.current;
            cv.textShadow (cx + 9, iy, menu.items[(size_t) i], isCur ? pal::Yellow : pal::Text, pal::Ink);
            if (isCur && ! hv) cv.text (cx + 1, iy, std::string (1, glyph::Heart), pal::Red);
            hits.push_back ({ cx, iy - 1, colW - 2, itemH, HitKind::MenuItem, -1, i });
        }
    }
    hits.push_back ({ 0, 0, kWidth, kHeight, HitKind::MenuBackdrop, -1, 0 });
}

//==============================================================================
void QuestUI::render (UIHost& host)
{
    ++frame;
    hasHot = false;
    if (dragParam < 0)
        if (const Hit* h = hitAt (hoverX, hoverY))
            if (h->kind != HitKind::MenuBackdrop) { hot = *h; hasHot = true; }
    hits.clear();

    // sparkles: one per new arp step / or while chords are held
    const int step = host.getArpStep();
    if (step >= 0 && step != lastArpStep)
        sparkles.push_back ({ 20.0f + (float) ((step * 5) % 7), 172.0f, 18 });
    else if (step < 0 && host.getHeldNotes() > 0 && frame % 12 == 0)
        sparkles.push_back ({ 20.0f + (float) (frame % 7), 172.0f, 18 });
    lastArpStep = step;
    for (auto& s : sparkles) { s.y -= 0.6f; s.x += ((s.life / 5) % 2 ? 0.3f : -0.3f); --s.life; }
    sparkles.erase (std::remove_if (sparkles.begin(), sparkles.end(), [] (const Sparkle& s) { return s.life <= 0; }), sparkles.end());

    drawBackground();
    drawHeader (host);
    drawChordsPanel (host, 4, 24, 174, 136);
    drawArpPanel (host, 182, 24, 174, 136);
    drawMessageBox (host, 4, 163, 352, 44);
    drawVines();
    drawMenu();
}

//==============================================================================
static std::string upper (std::string t)
{
    for (auto& ch : t) ch = (char) std::toupper ((unsigned char) ch);
    return t;
}

bool QuestUI::hintForId (UIHost& host, int id, std::string& title, std::string& l1, std::string& l2) const
{
    const bool custom = (int) std::lround (host.getParam (Bank)) == BankCustom;
    switch (id)
    {
        case HintChordPanel: title = "CHORDS";   l1 = "This module turns each note you play into"; l2 = "a full chord, mapped on the 12 keys."; return true;
        case HintArpPanel:   title = "ARPEGGIO"; l1 = "This module plays the chord notes one by one,"; l2 = "locked to the tempo of your DAW."; return true;
        case HintRoot:       title = "ROOT";     l1 = "Root note of the chord on the selected key."; l2 = "Editing it switches the bank to Custom."; return true;
        case HintType:       title = "CHORD TYPE"; l1 = "Quality of the chord: Maj, m7, sus4, maj9..."; l2 = "Click the name to open the full list."; return true;
        case HintLearn:      title = "LEARN";    l1 = "Press it, then play a chord on your keyboard."; l2 = "It is saved on the selected key (Custom bank)."; return true;
        case HintKeyboard:   title = "KEYBOARD"; l1 = "Each key holds one chord. White keys are the"; l2 = "7 scale degrees, black keys borrowed chords."; return true;
        case HintMap:        title = "MELODY MAP"; l1 = "Preview of the arp pattern on the current chord."; l2 = "The bright block is the step being played."; return true;
        case HintTempo:      title = "TEMPO";    l1 = "Read from your DAW. The arpeggio follows it,"; l2 = "even when the transport is stopped."; return true;
        case HintMage:       title = "MAGE";     l1 = "Hello, traveller! Point at anything and"; l2 = "I will explain what it does."; return true;
        case ChordOn:        title = "CHORDS ON/OFF"; l1 = "When off, your notes pass through as single"; l2 = "notes instead of being turned into chords."; return true;
        case ArpOn:          title = "ARP ON/OFF";    l1 = "Plays the chord notes one after another,"; l2 = "in time with your DAW tempo."; return true;
        case Bank:
        {
            const int b = (int) std::lround (host.getParam (Bank));
            title = upper (kBankNames[std::clamp (b, 0, kNumBanks - 1)]);
            l1 = bankFlavour (b); l2 = "Click to open the list of chord banks."; return true;
        }
        case Key:
            title = "KEY";
            if (custom) { l1 = "Not used by the Custom bank:"; l2 = "its chords are fixed."; }
            else        { l1 = "Tonic of your song. White keys play the"; l2 = "chords of this key's scale degrees."; }
            return true;
        case Scale:
            title = "SCALE";
            if (custom) { l1 = "Custom chords stay fixed, but the scale still"; l2 = "shapes the passing notes of RPG arp modes."; }
            else        { l1 = "Major, minor or a mode: decides which chord"; l2 = "each white key plays (ii, iii, IV, V...)."; }
            return true;
        case Voicing:   title = "VOICING";    l1 = "How the chord notes are spread out. Smooth"; l2 = "keeps common tones for gentle voice leading."; return true;
        case Inversion: title = "INVERSION";  l1 = "Moves the lowest notes up an octave for a"; l2 = "different chord shape (-3 to +3)."; return true;
        case ChordOct:  title = "CHORD OCTAVE"; l1 = "Shifts every chord up or down by octaves."; l2 = "Range: -2 to +2."; return true;
        case Strum:     title = "STRUM";      l1 = "Delays each chord note a little, like a guitar"; l2 = "or a harp being strummed (0 to 100 ms)."; return true;
        case ArpMode:
        {
            const int m = (int) std::lround (host.getParam (ArpMode));
            title = upper (kArpModeNames[std::clamp (m, 0, kNumArpModes - 1)]);
            l1 = arpModeFlavour (m);
            l2 = m >= kFirstRpgMode ? "RPG Melody: a real tune. Click for others." : "Classic pattern. Click for other modes.";
            return true;
        }
        case Rate:      title = "RATE";       l1 = "Speed of the arpeggio, locked to your DAW"; l2 = "tempo. 1/16 means four notes per beat."; return true;
        case ArpOct:    title = "ARP OCTAVES"; l1 = "How many octaves the arpeggio climbs"; l2 = "before it starts over (1 to 4)."; return true;
        case Gate:      title = "GATE";       l1 = "Length of each arp note. Low is short and"; l2 = "punchy, high is smooth and connected."; return true;
        case Swing:     title = "SWING";      l1 = "Delays every second step to give the"; l2 = "arpeggio a bouncy, shuffled groove."; return true;
        default: return false;
    }
}

bool QuestUI::hintFor (UIHost& host, std::string& title, std::string& l1, std::string& l2) const
{
    if (! hasHot) return false;

    if (menu.open)
    {
        if (hot.kind != HitKind::MenuItem) return false;
        const int i = hot.value;
        if (menu.param == Bank)
        {
            title = upper (kBankNames[std::clamp (i, 0, kNumBanks - 1)]);
            l1 = bankFlavour (i); l2 = "Click to pick this bank."; return true;
        }
        if (menu.param == ArpMode)
        {
            title = upper (kArpModeNames[std::clamp (i, 0, kNumArpModes - 1)]);
            l1 = arpModeFlavour (i);
            l2 = i >= kFirstRpgMode ? "RPG Melody: a real tune on your chord." : "Classic arpeggio pattern.";
            return true;
        }
        if (menu.param == -10)
        {
            title = "CHORD TYPE";
            l1 = "Replaces the chord on the selected key"; l2 = "(the bank switches to Custom)."; return true;
        }
        if (menu.param == -11)
        {
            title = "ROOT";
            l1 = "Moves the chord of the selected key"; l2 = "to this root note."; return true;
        }
        const int cnt = (int) menu.items.size();
        (void) cnt;
        return false;
    }

    int id = -1;
    switch (hot.kind)
    {
        case HitKind::SlotKey:      id = HintKeyboard; break;
        case HitKind::SlotRoot:
        case HitKind::SlotRootMenu: id = HintRoot; break;
        case HitKind::SlotType:
        case HitKind::SlotTypeMenu: id = HintType; break;
        case HitKind::Learn:        id = HintLearn; break;
        case HitKind::Label:
        case HitKind::StepParam:
        case HitKind::MenuParam:
        case HitKind::Bar:
        case HitKind::Toggle:       id = hot.param; break;
        default: break;
    }
    return id >= 0 && hintForId (host, id, title, l1, l2);
}

const QuestUI::Hit* QuestUI::hitAt (int x, int y) const
{
    for (const auto& h : hits)
        if (h.contains (x, y)) return &h;
    return nullptr;
}

void QuestUI::stepParam (UIHost& host, int param, int dir)
{
    if (param < 0) return;
    const auto& info = paramInfo (param);
    const float v = host.getParam (param);
    float nv = v;
    switch (info.type)
    {
        case ParamType::Choice:
        {
            const int n = info.numChoices;
            nv = (float) ((((int) std::lround (v) + dir) % n + n) % n);
            break;
        }
        case ParamType::Int:
            nv = std::clamp ((float) std::lround (v) + (float) dir, info.minValue, info.maxValue);
            break;
        case ParamType::Bool:
            nv = v >= 0.5f ? 0.0f : 1.0f;
            break;
        case ParamType::Float:
            nv = std::clamp (v + (float) dir, info.minValue, info.maxValue);
            break;
    }
    host.setParam (param, nv);
}

void QuestUI::openMenu (UIHost& host, int param)
{
    const auto& info = paramInfo (param);
    if (info.type != ParamType::Choice) { stepParam (host, param, 1); return; }
    menu = Menu();
    menu.open = true;
    menu.param = param;
    for (int k = 0; k < info.numChoices; ++k) menu.items.push_back (info.choices[k]);
    menu.current = (int) std::lround (host.getParam (param));
    std::string t = info.name;
    for (auto& ch : t) ch = (char) std::toupper ((unsigned char) ch);
    menu.title = "CHOOSE " + t;
    if (param == ArpMode)
    {
        menu.columnBreaks = { kFirstRpgMode };
        menu.columnTitles = { "CLASSIC", "RPG MELODY" };
        menu.title = "CHOOSE ARP MODE";
    }
}

void QuestUI::openSlotMenu (UIHost& host, bool root)
{
    menu = Menu();
    menu.open = true;
    const Chord c = host.getSlotChord (selectedSlot);
    int r = selectedSlot, qi = 0, bass = 0;
    analyseChord (c, r, qi, bass);
    if (root)
    {
        menu.param = -11;
        for (int k = 0; k < 12; ++k) menu.items.push_back (pitchClassName (k));
        menu.current = r;
        menu.title = std::string ("ROOT FOR KEY ") + pitchClassName (selectedSlot);
    }
    else
    {
        menu.param = -10;
        for (const auto& q : chordQualities()) menu.items.push_back (q.name[0] ? q.name : "Maj");
        menu.current = qi;
        menu.title = std::string ("CHORD TYPE FOR KEY ") + pitchClassName (selectedSlot);
    }
}

void QuestUI::applyMenu (UIHost& host, int index)
{
    if (menu.param >= 0) host.setParam (menu.param, (float) index);
    else if (menu.param == -10) setSlotTypeIndex (host, index);
    else if (menu.param == -11) setSlotRootPc (host, index);
    menu.open = false;
}

void QuestUI::editSlotRoot (UIHost& host, int dir)
{
    Chord c = host.getSlotChord (selectedSlot);
    if (c.n == 0) c = makeChord (selectedSlot, 0);
    for (int k = 0; k < c.n; ++k) c.notes[(size_t) k] += dir;
    int shift = 0;
    int newLowest = c.notes[0];
    for (int k = 0; k < c.n; ++k) newLowest = std::min (newLowest, c.notes[(size_t) k]);
    if (newLowest < 0) shift = 12;
    else if (newLowest >= 12) shift = -12;
    for (int k = 0; k < c.n; ++k) c.notes[(size_t) k] += shift;
    host.setSlotChord (selectedSlot, c);
}

void QuestUI::setSlotTypeIndex (UIHost& host, int newQi)
{
    const Chord c = host.getSlotChord (selectedSlot);
    int root = selectedSlot, qi = 0, bass = 0;
    if (! analyseChord (c, root, qi, bass)) root = selectedSlot;
    host.setSlotChord (selectedSlot, makeChord (root, newQi));
}

void QuestUI::editSlotType (UIHost& host, int dir)
{
    const Chord c = host.getSlotChord (selectedSlot);
    int root = selectedSlot, qi = 0, bass = 0;
    const bool known = analyseChord (c, root, qi, bass);
    const int n = (int) chordQualities().size();
    const int nq = known ? ((qi + dir) % n + n) % n : 0;
    if (! known) root = selectedSlot;
    host.setSlotChord (selectedSlot, makeChord (root, nq));
}

void QuestUI::setSlotRootPc (UIHost& host, int pc)
{
    const Chord c = host.getSlotChord (selectedSlot);
    int root = selectedSlot, qi = 0, bass = 0;
    if (! analyseChord (c, root, qi, bass)) qi = 0;
    host.setSlotChord (selectedSlot, makeChord (pc, qi));
}

void QuestUI::setBarFromX (UIHost& host, const Hit& h, int x)
{
    const auto& info = paramInfo (h.param);
    const float norm = std::clamp ((float) (x - (h.x + 3)) / (float) std::max (1, h.w - 6), 0.0f, 1.0f);
    float v = info.minValue + norm * (info.maxValue - info.minValue);
    v = std::round (v);
    host.setParam (h.param, v);
}

void QuestUI::mouseMove (int x, int y)
{
    hoverX = x;
    hoverY = y;
}

void QuestUI::mouseDown (UIHost& host, int x, int y)
{
    hoverX = x; hoverY = y;
    const Hit* hp = hitAt (x, y);
    if (menu.open)
    {
        if (hp && hp->kind == HitKind::MenuItem) applyMenu (host, hp->value);
        else menu.open = false;
        return;
    }
    if (! hp) return;
    const Hit h = *hp;
    switch (h.kind)
    {
        case HitKind::StepParam:   stepParam (host, h.param, h.value); break;
        case HitKind::MenuParam:   openMenu (host, h.param); break;
        case HitKind::Bar:
            dragParam = h.param;
            dragHit = h;
            host.beginGesture (h.param);
            setBarFromX (host, h, x);
            break;
        case HitKind::Toggle:      host.setParam (h.param, host.getParam (h.param) >= 0.5f ? 0.0f : 1.0f); break;
        case HitKind::SlotKey:
            selectedSlot = h.value;
            if (host.getLearnSlot() >= 0) host.setLearnSlot (selectedSlot);
            break;
        case HitKind::SlotRoot:    editSlotRoot (host, h.value); break;
        case HitKind::SlotType:    editSlotType (host, h.value); break;
        case HitKind::SlotTypeMenu: openSlotMenu (host, false); break;
        case HitKind::SlotRootMenu: openSlotMenu (host, true); break;
        case HitKind::Learn:
            host.setLearnSlot (host.getLearnSlot() >= 0 ? -1 : selectedSlot);
            break;
        case HitKind::MenuItem:
        case HitKind::MenuBackdrop:
        case HitKind::Label:
            break;
    }
}

void QuestUI::mouseDrag (UIHost& host, int x, int y)
{
    hoverX = x; hoverY = y;
    if (dragParam >= 0) setBarFromX (host, dragHit, x);
}

void QuestUI::mouseUp (UIHost& host, int, int)
{
    if (dragParam >= 0) host.endGesture (dragParam);
    dragParam = -1;
}

void QuestUI::mouseDoubleClick (UIHost& host, int x, int y)
{
    if (menu.open) return;
    const Hit* h = hitAt (x, y);
    if (h && h->kind == HitKind::Bar)
        host.setParam (h->param, paramInfo (h->param).defaultValue);
}

void QuestUI::mouseWheel (UIHost& host, int x, int y, float delta)
{
    if (menu.open || delta == 0.0f) return;
    const Hit* h = hitAt (x, y);
    if (! h) return;
    const int dir = delta > 0 ? 1 : -1;
    switch (h->kind)
    {
        case HitKind::StepParam:
        case HitKind::MenuParam: stepParam (host, h->param, dir); break;
        case HitKind::Bar:       stepParam (host, h->param, dir * 2); break;
        case HitKind::SlotRoot:
        case HitKind::SlotRootMenu: editSlotRoot (host, dir); break;
        case HitKind::SlotType:
        case HitKind::SlotTypeMenu: editSlotType (host, dir); break;
        case HitKind::SlotKey:   selectedSlot = ((selectedSlot - dir) % 12 + 12) % 12; break;
        default: break;
    }
}

} // namespace cq
