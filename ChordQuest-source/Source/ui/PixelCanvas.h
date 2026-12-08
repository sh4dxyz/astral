// Chord Quest - tiny software pixel renderer (framework independent).
// Everything is drawn at a low "native" resolution, then scaled up with nearest-neighbour.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace cq
{

using Colour = uint32_t; // 0xAARRGGBB

namespace pal
{
    constexpr Colour Ink       = 0xFF14141E;
    constexpr Colour GrayL     = 0xFFA9A9B1;
    constexpr Colour GrayM     = 0xFF8E8E98;
    constexpr Colour GrayD     = 0xFF72727C;
    constexpr Colour GrayDD    = 0xFF5A5A64;
    constexpr Colour WinA      = 0xFF1A1C24;
    constexpr Colour WinB      = 0xFF282C38;
    constexpr Colour WinDeep   = 0xFF0F1116;
    constexpr Colour BorderHi  = 0xFFF0F0F8;
    constexpr Colour BorderMid = 0xFF9498A8;
    constexpr Colour BorderLo  = 0xFF474C5C;
    constexpr Colour Text      = 0xFFF4F4FA;
    constexpr Colour TextDim   = 0xFFA6AABC;
    constexpr Colour Yellow    = 0xFFF8D860;
    constexpr Colour Orange    = 0xFFE89A3C;
    constexpr Colour Cyan      = 0xFF70D8F8;
    constexpr Colour CyanD     = 0xFF3A8CC0;
    constexpr Colour Green     = 0xFF78D878;
    constexpr Colour GreenD    = 0xFF3C8C4C;
    constexpr Colour Red       = 0xFFF06060;
    constexpr Colour RedD      = 0xFF9C3040;
    constexpr Colour Skin      = 0xFFF4C8A0;
    constexpr Colour Brown     = 0xFF8C5A34;
    // dungeon stone & vines
    constexpr Colour StoneHi   = 0xFFB2B2BA;
    constexpr Colour Stone1    = 0xFF8E8E98;
    constexpr Colour Stone2    = 0xFF7C7C86;
    constexpr Colour Stone3    = 0xFF6C6C76;
    constexpr Colour StoneLo   = 0xFF51515B;
    constexpr Colour Mortar    = 0xFF2F2F37;
    constexpr Colour Moss      = 0xFF55743C;
    constexpr Colour MossD     = 0xFF3A5030;
    constexpr Colour VineD     = 0xFF1D4426;
    constexpr Colour Vine      = 0xFF2F6B37;
    constexpr Colour Leaf      = 0xFF4C9A44;
    constexpr Colour LeafL     = 0xFF8ACB62;
    constexpr Colour Flame     = 0xFFFFF2A8;
    constexpr Colour Pink      = 0xFFE87AA0;
}

// Special glyphs available in the font
namespace glyph
{
    constexpr char Left  = '\x01';
    constexpr char Right = '\x02';
    constexpr char Down  = '\x03';
    constexpr char Note  = '\x04';
    constexpr char Heart = '\x05';
}

class Canvas
{
public:
    Canvas (int w, int h) : width (w), height (h), px ((size_t) (w * h), 0xFF000000) {}

    int w() const { return width; }
    int h() const { return height; }
    const uint32_t* data() const { return px.data(); }

    void set (int x, int y, Colour c)
    {
        if (x >= 0 && y >= 0 && x < width && y < height) px[(size_t) (y * width + x)] = c;
    }
    Colour get (int x, int y) const
    {
        return (x >= 0 && y >= 0 && x < width && y < height) ? px[(size_t) (y * width + x)] : 0;
    }

    void fill (int x, int y, int w, int h, Colour c);
    void hline (int x, int y, int w, Colour c) { fill (x, y, w, 1, c); }
    void vline (int x, int y, int h, Colour c) { fill (x, y, 1, h, c); }
    void rect (int x, int y, int w, int h, Colour c);
    // Ordered (Bayer 4x4) dither between a and b, level 0 (all a) .. 16 (all b)
    void dither (int x, int y, int w, int h, Colour a, Colour b, int level);
    // Vertical dithered gradient from a (top) to b (bottom)
    void ditherGradient (int x, int y, int w, int h, Colour a, Colour b);

    // 5x7 bitmap font (8 rows including descenders), 6 px advance.
    void text (int x, int y, const std::string& s, Colour c, int scale = 1);
    void textShadow (int x, int y, const std::string& s, Colour c, Colour shadow, int scale = 1);
    void textOutline (int x, int y, const std::string& s, Colour c, Colour outline, int scale = 1);
    static int textWidth (const std::string& s, int scale = 1);

    // Sprite from string rows, palette maps chars to colours ('.' = transparent)
    void sprite (int x, int y, const char* const* rows, int numRows,
                 const char* keys, const Colour* colours, bool flip = false);

private:
    int width, height;
    std::vector<uint32_t> px;
};

} // namespace cq
