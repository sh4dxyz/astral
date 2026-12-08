// Chord Quest - the pixel-art user interface (framework independent).
// The JUCE editor only blits the canvas and forwards mouse events (divided by the zoom).
#pragma once

#include "PixelCanvas.h"
#include "../core/Theory.h"

#include <string>
#include <vector>

namespace cq
{

// What the UI needs from the plugin.
struct UIHost
{
    virtual ~UIHost() = default;
    virtual float getParam (int index) const = 0;          // plain value
    virtual void setParam (int index, float plainValue) = 0;
    virtual void beginGesture (int index) = 0;
    virtual void endGesture (int index) = 0;

    virtual Chord getSlotChord (int pc) const = 0;           // chord of the current bank
    virtual void setSlotChord (int pc, const Chord& c) = 0;  // edits the Custom bank (switching to it)

    virtual void setLearnSlot (int slot) = 0;                // -1 = off
    virtual int getLearnSlot() const = 0;

    virtual uint32_t getActiveSlots() const = 0;
    virtual int getArpStep() const = 0;
    virtual int getLastTrigger() const = 0;
    virtual int getHeldNotes() const = 0;
    virtual double getBpm() const = 0;
};

// Ids for hover explanations that are not plain parameters (parameter ids are < 100).
enum HintId : int { HintChordPanel = 100, HintArpPanel, HintRoot, HintType, HintMap, HintTempo, HintMage, HintKeyboard, HintLearn };

class QuestUI
{
public:
    static constexpr int kWidth = 360;
    static constexpr int kHeight = 210;

    QuestUI();

    void render (UIHost& host);
    const Canvas& canvas() const { return cv; }
    int frameCount() const { return frame; }

    // --- marketing assets (tools/render_assets.cpp): the same dungeon skin on any canvas size
    // mouth: 0 closed, 1 small, 2 wide open
    static void drawMageSprite (Canvas& target, int x, int y, int scale, bool glow, int mouth);
    void renderWall (Canvas& target);   // brick wall + ivy garlands on the edges
    void renderLogo (Canvas& target);   // square logo (designed for 120x120)

    void mouseMove (int x, int y);
    void mouseDown (UIHost& host, int x, int y);
    void mouseDrag (UIHost& host, int x, int y);
    void mouseUp (UIHost& host, int x, int y);
    void mouseDoubleClick (UIHost& host, int x, int y);
    void mouseWheel (UIHost& host, int x, int y, float delta);
    void mouseExit() { hoverX = hoverY = -100; }

    int selectedSlot = 0;

private:
    enum class HitKind { StepParam, MenuParam, Bar, Toggle, SlotKey, SlotRoot, SlotType, SlotTypeMenu,
                         SlotRootMenu, Learn, MenuItem, MenuBackdrop, Label };

    struct Hit
    {
        int x, y, w, h;
        HitKind kind;
        int param = -1;
        int value = 0;   // step direction, item index, slot ...
        bool contains (int px, int py) const { return px >= x && py >= y && px < x + w && py < y + h; }
    };

    struct Menu
    {
        bool open = false;
        int param = -1;          // parameter, or -10 = slot type, -11 = slot root
        std::string title;
        std::vector<std::string> items;
        std::vector<int> columnBreaks; // item indices where a new column starts
        std::vector<std::string> columnTitles;
        int current = 0;
    };

    // drawing helpers
    void drawBackground();
    void drawHeader (UIHost& host);
    void drawWindow (int x, int y, int w, int h);
    void drawChordsPanel (UIHost& host, int x, int y, int w, int h);
    void drawArpPanel (UIHost& host, int x, int y, int w, int h);
    void drawMessageBox (UIHost& host, int x, int y, int w, int h);
    void drawMenu();
    void drawVines();
    void vineH (int x0, int x1, int y, uint32_t seed, int leafDir);
    void vineV (int x, int y0, int y1, uint32_t seed);
    void leaf (int x, int y, int dir, uint32_t seed);
    void ivyClump (int cx, int cy, int r, uint32_t seed);
    void drawTorch (int x, int y, uint32_t seed);
    void drawLabel (int x, int y, const char* s, int hintId = -1);
    int  drawSelector (UIHost& host, int x, int y, int fieldW, int param, const std::string& value, bool menu, bool dim = false);
    void drawBar (UIHost& host, int x, int y, int w, int param, const std::string& valueText);
    void drawToggle (UIHost& host, int x, int y, int param);
    void drawKeyboard (UIHost& host, int x, int y);
    void drawBard (int x, int y, bool playing, bool talking);

    std::string paramText (UIHost& host, int param) const;
    // The "hot" widget is the one the last hit-test found under the mouse: highlight == click target.
    bool hotAt (int x, int y, int w, int h) const { return hasHot && hot.x == x && hot.y == y && hot.w == w && hot.h == h; }
    // Speech of the mage for whatever is under the mouse. Returns false when there is nothing to explain.
    bool hintFor (UIHost& host, std::string& title, std::string& l1, std::string& l2) const;
    bool hintForId (UIHost& host, int id, std::string& title, std::string& l1, std::string& l2) const;

    void stepParam (UIHost& host, int param, int dir);
    void openMenu (UIHost& host, int param);
    void openSlotMenu (UIHost& host, bool root);
    void applyMenu (UIHost& host, int index);
    void editSlotRoot (UIHost& host, int dir);
    void editSlotType (UIHost& host, int dir);
    void setSlotTypeIndex (UIHost& host, int qi);
    void setSlotRootPc (UIHost& host, int pc);
    void setBarFromX (UIHost& host, const Hit& h, int x);
    const Hit* hitAt (int x, int y) const;

    Canvas cv { kWidth, kHeight };
    std::vector<Hit> hits;
    Hit hot {};
    bool hasHot = false;
    Menu menu;
    int hoverX = -100, hoverY = -100;
    int frame = 0;
    int dragParam = -1;
    Hit dragHit {};

    // message box typing effect
    std::string shownMessage;
    int typed = 0;
    int talkFrames = 0;

    struct Sparkle { float x, y; int life; };
    std::vector<Sparkle> sparkles;
    int lastArpStep = -1;
};

} // namespace cq
