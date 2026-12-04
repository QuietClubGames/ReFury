// Menu art: the fighters' illustrations from the game's character select screen, built at start-up from the
// player's own sprite ROMs. Only the recipe is stored here (where the game's own table is), never any artwork.
//
// How they were found (2026-11-27, NOTES.md "menu art"): on the select screen each fighter's half-body picture
// is two big sprite blocks of sequential 16x16 tiles, 256 colours (three fighters have a small third piece). The
// game draws each block from a 16-byte frame record { tile, rows - 1, columns - 1, anchor y, anchor x, 2, 0,
// picture } that it unpacks into RAM at 0x80168AD0 (the records are not stored plainly in the program ROM, so
// the numbers are written out below); the sprite's tile is the record's plus 0x8000. A block sits at
// (anchor x - its anchor x, anchor y - its anchor y): the second block's anchor is 160 lines under the first's,
// the third pieces' are where the select screen puts them. Each fighter's 256 colours are at program ROM
// 0xF46A18 + (picture - 6) * 0x400 (found by looking the select screen's palette bank up in the ROM).
// At start-up the numbers are checked against the player's ROMs (palettes, and tiles that aren't blank).
#include "menu_art.h"
#include "hw.h"
#include "video.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace {

constexpr uint32_t kPaletteCartOffset = 0xF46A18;   // 256 colours per picture, 0x400 apart, from picture 6

// One block of a picture: the record's tile (without the 0x8000), size, its anchor, and where its anchor lies
// from the first block's (the select screen draws the fighter facing left on player 1's side: these are for
// the other side, as the art is drawn).
struct Piece { uint16_t tile; uint8_t rows, cols, ay, ax; int16_t dx, dy; };
struct Picture { const char* name; uint8_t id; Piece p[3]; int n; };
const Picture kPictures[] = {
    {"Terry Bogard", 0x06, {{0x072A, 8, 16, 0x30, 0x80, 0, 0}, {0x082A, 10, 16, 0x50, 0x80, 0, 160}}, 2},
    {"Andy Bogard", 0x07, {{0x096A, 8, 13, 0x30, 0x60, 0, 0}, {0x0A3A, 10, 14, 0x50, 0x70, 0, 160}}, 2},
    {"Joe Higashi", 0x08, {{0x0B52, 10, 15, 0x50, 0x70, 0, 0}, {0x0C7E, 10, 16, 0x50, 0x80, 0, 160},
                           {0x0DBE, 4, 1, 0x20, 0x08, -136, 144}}, 3},
    {"Mai Shiranui", 0x09, {{0x0DC6, 9, 11, 0x40, 0x60, 0, 0}, {0x0E8C, 10, 11, 0x50, 0x60, 0, 160}}, 2},
    {"Geese Howard", 0x0A, {{0x0F68, 9, 15, 0x40, 0x70, 0, 0}, {0x1076, 10, 16, 0x50, 0x80, 0, 160},
                            {0x11B6, 3, 1, 0x18, 0x08, -136, 136}}, 3},
    {"Kim Kaphwan", 0x0B, {{0x11BC, 8, 13, 0x30, 0x60, 0, 0}, {0x128C, 10, 14, 0x50, 0x70, 0, 160}}, 2},
    {"Billy Kane", 0x0C, {{0x13A4, 10, 14, 0x50, 0x60, 0, 0}, {0x14BC, 10, 16, 0x50, 0x80, 0, 160},
                          {0x15FC, 1, 10, 0x08, 0x50, -32, 248}}, 3},
    {"Ryuji Yamazaki", 0x0D, {{0x1610, 10, 12, 0x50, 0x40, 0, 0}, {0x1700, 10, 16, 0x50, 0x80, 0, 160}}, 2},
    {"Raiden", 0x0E, {{0x1840, 10, 16, 0x50, 0x80, 0, 0}, {0x1980, 9, 16, 0x50, 0x80, 0, 160}}, 2},
    {"Toji Sakata", 0x0F, {{0x1AA0, 7, 12, 0x20, 0x50, 0, 0}, {0x1B48, 10, 16, 0x50, 0x80, 0, 160}}, 2},
    // picture 0x10, the hidden fighter (menu: Game > Unlock Li Xiangfei); her two blocks are placed the way every
    // other fighter's are (the second 160 lines under the first), which matches her select screen picture
    {"Li Xiangfei", 0x10, {{0x1C88, 7, 10, 0x20, 0x20, 0, 0}, {0x1D14, 10, 14, 0x50, 0x80, 0, 160}}, 2},
    {"Tsugumi Sendo", 0x11, {{0x1E2C, 7, 14, 0x20, 0x70, 0, 0}, {0x1EF0, 10, 15, 0x50, 0x80, 0, 160}}, 2},
};
constexpr int kCount = (int)(sizeof kPictures / sizeof kPictures[0]);

std::vector<MenuArt> g_art;

// Trim fully transparent borders so the picture fills its frame.
void trim(MenuArt& a) {
    int x0 = a.w, y0 = a.h, x1 = -1, y1 = -1;
    for (int y = 0; y < a.h; y++)
        for (int x = 0; x < a.w; x++)
            if (a.pixels[(size_t)y * a.w + x] >> 24) { x0 = std::min(x0, x); x1 = std::max(x1, x); y0 = std::min(y0, y); y1 = std::max(y1, y); }
    if (x1 < 0) return;
    std::vector<uint32_t> t((size_t)(x1 - x0 + 1) * (y1 - y0 + 1));
    for (int y = y0; y <= y1; y++)
        for (int x = x0; x <= x1; x++) t[(size_t)(y - y0) * (x1 - x0 + 1) + (x - x0)] = a.pixels[(size_t)y * a.w + x];
    a.pixels.swap(t);
    a.w = x1 - x0 + 1; a.h = y1 - y0 + 1;
}

void save_bmp(const MenuArt& a, const std::string& path) {
    FILE* f = fopen(path.c_str(), "wb");
    if (!f) return;
    const uint32_t img = (uint32_t)(a.w * a.h * 4);
    uint8_t h[54] = {'B', 'M'};
    auto put32 = [&](int at, uint32_t v) { for (int i = 0; i < 4; i++) h[at + i] = (uint8_t)(v >> (8 * i)); };
    put32(2, 54 + img); put32(10, 54); put32(14, 40); put32(18, (uint32_t)a.w); put32(22, (uint32_t)-a.h);
    h[26] = 1; h[28] = 32; put32(34, img);
    fwrite(h, 1, 54, f);
    fwrite(a.pixels.data(), 1, img, f);
    fclose(f);
}

// The pause menu's look for a picture: nearly an ink drawing. Most of the colour is taken out and the whole
// is dimmed, so the menu's text reads easily over it and the art sits behind the settings instead of
// competing with them. (The game's own how-to-play demo is drawn the same way.)
void tone_for_menu(MenuArt& a) {
    constexpr float keep_colour = 0.85f, brightness = 0.92f;   // (0.1.8: in colour, at the strip's edge, no longer behind the settings)
    for (uint32_t& p : a.pixels) {
        if (!(p >> 24)) continue;
        const float r = (float)((p >> 16) & 0xFF), g = (float)((p >> 8) & 0xFF), b = (float)(p & 0xFF);
        const float grey = 0.299f * r + 0.587f * g + 0.114f * b;
        auto ch = [&](float c) { return (uint32_t)std::clamp((grey + (c - grey) * keep_colour) * brightness + 0.5f, 0.0f, 255.0f); };
        p = (p & 0xFF000000u) | ch(r) << 16 | ch(g) << 8 | ch(b);
    }
}

// One picture. False if the player's ROMs don't look the way this was written for.
bool build(const Picture& pic, MenuArt& a) {
    uint32_t pal[256];
    int lit = 0;
    for (int i = 0; i < 256; i++) {
        pal[i] = hw_cart_read32(kPaletteCartOffset + (uint32_t)(pic.id - 6) * 0x400 + i * 4);
        if (pal[i] >> 24) return false;                   // 0x00RRGGBB, as the game loads them
        lit += (pal[i] & 0xFFFFFF) != 0;
    }
    if (pal[0] != 0 || lit < 64) return false;
    SpritePiece pieces[3];
    for (int i = 0; i < pic.n; i++) {
        const Piece& q = pic.p[i];
        pieces[i] = {0x8000u | q.tile, q.dx - q.ax, q.dy - q.ay, q.cols, q.rows};
    }
    a.name = pic.name;
    if (!video_build_sprite_picture(pieces, pic.n, pal, a.pixels, a.w, a.h)) return false;
    // every block has to have something in it (a wrong tile number lands on blank or unrelated tiles)
    for (int i = 0; i < pic.n; i++) {
        int minx = 0, miny = 0;
        for (int j = 0; j < pic.n; j++) { minx = std::min(minx, pieces[j].x); miny = std::min(miny, pieces[j].y); }
        size_t opaque = 0;
        for (int y = 0; y < pieces[i].rows * 16; y++)
            for (int x = 0; x < pieces[i].cols * 16; x++)
                opaque += a.pixels[(size_t)(pieces[i].y - miny + y) * a.w + (pieces[i].x - minx + x)] >> 24 != 0;
        if (opaque * 8 < (size_t)pieces[i].rows * pieces[i].cols * 256 / 4) return false;   // under 1/32 drawn
    }
    trim(a);
    return a.w > 0 && a.h > 0;
}

} // namespace

void menu_art_build(void) {
    g_art.clear();
    const char* dump = getenv("FATFURWA_DUMP_ART");        // diagnostics: save them all as .bmp, in full colour
    for (int i = 0; i < kCount; i++) {
        MenuArt a;
        if (!build(kPictures[i], a)) { fprintf(stderr, "[menu art] %s: not as expected in these ROMs\n", kPictures[i].name); continue; }
        if (dump) {
            char name[64];
            snprintf(name, sizeof(name), "/picture_%02X.bmp", kPictures[i].id);
            save_bmp(a, std::string(dump) + name);
        }
        tone_for_menu(a);
        g_art.push_back(std::move(a));
    }
    fprintf(stderr, "[menu art] built %zu picture(s) from the sprite ROMs\n", g_art.size());
}

const std::vector<MenuArt>& menu_art_all(void) { return g_art; }
