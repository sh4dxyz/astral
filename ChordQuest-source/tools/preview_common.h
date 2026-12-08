// Shared by render_preview.cpp and render_assets.cpp: fake plugin host + minimal PNG writer.
#pragma once
#include "../Source/core/Engine.h"
#include "../Source/ui/QuestUI.h"

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

using namespace cq;

struct FakeHost : UIHost
{
    ParamValues p = ParamValues::defaults();
    CustomBank custom = defaultCustomBank();
    int learn = -1;
    uint32_t active = 0;
    int arpStep = -1;
    int lastTrig = -1;
    int held = 0;

    float getParam (int i) const override { return p[i]; }
    void setParam (int i, float v) override { p[i] = v; }
    void beginGesture (int) override {}
    void endGesture (int) override {}
    Chord getSlotChord (int pc) const override { return slotChord (p.i (Bank), p.i (Key), p.i (Scale), pc, custom); }
    void setSlotChord (int pc, const Chord& c) override
    {
        if (p.i (Bank) != BankCustom)
        {
            for (int k = 0; k < 12; ++k) custom[(size_t) k] = getSlotChord (k);
            p[Bank] = BankCustom;
        }
        custom[(size_t) pc] = c;
    }
    void setLearnSlot (int s) override { learn = s; }
    int getLearnSlot() const override { return learn; }
    uint32_t getActiveSlots() const override { return active; }
    int getArpStep() const override { return arpStep; }
    int getLastTrigger() const override { return lastTrig; }
    int getHeldNotes() const override { return held; }
    double getBpm() const override { return 128.0; }
};

// --- minimal PNG writer (stored deflate blocks) ---
static uint32_t crcTable[256];
static void initCrc()
{
    for (uint32_t n = 0; n < 256; ++n)
    {
        uint32_t c = n;
        for (int k = 0; k < 8; ++k) c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
        crcTable[n] = c;
    }
}
static uint32_t crc (const unsigned char* b, size_t n, uint32_t c = 0xFFFFFFFFu)
{
    for (size_t i = 0; i < n; ++i) c = crcTable[(c ^ b[i]) & 0xFF] ^ (c >> 8);
    return c;
}
static void be32 (std::vector<unsigned char>& v, uint32_t x)
{
    v.push_back ((unsigned char) (x >> 24)); v.push_back ((unsigned char) (x >> 16));
    v.push_back ((unsigned char) (x >> 8));  v.push_back ((unsigned char) x);
}
static void chunk (std::vector<unsigned char>& out, const char* type, const std::vector<unsigned char>& data)
{
    be32 (out, (uint32_t) data.size());
    std::vector<unsigned char> td (type, type + 4);
    td.insert (td.end(), data.begin(), data.end());
    out.insert (out.end(), td.begin(), td.end());
    be32 (out, crc (td.data(), td.size()) ^ 0xFFFFFFFFu);
}
static bool writePng (const std::string& path, const Canvas& cv, int scale, int cropW = 0, int cropH = 0)
{
    const int W = cropW > 0 ? cropW : cv.w() * scale, H = cropH > 0 ? cropH : cv.h() * scale;
    std::vector<unsigned char> raw;
    for (int y = 0; y < H; ++y)
    {
        raw.push_back (0);
        for (int x = 0; x < W; ++x)
        {
            const uint32_t c = cv.get (x / scale, y / scale);
            raw.push_back ((unsigned char) (c >> 16)); raw.push_back ((unsigned char) (c >> 8)); raw.push_back ((unsigned char) c);
        }
    }
    std::vector<unsigned char> z { 0x78, 0x01 };
    uint32_t a = 1, b = 0;
    for (unsigned char ch : raw) { a = (a + ch) % 65521; b = (b + a) % 65521; }
    size_t pos = 0;
    while (pos < raw.size())
    {
        const size_t len = std::min<size_t> (65535, raw.size() - pos);
        z.push_back (pos + len == raw.size() ? 1 : 0);
        z.push_back ((unsigned char) (len & 0xFF)); z.push_back ((unsigned char) (len >> 8));
        z.push_back ((unsigned char) (~len & 0xFF)); z.push_back ((unsigned char) ((~len >> 8) & 0xFF));
        z.insert (z.end(), raw.begin() + (long) pos, raw.begin() + (long) (pos + len));
        pos += len;
    }
    be32 (z, (b << 16) | a);

    std::vector<unsigned char> png { 0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A };
    std::vector<unsigned char> ihdr;
    be32 (ihdr, (uint32_t) W); be32 (ihdr, (uint32_t) H);
    ihdr.insert (ihdr.end(), { 8, 2, 0, 0, 0 });
    chunk (png, "IHDR", ihdr);
    chunk (png, "IDAT", z);
    chunk (png, "IEND", {});
    FILE* f = std::fopen (path.c_str(), "wb");
    if (! f) return false;
    std::fwrite (png.data(), 1, png.size(), f);
    std::fclose (f);
    return true;
}

