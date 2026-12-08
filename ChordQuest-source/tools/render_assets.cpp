// Renders the Gumroad / website marketing images from the real plugin UI code.
// Usage: render_assets <outdir>
//   logo_600.png, logo_1200.png     square logo
//   cover_1280x720.png              product cover
//   shot_1..7_*.png                 1280x720 screenshots with a caption
#include "preview_common.h"

#include <functional>

using namespace cq;

static void blit (Canvas& dst, const Canvas& src, int ox, int oy)
{
    for (int y = 0; y < src.h(); ++y)
        for (int x = 0; x < src.w(); ++x)
            dst.set (ox + x, oy + y, src.get (x, y));
}

// Native 427x240 canvas, shown at x3 and cropped to exactly 1280x720.
static void shot (const std::string& dir, const char* file, const char* caption, QuestUI& ui, FakeHost& host,
                  const std::function<void()>& after = {})
{
    ui.render (host);
    for (int k = 0; k < 2; ++k) ui.render (host);
    if (after) after();

    Canvas big (427, 240);
    QuestUI wallPainter;
    wallPainter.renderWall (big);

    const int ox = (427 - QuestUI::kWidth) / 2, oy = 15;
    // soft shadow + ink outline around the screenshot
    for (int y = oy + 2; y < oy + QuestUI::kHeight + 4; ++y)
        for (int x = ox + 2; x < ox + QuestUI::kWidth + 4; ++x)
            if ((x + y) % 2 == 0) big.set (x, y, pal::Mortar);
    big.rect (ox - 1, oy - 1, QuestUI::kWidth + 2, QuestUI::kHeight + 2, pal::Ink);
    blit (big, ui.canvas(), ox, oy);

    const std::string cap = caption;
    big.textOutline ((427 - Canvas::textWidth (cap)) / 2, 4, cap, pal::Yellow, pal::Ink);
    const std::string tag = "CHORD QUEST  -  MIDI CHORD & ARPEGGIO VST3";
    big.textOutline ((427 - Canvas::textWidth (tag)) / 2, 229, tag, pal::Text, pal::Ink);
    writePng (dir + "/" + file, big, 3, 1280, 720);
}

int main (int argc, char** argv)
{
    initCrc();
    const std::string dir = argc > 1 ? argv[1] : ".";

    // ---------------------------------------------------------------- logo
    {
        QuestUI ui;
        Canvas logo (120, 120);
        ui.renderLogo (logo);
        writePng (dir + "/logo_600.png", logo, 5);
        writePng (dir + "/logo_1200.png", logo, 10);
    }

    // ---------------------------------------------------------------- cover
    {
        FakeHost h; QuestUI ui;
        h.p[ArpOn] = 1; h.p[ArpMode] = 9; h.p[ArpOct] = 2; h.active = 1u << 7; h.lastTrig = 67; h.held = 3;
        ui.selectedSlot = 7;
        for (int k = 0; k < 60; ++k) { h.arpStep = k / 4; ui.render (h); }

        Canvas c (640, 360);
        QuestUI wall;
        wall.renderWall (c);
        // title
        const std::string title = "CHORD QUEST";
        c.textOutline ((640 - Canvas::textWidth (title, 5)) / 2, 14, title, pal::Yellow, pal::Ink, 5);
        const std::string sub = "RPG-STYLE MIDI CHORD & ARPEGGIO GENERATOR";
        c.textOutline ((640 - Canvas::textWidth (sub, 1)) / 2, 62, sub, pal::Text, pal::Ink);
        const std::string fmt = "VST3  -  WINDOWS & MAC";
        c.textOutline ((640 - Canvas::textWidth (fmt, 1)) / 2, 74, fmt, pal::Cyan, pal::Ink);

        const int ox = 140, oy = 98;
        for (int y = oy + 3; y < oy + 213; ++y)
            for (int x = ox + 3; x < ox + 363; ++x)
                if ((x + y) % 2 == 0) c.set (x, y, pal::Mortar);
        c.rect (ox - 1, oy - 1, 362, 212, pal::Ink);
        blit (c, ui.canvas(), ox, oy);

        // the mage on the left, features on the right
        QuestUI::drawMageSprite (c, 22, 170, 4, true, 0);
        const char* feats[] = { "15 CHORD BANKS", "19 ARP MODES", "10 RPG MELODIES", "KEY & SCALE AWARE",
                                "LEARN YOUR OWN", "SYNCED TO DAW" };
        for (int k = 0; k < 6; ++k)
        {
            const int fy = 118 + k * 20;
            c.fill (506, fy - 3, 128, 15, pal::Ink);
            c.fill (507, fy - 2, 126, 13, pal::WinA);
            c.hline (507, fy - 2, 126, pal::BorderMid);
            c.text (511, fy + 1, std::string (1, glyph::Right), pal::Yellow);
            c.textShadow (519, fy + 1, feats[k], pal::Text, pal::Ink);
        }
        const std::string foot = "THE MAGE EXPLAINS EVERY BUTTON";
        c.textOutline ((640 - Canvas::textWidth (foot)) / 2, 333, foot, pal::Yellow, pal::Ink);
        writePng (dir + "/cover_1280x720.png", c, 2);
    }

    // ---------------------------------------------------------------- screenshots
    {   // 1. chords
        FakeHost h; QuestUI ui;
        h.active = 1u << 0; h.lastTrig = 60; h.held = 4; ui.selectedSlot = 0;
        shot (dir, "shot_1_chords.png", "TURN EVERY NOTE INTO A FULL CHORD", ui, h);
    }
    {   // 2. RPG arpeggio
        FakeHost h; QuestUI ui;
        h.p[ArpOn] = 1; h.p[ArpMode] = 9; h.p[ArpOct] = 2; h.p[Bank] = BankMysticForest;
        h.active = 1u << 7; h.lastTrig = 67; h.held = 1; ui.selectedSlot = 7;
        for (int k = 0; k < 20; ++k) { h.arpStep = 6; ui.render (h); }
        shot (dir, "shot_2_rpg_arp.png", "RPG MELODY ARPEGGIOS, SYNCED TO YOUR DAW", ui, h);
    }
    {   // 3. banks
        FakeHost h; QuestUI ui;
        ui.render (h);
        ui.mouseDown (h, 90, 47); ui.mouseUp (h, 90, 47);
        ui.mouseMove (150, 70);
        for (int k = 0; k < 10; ++k) ui.render (h);
        shot (dir, "shot_3_banks.png", "15 CHORD BANKS, FROM SCALE TO HAUNTED MANOR", ui, h);
    }
    {   // 4. arp modes
        FakeHost h; QuestUI ui;
        h.p[ArpOn] = 1;
        ui.render (h);
        ui.mouseDown (h, 250, 46); ui.mouseUp (h, 250, 46);
        ui.mouseMove (200, 104);
        for (int k = 0; k < 10; ++k) ui.render (h);
        shot (dir, "shot_4_arp_modes.png", "9 CLASSIC + 10 RPG MELODY ARP MODES", ui, h);
    }
    {   // 5. the mage explains (mouth wide open)
        FakeHost h; QuestUI ui;
        h.p[ArpOn] = 1; h.p[ArpMode] = 11;
        ui.render (h);
        ui.mouseMove (250, 46);
        for (int k = 0; k < 100; ++k) ui.render (h);   // first line fully typed, second one in progress
        shot (dir, "shot_5_mage_explains.png", "HOVER ANYTHING: THE MAGE EXPLAINS IT", ui, h,
              [&] { while (((ui.frameCount () / 3) % 4) != 2) ui.render (h); });   // mouth wide open
    }
    {   // 6. learn
        FakeHost h; QuestUI ui;
        h.p[Bank] = BankCustom; h.learn = 4; ui.selectedSlot = 4;
        for (int k = 0; k < 41; ++k) ui.render (h);
        shot (dir, "shot_6_learn.png", "LEARN YOUR OWN CHORDS FROM YOUR KEYBOARD", ui, h);
    }
    {   // 7. key & scale
        FakeHost h; QuestUI ui;
        h.p[Key] = 2; h.p[Scale] = 1; h.p[Bank] = BankHauntedManor;
        h.active = 1u << 5; h.lastTrig = 65; h.held = 4; ui.selectedSlot = 5;
        shot (dir, "shot_7_key_scale.png", "PICK A KEY AND SCALE: EVERY CHORD FOLLOWS", ui, h);
    }

    std::printf ("ok\n");
    return 0;
}
