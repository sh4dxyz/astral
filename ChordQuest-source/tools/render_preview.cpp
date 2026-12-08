// Renders the Chord Quest UI to PNG files without any plugin host (design checks / docs).
// Usage: render_preview <outdir>
#include "preview_common.h"

int main (int argc, char** argv)
{
    initCrc();
    const std::string dir = argc > 1 ? argv[1] : ".";

    {   // 1. idle, chords mode
        FakeHost h; QuestUI ui;
        for (int k = 0; k < 40; ++k) ui.render (h);
        writePng (dir + "/ui_idle.png", ui.canvas(), 2);
    }
    {   // 2. playing: arp on, RPG mode, a chord held, hover on a value
        FakeHost h; QuestUI ui;
        h.p[ArpOn] = 1; h.p[ArpMode] = 9; h.p[ArpOct] = 2; h.active = 1u << 7; h.lastTrig = 67; h.held = 1;
        ui.selectedSlot = 7;
        ui.mouseMove (110, 25);
        for (int k = 0; k < 60; ++k) { h.arpStep = k / 4; ui.render (h); }
        writePng (dir + "/ui_playing.png", ui.canvas(), 2);
    }
    {   // 3. arp mode menu open
        FakeHost h; QuestUI ui;
        h.p[ArpOn] = 1;
        ui.render (h);
        ui.mouseDown (h, 250, 45); // MODE value
        ui.mouseUp (h, 250, 45);
        ui.mouseMove (200, 100);
        for (int k = 0; k < 30; ++k) ui.render (h);
        writePng (dir + "/ui_menu.png", ui.canvas(), 2);
    }
    {   // 4. learn armed, custom bank
        FakeHost h; QuestUI ui;
        h.p[Bank] = BankCustom; h.learn = 4; ui.selectedSlot = 4;
        for (int k = 0; k < 41; ++k) ui.render (h);
        writePng (dir + "/ui_learn.png", ui.canvas(), 2);
    }
    {   // 5. hovering a black key + bank menu
        FakeHost h; QuestUI ui;
        ui.render (h); ui.mouseMove (37, 75); ui.render (h); ui.render (h);
        writePng (dir + "/ui_hover_black.png", ui.canvas(), 2);
        ui.mouseDown (h, 90, 47); ui.mouseUp (h, 90, 47); ui.mouseMove (150, 90);
        for (int k = 0; k < 3; ++k) ui.render (h);
        writePng (dir + "/ui_bank_menu.png", ui.canvas(), 2);
    }
    {   // 6. the mage explains what is under the mouse (talking loop, mid-sentence and finished)
        FakeHost h; QuestUI ui;
        ui.render (h);
        ui.mouseMove (14, 47);                       // BANK label
        for (int k = 0; k < 30; ++k) ui.render (h);  // ~15 chars typed
        writePng (dir + "/ui_talk_a.png", ui.canvas(), 2);
        for (int k = 0; k < 3; ++k) ui.render (h);
        writePng (dir + "/ui_talk_b.png", ui.canvas(), 2);
        for (int k = 0; k < 3; ++k) ui.render (h);
        writePng (dir + "/ui_talk_c.png", ui.canvas(), 2);
        for (int k = 0; k < 200; ++k) ui.render (h);
        writePng (dir + "/ui_talk_done.png", ui.canvas(), 2);
        h.p[ArpOn] = 1;
        ui.mouseMove (250, 46);                      // ARP MODE value
        for (int k = 0; k < 90; ++k) ui.render (h);
        writePng (dir + "/ui_talk_mode.png", ui.canvas(), 2);
    }
    std::printf ("ok\n");
    return 0;
}
