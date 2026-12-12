// HNG64 2D video: background layers ("tilemaps"), sprites, palette/fades and final mixing.
//
// This is a port of MAME's src/mame/snk/hng64_v.cpp and hng64_sprite.ipp (LGPL-2.1+,
// copyright David Haywood, Angelo Salese, ElSemi, Andrew Gardner), rewritten without MAME's
// tilemap/gfx/bitmap classes. Function and variable names follow MAME so the two can be
// compared side by side. Behaviour that MAME marks as a guess is kept as is.
//
// The 3D layer is composited here too (see draw_3d_layer); its renderer lives in video3d.cpp.
#include <set>
#include "video.h"
#include "hw.h"
#include "frontend/frontend.h"
#include "frontend/hd_hook.h"
#include "video_layers.h"
#include "hd3d.h"
#include "wide_art.h"

#include <algorithm>
#include <cmath>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <functional>
#include <mutex>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <thread>

VideoConfig g_video_cfg;

// 3D colour buffer (512x512, MAME format llll appp pppp pppp), filled by video3d.cpp.
extern bool video3d_arena(void);
void video_set_wide_factor(float k);     // hd3d.cpp
float video_wide_factor(void);           // hd3d.cpp: how many times wider than 4:3 the picture is shown
extern uint16_t g_color_buffer_3d[512 * 512];

namespace {

typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef int16_t s16; typedef int32_t s32;

// ---- graphics ROMs ----------------------------------------------------------------------
std::vector<u8> g_scrtile;   // 64 MB tilemap characters (after hng64_reorder)
std::vector<u8> g_sprtile;   // 64 MB sprite characters

struct Layout {
    int w, h, bpp;
    u32 charinc;                // bits per character
    u32 xoffs[16], yoffs[16];   // bit offsets (MAME gfx_layout)
};

const Layout hng64_8x8x4_tilelayout = {8, 8, 4, 8 * 32,
    {24, 28, 8, 12, 16, 20, 0, 4}, {0 * 32, 1 * 32, 2 * 32, 3 * 32, 4 * 32, 5 * 32, 6 * 32, 7 * 32}};
const Layout hng64_8x8x8_tilelayout = {8, 8, 8, 16 * 32,
    {24, 8, 16, 0, 256 + 24, 256 + 8, 256 + 16, 256 + 0}, {0 * 32, 1 * 32, 2 * 32, 3 * 32, 4 * 32, 5 * 32, 6 * 32, 7 * 32}};
const Layout hng64_16x16x4_tilelayout = {16, 16, 4, 32 * 32,
    {24, 28, 8, 12, 16, 20, 0, 4, 256 + 24, 256 + 28, 256 + 8, 256 + 12, 256 + 16, 256 + 20, 256 + 0, 256 + 4},
    {0 * 32, 1 * 32, 2 * 32, 3 * 32, 4 * 32, 5 * 32, 6 * 32, 7 * 32, 16 * 32, 17 * 32, 18 * 32, 19 * 32, 20 * 32, 21 * 32, 22 * 32, 23 * 32}};
const Layout hng64_16x16x8_tilelayout = {16, 16, 8, 64 * 32,
    {24, 8, 16, 0, 256 + 24, 256 + 8, 256 + 16, 256 + 0, 1024 + 24, 1024 + 8, 1024 + 16, 1024 + 0, 1280 + 24, 1280 + 8, 1280 + 16, 1280 + 0},
    {0 * 32, 1 * 32, 2 * 32, 3 * 32, 4 * 32, 5 * 32, 6 * 32, 7 * 32, 16 * 32, 17 * 32, 18 * 32, 19 * 32, 20 * 32, 21 * 32, 22 * 32, 23 * 32}};
const Layout hng64_16x16x4_spritelayout = {16, 16, 4, 16 * 64,
    {56, 60, 24, 28, 48, 52, 16, 20, 40, 44, 8, 12, 32, 36, 0, 4},
    {0 * 64, 1 * 64, 2 * 64, 3 * 64, 4 * 64, 5 * 64, 6 * 64, 7 * 64, 8 * 64, 9 * 64, 10 * 64, 11 * 64, 12 * 64, 13 * 64, 14 * 64, 15 * 64}};
const Layout hng64_16x16x8_spritelayout = {16, 16, 8, 32 * 64,
    {56, 24, 48, 16, 40, 8, 32, 0, 1024 + 56, 1024 + 24, 1024 + 48, 1024 + 16, 1024 + 40, 1024 + 8, 1024 + 32, 1024 + 0},
    {0 * 64, 1 * 64, 2 * 64, 3 * 64, 4 * 64, 5 * 64, 6 * 64, 7 * 64, 8 * 64, 9 * 64, 10 * 64, 11 * 64, 12 * 64, 13 * 64, 14 * 64, 15 * 64}};

struct Gfx {
    const u8* data;
    const Layout* lay;
    u32 elements;
    u32 granularity;   // colours per palette bank
    u32 colors;        // number of banks
};

// MAME gfx_hng64 order: 0-3 tilemap characters, 4-5 sprites.
Gfx g_gfx[6];

inline u8 gfx_pixel(const Gfx& g, u32 code, int x, int y) {
    u32 bit = code * g.lay->charinc + g.lay->yoffs[y] + g.lay->xoffs[x];
    u8 b = g.data[bit >> 3];
    if (g.lay->bpp == 8) return b;
    return (bit & 4) ? (b & 0x0F) : (b >> 4);   // MAME numbers bits from the MSB
}

std::vector<u8> read_file(const std::string& path) {
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) hw_fatal("can't open %s", path.c_str());
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    std::vector<u8> d((size_t)n);
    if (fread(d.data(), 1, d.size(), f) != d.size()) hw_fatal("can't read %s", path.c_str());
    fclose(f);
    return d;
}

// ROM_LOAD16_BYTE / ROM_LOAD32_BYTE: file bytes go to every `stride`th byte from `offset`.
void load_interleaved(std::vector<u8>& region, const std::string& path, size_t offset, size_t stride) {
    auto d = read_file(path);
    for (size_t i = 0; i < d.size(); i++) region[offset + i * stride] = d[i];
}

// MAME hng64_reorder: two 4bpp tiles share each 8bpp tile; put them next to each other.
void hng64_reorder(std::vector<u8>& r) {
    const size_t tilesize = 4 * 8, half = r.size() / 2;
    std::vector<u8> buffer(r.size());
    for (size_t i = 0; i < half; i += tilesize) {
        memcpy(&buffer[i * 2 + tilesize], &r[i], tilesize);
        memcpy(&buffer[i * 2], &r[i + half], tilesize);
    }
    r.swap(buffer);
}

// ---- hardware state views ---------------------------------------------------------------
u32* m_videoram;    // 0x20100000
u32* m_videoregs;   // 0x20190000
u32* m_tcram;       // 0x20208000
u32* m_paletteram;  // 0x20200000
u32* m_spriteram;   // 0x20000000
u32* m_spriteregs;  // 0x20010000

u8 fbcontrol(int i) { return (u8)(hw_phys_words(0x30000000)[0] >> (24 - 8 * i)); }

// ---- palettes ---------------------------------------------------------------------------
u32 pal_main[0x1000], pal_fade0[0x1000], pal_fade1[0x1000];
u32 pal_3d[0x10000];   // 16 brightness copies of the palette, for the 3D layer
constexpr u32 BLACK = 0;

inline u32 rgb(int r, int g, int b) { return (u32)r << 16 | (u32)g << 8 | (u32)b; }

void set_palette_entry_with_faderegs(u32* pal, int entry, int r, int g, int b, u32 rgbfade, u8 r_mode, u8 g_mode, u8 b_mode) {
    auto apply = [](int c, int fade, u8 mode) {
        if (mode == 1) { c += fade; if (c > 255) c = 255; }        // additive
        else if (mode == 3) { c -= fade; if (c < 0) c = 0; }       // subtractive
        return c;
    };
    pal[entry] = rgb(apply(r, (rgbfade >> 16) & 0xff, r_mode), apply(g, (rgbfade >> 8) & 0xff, g_mode),
                     apply(b, rgbfade & 0xff, b_mode));
}

void set_single_palette_entry(int entry, int r, int g, int b) {
    pal_main[entry] = rgb(r, g, b);
    u32 m = m_tcram[0x14 / 4];
    set_palette_entry_with_faderegs(pal_fade0, entry, r, g, b, m_tcram[0x18 / 4], (m >> 10) & 3, (m >> 8) & 3, (m >> 6) & 3);
    set_palette_entry_with_faderegs(pal_fade1, entry, r, g, b, m_tcram[0x1c / 4], (m >> 4) & 3, (m >> 2) & 3, (m >> 0) & 3);
    // DEVIATION FROM MAME. The 3D goes through the fade register the first group of tilemap layers is set to use
    // (tcram 0x14 bit 16, see tilemap_clut), not always the first one (0x18) as in MAME. This game does every
    // fade to and from black with the second one (0x1C; it never uses 0x18), and bit 16 is set throughout, so
    // with MAME's choice its 3D never faded: at the cut to Geese's feet in the intro the 3D city, floor and
    // shoes stayed lit, in the wrong colours of the palettes still loading, while the sky faded in from black.
    // (MAME's own notes say 0x1C "fades on fatfurwa before buildings in intro"; its line for that is commented
    // out.) NOTES.md, "the flash at the cut to Geese's feet".
    const bool fade2_3d = (m_tcram[0x14 / 4] >> 16) & 1;
    const u32 f3d = fade2_3d ? m_tcram[0x1c / 4] : m_tcram[0x18 / 4];
    const int sh = fade2_3d ? 0 : 6;
    for (int intensity = 0; intensity < 0x10; intensity++) {
        int nr = r + (intensity << 2), ng = g + (intensity << 2), nb = b + (intensity << 2);
        if (nr > 255) nr = 255;
        if (ng > 255) ng = 255;
        if (nb > 255) nb = 255;
        set_palette_entry_with_faderegs(pal_3d, intensity * 0x1000 + entry, nr, ng, nb, f3d, (m >> (sh + 4)) & 3, (m >> (sh + 2)) & 3, (m >> sh) & 3);
    }
}

void update_palette_entry(int entry) {
    const u32 data = m_paletteram[entry];
    s16 r = (data >> 16) & 0xff, g = (data >> 8) & 0xff, b = data & 0xff;
    for (int i = 0; i < 8; i++) {
        const u32 tcdata = m_tcram[0x28 / 4 + i];
        if (((tcdata & 0x0f000000) >> 24) == (u32)(entry >> 8)) {
            const u8 bmod = (tcdata >> 16) & 0xff, gmod = (tcdata >> 8) & 0xff, rmod = tcdata & 0xff;
            switch ((m_tcram[0x24 / 4] >> (i << 1)) & 3) {
            case 2: r = r + rmod > 255 ? 255 : r + rmod; g = g + gmod > 255 ? 255 : g + gmod; b = b + bmod > 255 ? 255 : b + bmod; break;
            case 3: r = r - rmod < 0 ? 0 : r - rmod; g = g - gmod < 0 ? 0 : g - gmod; b = b - bmod < 0 ? 0 : b - bmod; break;
            }
        }
    }
    set_single_palette_entry(entry, r, g, b);
}

// MAME updates entries on palette/tcram writes; recomputing everything once a frame gives
// the same result for a whole-frame renderer.
void update_all_palettes() {
    for (int i = 0; i < 0x1000; i++) update_palette_entry(i);
}

inline u32 add_blend_r32(u32 d, u32 s) {
    u32 r = ((d >> 16) & 0xff) + ((s >> 16) & 0xff), g = ((d >> 8) & 0xff) + ((s >> 8) & 0xff), b = (d & 0xff) + (s & 0xff);
    return rgb(r > 255 ? 255 : r, g > 255 ? 255 : g, b > 255 ? 255 : b);
}
inline u32 alpha_blend_r32(u32 d, u32 s, u32 level) {
    auto ch = [&](int sh) { return ((((s >> sh) & 0xff) * level + ((d >> sh) & 0xff) * (256 - level)) >> 8) & 0xff; };
    return rgb(ch(16), ch(8), ch(0));
}

// ---- frame buffers ------------------------------------------------------------------------
u32 g_bitmap[VIDEO_W * VIDEO_H];

// For the high-resolution renderer (video_layers.h): the picture split around the 3D layer.
// g_below = everything drawn before the 3D; g_over = everything drawn after it, recorded with
// how each pixel combines with what's behind (alpha byte: FF opaque, C0 50% blend, 80 add).
u32 g_below[VIDEO_W * VIDEO_H];
u32 g_over[VIDEO_W * VIDEO_H];
bool g_layers_ok = false;
u32* g_draw = g_bitmap;        // where tilemaps and sprites draw
bool g_over_mode = false;      // drawing into g_over

// Widescreen: the same two layers with WIDE_M more columns on each side. The tilemaps are far
// bigger than the screen (1024 pixels or more) and the hardware just shows a 512-pixel window of
// them, so the extra columns come from the same maths carried on past the screen edges. Columns
// WIDE_M .. WIDE_M+511 are exactly the normal picture.
constexpr int WIDE_M = HD_WIDE_MARGIN, WIDE_W = HD_LAYER_MAX_W;
u32 g_below_w[WIDE_W * VIDEO_H];
u32 g_over_w[WIDE_W * VIDEO_H];
bool g_wide_wanted = false;    // set by the high-resolution renderer (video_set_wide_layers)
bool g_layers_wide = false;    // this frame's layers are the wide ones
bool g_arena = false;          // this frame has a perspective ("floor" mode) tilemap
// Geometry of the buffer g_draw points at: row length, the column of screen x = 0, and how many
// columns beyond the visible area are drawn on each side.
int g_stride = VIDEO_W, g_xoff = 0, g_ext = 0;
int g_spr_ext = 0;             // the same margin for the sprite buffer
int g_hud_shift_wanted = 0;    // "HUD at the screen edges": pixels to move the side parts out (0 = off)

// Widescreen, full-screen 2D pictures (flashes, flames, the ink wipe, portraits). A picture made for the
// arcade's 512-pixel screen stops dead at the old screen edges, so in widescreen it sat in a 4:3 box over
// the wider fight. With "Full-screen 2D: Widened" each such picture is drawn wider instead: the player's
// own replacement (wide_art.h) if there is one for that exact picture, otherwise the picture stretched
// sideways to the width on screen. Only in fights shown wide; the arcade picture (g_bitmap) is untouched.
bool g_widen2d_wanted = false;         // widescreen fights (video_set_widen_2d)
int g_widen2d_mode[8] = {1, 1, 1, 1, 1, 1, 1, 1};   // per kind (WIDE_KIND_*): 0 4:3, 1 stretched, 2 outer parts stretched
enum { TREAT_NONE, TREAT_STRETCH, TREAT_ART };
u32 g_layer_px[4][WIDE_W * VIDEO_H];   // each tilemap layer by itself, wide, "over" format; treated
int g_layer_treat[4];                  // TREAT_* for this frame
u32 g_spr_px[WIDE_W * VIDEO_H];        // the big front sprites by themselves (replacement art goes here)
int g_spr_treat = TREAT_NONE;
std::vector<int> g_spr_big;            // sprite numbers of the big front sprites
u16 g_spr_prio = 0;                    // their priority group (where replacement art is put)
bool g_edge_probe = false;            // drawing only the edge columns of the layers (draw_tilemap)
bool g_use_layer_px = false;           // drawing the treated wide layers now
bool g_apply_sprite_treat = false;     // draw_sprites_buffer: stretch / leave out the big front sprites

constexpr u32 OVER_OPAQUE = 0xFF000000u, OVER_HALF = 0xC0000000u, OVER_ADD = 0x80000000u;

// mode 1 = opaque, 2 = additive, 3 = 50% blend (MAME HNG64_ROZ_PLOT_PIXEL / mixsprites).
inline void plot(u32* d, u32 c, int mode);
// (always WIDE_W columns; screen x = 0 is column WIDE_M)
u16 m_sprite_bitmap[WIDE_W * VIDEO_H];
u16 m_sprite_zbuffer[WIDE_W * VIDEO_H];

inline void plot(u32* d, u32 c, int mode) {
    if (!g_over_mode) {
        if (mode == 1) *d = c;
        else if (mode == 2) *d = add_blend_r32(*d, c);
        else *d = alpha_blend_r32(*d, c, 0x80);
        return;
    }
    // In-front layer: combine with what's already in it; anything still depending on the
    // picture behind (3D, background) keeps its blend mode for the GPU compositor.
    const u32 a = *d & 0xFF000000u, rgbv = *d & 0xFFFFFFu;
    if (mode == 1) *d = OVER_OPAQUE | c;
    else if (mode == 2) *d = (a == OVER_OPAQUE || a == OVER_ADD) ? (a | add_blend_r32(rgbv, c))
                           : (a == OVER_HALF) ? (OVER_HALF | add_blend_r32(rgbv, c)) : (OVER_ADD | c);
    else *d = (a == OVER_OPAQUE) ? (OVER_OPAQUE | alpha_blend_r32(rgbv, c, 0x80))
            : (a == 0) ? (OVER_HALF | c) : (OVER_HALF | alpha_blend_r32(rgbv, c, 0x80));
}

struct Rect { int min_x, max_x, min_y, max_y; };
Rect g_visarea = {0, VIDEO_W - 1, 0, VIDEO_H - 1};
bool m_screen_dis = false;

// ---- tilemaps -----------------------------------------------------------------------------
u16 get_tileregs(int tm) { return (m_videoregs[0x02 + ((tm >> 1) & 1)] >> ((tm & 1) ? 0 : 16)) & 0xffff; }
u16 get_scrollbase(int tm) { return (m_videoregs[0x04 + ((tm >> 1) & 1)] >> ((tm & 1) ? 0 : 16)) & 0x3fff; }

int get_blend_mode(int tm) {
    u8 blendmode = 1;
    if ((get_tileregs(tm) >> 5) & 1) { if ((m_tcram[0x0c / 4] >> 2) & 1) blendmode = 2; }
    else { if ((m_tcram[0x0c / 4] >> 26) & 1) blendmode = 2; }
    return blendmode;
}

// One of MAME's 3 tilemaps per layer: 8x8 (128x128 tiles), 16x16 (128x128), 16x16 alt (256x64).
struct TilemapKind { int tile_w, tile_h, cols, rows, size; };
const TilemapKind TM_8x8 = {8, 8, 128, 128, 0}, TM_16x16 = {16, 16, 128, 128, 1}, TM_16x16_ALT = {16, 16, 256, 64, 1};

// The decoded MAME get_tile_info for the last tile looked up. Neighbouring pixels are usually
// in the same tile, so this skips re-decoding the tile entry for each pixel. (Speed only: the
// result is identical.) One per drawing call, so it's safe with lines drawn in parallel.
struct TileCache {
    u32 index = 0xFFFFFFFFu;
    const Gfx* g = nullptr;
    u32 code = 0, colorbase = 0;
    int flip = 0;
};

// MAME get_tile_info + pixmap lookup. Returns false for a transparent pixel.
inline bool tilemap_pixel(int tm, const TilemapKind& k, u32 px, u32 py, u16& pen, TileCache& tc) {
    const u32 col = px / k.tile_w, row = py / k.tile_h;
    const u32 tile_index = row * k.cols + col;
    if (tile_index != tc.index) {
        tc.index = tile_index;
        u32 tileno = m_videoram[tile_index + (tm << 14)];
        const u32 pal = (tileno & 0xff000000) >> 24;
        tc.flip = (tileno & 0x00c00000) >> 22;
        if ((tileno >> 21) & 1)
            if ((m_videoregs[0x01] >> 16) & 1) tileno = (tileno & m_videoregs[0x0b]) | m_videoregs[0x0c];
        tileno &= 0x1fffff;

        const bool bpp8 = (get_tileregs(tm) >> 10) & 1;
        int gfxn; u32 code, color;
        if (k.size == 0) { if (bpp8) { gfxn = 1; code = tileno >> 1; color = pal >> 4; } else { gfxn = 0; code = tileno; color = pal; } }
        else             { if (bpp8) { gfxn = 3; code = tileno >> 3; color = pal >> 4; } else { gfxn = 2; code = tileno >> 2; color = pal; } }
        tc.g = &g_gfx[gfxn];
        tc.code = code % tc.g->elements;
        tc.colorbase = tc.g->granularity * (color % tc.g->colors);
    }
    const Gfx& g = *tc.g;
    int x = px % k.tile_w, y = py % k.tile_h;
    if (tc.flip & 1) x = k.tile_w - 1 - x;    // TILE_FLIPX
    if (tc.flip & 2) y = k.tile_h - 1 - y;    // TILE_FLIPY
    const u8 p = gfx_pixel(g, tc.code, x, y);
    if (p == 0) return false;                  // transparent pen 0
    pen = (u16)(tc.colorbase + p);
    return true;
}

// The palette a tilemap layer is drawn with: plain, or through one of the two fade registers
// (see the note on the fade register choice in tilemap_draw_roz_core_line).
const u32* tilemap_clut(int tm) {
    static const bool mame_fade = getenv("FATFURWA_MAME_FADE") != nullptr;
    if ((get_tileregs(tm) >> 7) & 1) {
        const bool l1 = (get_tileregs(tm) >> 5) & 1;
        const u32 sel = mame_fade ? 0x1u : (m_tcram[0x14 / 4] >> 16);
        const bool use_fade1 = l1 ? ((sel >> 1) & 1) : (sel & 1);
        return use_fade1 ? pal_fade1 : pal_fade0;
    }
    return pal_main;
}

void tilemap_draw_roz_core_line(const Rect& cliprect, int tm, const TilemapKind& k, int wraparound,
                                u8 drawformat, u8 alpha, u8 mosaic, int splitside, int line_min_x) {
    int source_line_to_use = cliprect.min_y;
    source_line_to_use = (source_line_to_use / (mosaic + 1)) * (mosaic + 1);

    int xinc, xinc2, yinc, yinc2;
    s32 xtopleft, ytopleft;
    const u16 scrollbase = get_scrollbase(tm);
    const u16 tileregs = get_tileregs(tm);
    const u8 not_line_mode = (tileregs & 0x0800) >> 11;
    auto vr = [&](u32 byte_off) { return (s32)m_videoram[byte_off / 4]; };

    if (not_line_mode) {
        if (m_videoregs[0x00] & 0x04000000) {
            xtopleft = vr(0x40000 + (scrollbase << 4));
            const s32 xalt = vr(0x40004 + (scrollbase << 4));
            const s32 xmiddle = vr(0x40010 + (scrollbase << 4));
            ytopleft = vr(0x40008 + (scrollbase << 4));
            const s32 yalt = vr(0x40018 + (scrollbase << 4));
            const s32 ymiddle = vr(0x4000c + (scrollbase << 4));
            xinc = (xmiddle - xtopleft) / 512;
            yinc = (ymiddle - ytopleft) / 512;
            xinc2 = (xalt - xtopleft) / 512;
            yinc2 = (yalt - ytopleft) / 512;
        } else {
            s32 xmiddle, ymiddle;
            if (m_videoregs[0x00] & 0x00010000) {
                xtopleft = 0; xmiddle = 256 << 16; ytopleft = 0; ymiddle = 256 << 16;
            } else {
                xtopleft = vr(0x40000 + (scrollbase << 4));
                xmiddle = vr(0x40004 + (scrollbase << 4));
                ytopleft = vr(0x40008 + (scrollbase << 4));
                ymiddle = vr(0x4000c + (scrollbase << 4));
                if (splitside == 1) {
                    xtopleft += ((m_videoregs[0x0a] >> 0) & 0xffff) << 16; ytopleft += ((m_videoregs[0x0a] >> 16) & 0xffff) << 16;
                    xmiddle += ((m_videoregs[0x0a] >> 0) & 0xffff) << 16;  ymiddle += ((m_videoregs[0x0a] >> 16) & 0xffff) << 16;
                } else if (splitside == 2) {
                    xtopleft += ((m_videoregs[0x09] >> 0) & 0xffff) << 16; ytopleft += ((m_videoregs[0x09] >> 16) & 0xffff) << 16;
                    xmiddle += ((m_videoregs[0x09] >> 0) & 0xffff) << 16;  ymiddle += ((m_videoregs[0x09] >> 16) & 0xffff) << 16;
                }
            }
            xinc = (xmiddle - xtopleft) / 512;
            yinc = (ymiddle - ytopleft) / 512;
            xinc2 = 0; yinc2 = 0;
        }
    } else {  // line ("floor") mode
        s32 xmiddle, ymiddle;
        if (m_videoregs[0x00] & 0x00010000) {
            xtopleft = 0; xmiddle = 256 << 16; ytopleft = 0; ymiddle = 256 << 16;
        } else {
            u16 line = (u16)source_line_to_use;
            xtopleft = vr(0x40000 + (scrollbase << 4));
            xmiddle = vr(0x40004 + (scrollbase << 4));
            ytopleft = vr(0x40008 + (scrollbase << 4));
            ymiddle = vr(0x4000c + (scrollbase << 4));
            u32 xtopleft2 = vr(0x40000 + (line * 0x10) + (scrollbase << 4));
            u32 xmiddle2 = vr(0x40004 + (line * 0x10) + (scrollbase << 4));
            u32 ytopleft2 = vr(0x40008 + (line * 0x10) + (scrollbase << 4));
            u32 ymiddle2 = vr(0x4000c + (line * 0x10) + (scrollbase << 4));
            auto apply_line = [](u32 base, u32 value, u32 step) -> u32 {
                return ((value & 0xff) == 0x00) ? value : (base + (value & ~u32(0xff)) + step);
            };
            xtopleft = apply_line(xtopleft, xtopleft2, 0);
            xmiddle = apply_line(xmiddle, xmiddle2, 0);
            ytopleft = apply_line(ytopleft, ytopleft2, u32(line) << 16);
            ymiddle = apply_line(ymiddle, ymiddle2, u32(line) << 16);
        }
        if (m_videoregs[0x00] & 0x04000000) {
            xinc = (xmiddle - xtopleft) / 512; yinc = 0; xinc2 = 0; yinc2 = (ymiddle - ytopleft) / 512;
        } else {
            xinc = (xmiddle - xtopleft) / 512; yinc = (ymiddle - ytopleft) / 512; xinc2 = 0; yinc2 = 0;
        }
    }

    u32 startx = xtopleft, starty = ytopleft;
    const int incxx = xinc << 1, incxy = yinc2 << 1, incyx = xinc2 << 1, incyy = yinc << 1;

    // DEVIATION FROM MAME (fade register choice). For layers with the fade bit (7) set, MAME
    // always sends group L1 (bit 5) through fade 0 (tcram 0x18) and group L0 through fade 1
    // (0x1C), "a complete guess". Buriki shows the choice is made by tcram 0x14 bits 16-17:
    //   bit 16 set: group L0 uses fade 1, else fade 0;  bit 17 set: group L1 uses fade 1, else fade 0.
    // Evidence, from the registers the game writes in attract mode:
    //  - tcram 0x14 high = 0001 (MAME's mapping) on the FIGHTING WITHOUT WEAPON screen, the
    //    character grid and the logo->static crossfade, which all look right MAME's way;
    //  - = 0007 on the style-intro screens ("KARATE"...), where fade 1 is loaded with full black
    //    and fade 0 with zero over L1 backgrounds. MAME's comment expects the backgrounds to go
    //    black there, and with them hidden what's left (title, portrait, 3D fighter: sprites
    //    and 3D) is the intended composition. MAME's mapping leaves the arena showing.
    // With 0001 this is identical to MAME. Env FATFURWA_MAME_FADE=1 restores MAME's mapping.
    const u32* clut = tilemap_clut(tm);

    const u32 width = k.cols * k.tile_w, height = k.rows * k.tile_h;
    const u32 xmask = width - 1, ymask = height - 1;
    const u32 widthshifted = width << 16, heightshifted = height << 16;

    // Widescreen: a layer pinned to the screen (no wrapping, the arcade's 512 columns are exactly the tilemap's
    // columns 0-511, unscaled) is a text / flash layer. The arcade never shows the rest of its tilemap, and the
    // game leaves junk there (Cosmic Bowling: a grid over the right side, the power gauge under it), so the
    // widescreen sides get nothing from it. A full-screen picture on it is widened like any other one that stops
    // at the screen edges (prepare_wide_2d).
    // (line_min_x: where the whole line starts; an edge strip of it (draw_tilemap) is drawn the same way)
    const bool pinned = !wraparound && line_min_x < 0 && incxx == 0x10000 && incxy == 0 &&
                        ((startx + (u32)source_line_to_use * (u32)incyx) >> 16) == 0;
    // Widescreen: a layer blown up at least 16 times across (no wrapping) is a solid fill, not a picture. The
    // game's flashes are one 8-pixel tile of the front layer stretched over the whole screen (tilemap columns
    // 504-511 across the 512 columns), turned white by brightening its palette. In the sides it would read the
    // tiles next to that one: empty on the left, something else on the right, so the flash stopped at the old
    // left edge and went past the right one. Outside the arcade's columns it reads the edge columns' pixels.
    const bool blown_up = !wraparound && line_min_x < 0 && incxx > 0 && incxx <= 0x1000 && incxy == 0;

    // (unsigned: the widescreen margin makes min_x negative, and these wrap like the hardware's counters)
    startx +=(u32)cliprect.min_x * (u32)incxx + (u32)source_line_to_use * (u32)incyx;
    starty += (u32)cliprect.min_x * (u32)incxy + (u32)source_line_to_use * (u32)incyy;

    // Diagnostics (env FATFURWA_TMINFO=frame): on that frame, lines 100, 200 and 400, where each layer reads its
    // tilemap at the widescreen margins and the arcade's own edges, and the tile entries found there.
    static const int tminfo = getenv("FATFURWA_TMINFO") ? atoi(getenv("FATFURWA_TMINFO")) : -1;
    if ((int)hw_frame_number() == tminfo && (cliprect.min_y == 100 || cliprect.min_y == 200 || cliprect.min_y == 400)) {
        auto at = [&](int x, u32& sx, u32& sy) {
            sx = ((startx + (u32)(x - cliprect.min_x) * (u32)incxx) >> 16) & xmask;
            sy = ((starty + (u32)(x - cliprect.min_x) * (u32)incxy) >> 16) & ymask;
        };
        u32 a, b, c, d, e, f2, g2, h2;
        at(cliprect.min_x, a, b); at(0, c, d); at(511, e, f2); at(cliprect.max_x, g2, h2);
        fprintf(stderr, "[tm %d line %d] regs %04X mode %d split %d %dx%d wrap %d  x %d:(%u,%u) 0:(%u,%u) 511:(%u,%u) %d:(%u,%u)\n",
                tm, cliprect.min_y, tileregs, (int)drawformat, splitside, width, height, wraparound, cliprect.min_x, a, b, c, d, e, f2,
                cliprect.max_x, g2, h2);
    }

    // (an edge probe draws each layer into its own picture, g_layer_px: prepare_wide_2d does them all in one pass)
    u32* dest = &(g_edge_probe ? g_layer_px[tm] : g_draw)[cliprect.min_y * g_stride + g_xoff + cliprect.min_x];
    u32 cx = startx, cy = starty;
    // Mosaic blocks are counted from screen x = 0: when the line starts in the widescreen margin,
    // skip to the first block boundary so the blocks on screen stay where they are.
    int mosaic_counter = cliprect.min_x < 0 ? (-cliprect.min_x) % (mosaic + 1) : 0;
    bool opaque = false;
    u16 datasrc = 0;
    TileCache tc;
    for (int x = cliprect.min_x; x <= cliprect.max_x; x++, dest++, cx += incxx, cy += incxy) {
        if (x == 0 && cliprect.min_x < 0) mosaic_counter = 0;   // on screen: exactly as without the margin
        if (pinned && (x < 0 || x >= VIDEO_W)) continue;
        u32 px = cx, py = cy;
        if (blown_up && (x < 0 || x >= VIDEO_W)) {
            const int edge = x < 0 ? 0 : VIDEO_W - 1;
            px = startx + (u32)(edge - cliprect.min_x) * (u32)incxx;
            py = starty + (u32)(edge - cliprect.min_x) * (u32)incxy;
        }
        u32 sx, sy;
        if (wraparound) { sx = (px >> 16) & xmask; sy = (py >> 16) & ymask; }
        else {
            if (!(px < widthshifted && py < heightshifted)) continue;
            sx = px >> 16; sy = py >> 16;
        }
        if (mosaic_counter == 0) {
            opaque = tilemap_pixel(tm, k, sx, sy, datasrc, tc);
            mosaic_counter = mosaic;
        } else mosaic_counter--;
        if (opaque) {
            // (alpha is always 0x80 on this hardware: plot's mode 3 is the 50% blend)
            if (drawformat >= 1 && drawformat <= 3) plot(dest, clut[datasrc], drawformat);
        }
    }
}

void draw_tilemap(int tm, int line) {
    const int global_dimensions = (m_videoregs[0x00] & 0x03000000) >> 24;
    const u16 tileregs = get_tileregs(tm);
    const u8 mosaic = (tileregs & 0xf000) >> 12;
    const u8 big = (tileregs >> 9) & 1;
    const u8 enable = (tileregs >> 6) & 1;
    const u8 wrap = (tileregs >> 8) & 1;
    if (!enable) return;
    // Diagnostics: env FATFURWA_HIDE_TM = bit mask of tilemap layers (0-3) to skip.
    static const int hide = getenv("FATFURWA_HIDE_TM") ? atoi(getenv("FATFURWA_HIDE_TM")) : 0;
    if (hide & (1 << tm)) return;

    const TilemapKind& k = global_dimensions == 0 ? (big ? TM_16x16 : TM_8x8) : (big ? TM_16x16_ALT : TM_8x8);
    Rect clip = g_visarea;
    clip.min_y = clip.max_y = line;
    clip.min_x -= g_ext; clip.max_x += g_ext;      // widescreen margins (0 normally)
    // g_edge_probe (prepare_wide_2d): only the columns stops_at_edges looks at, 8 each side of both screen edges.
    // A pixel depends only on its own column, except with mosaic, where it repeats the one at the start of its
    // block. Blocks are counted from the start of the drawing, or from x = 0 when that is in the margin
    // (tilemap_draw_roz_core_line), so a strip starts on a block boundary and comes out as in a full draw.
    auto core = [&](Rect r, int side) {
        if (g_edge_probe) {
            const int q = mosaic + 1, base = r.min_x >= 0 ? r.min_x : 0;
            for (int x0 : {-8, VIDEO_W - 8}) {
                const int x1 = x0 + 15;
                if (x0 >= base) x0 = base + (x0 - base) / q * q;
                Rect c = r;
                c.min_x = std::max(r.min_x, x0); c.max_x = std::min(r.max_x, x1);
                if (c.min_x <= c.max_x) tilemap_draw_roz_core_line(c, tm, k, wrap, get_blend_mode(tm), 0x80, mosaic, side, r.min_x);
            }
        } else tilemap_draw_roz_core_line(r, tm, k, wrap, get_blend_mode(tm), 0x80, mosaic, side, r.min_x);
    };
    if (m_videoregs[0x00] & 1) {   // "split" mode: two halves with different scroll offsets
        Rect r = clip; r.min_x = 256; r.max_x = std::min(511, g_visarea.max_x) + g_ext;
        core(r, 1);
        r.min_x = -g_ext; r.max_x = 255;
        core(r, 2);
    } else {
        core(clip, 0);
    }
}

// ---- sprites --------------------------------------------------------------------------------
void get_tile_details(bool chain, u16 spritenum, u8 xtile, u8 ytile, u8 xsize, u8 ysize, bool xflip, bool yflip,
                      u32& tileno, u16& pal, u8& gfxregion) {
    int offset;
    if (!xflip) offset = !yflip ? (xtile + (ytile * (xsize + 1))) : (xtile + ((ysize - ytile) * (xsize + 1)));
    else        offset = !yflip ? ((xsize - xtile) + (ytile * (xsize + 1))) : ((xsize - xtile) + ((ysize - ytile) * (xsize + 1)));
    const u32 s = chain ? (spritenum + offset) : spritenum;
    tileno = m_spriteram[(s * 8) + 4] & 0x0007ffff;
    pal = (m_spriteram[(s * 8) + 3] & 0x00ff0000) >> 16;
    if ((m_spriteregs[0] >> 23) & 1) gfxregion = 4;
    else { gfxregion = 5; tileno >>= 1; pal &= 0xf; }
    if (!chain) tileno += offset;
}

void zoom_transpen(int gfxn, u32 code, u32 color, int flipx, int flipy, s32 xpos, s32 ypos, s32 dx, u32 dstwidth,
                   u32 zval, bool zrev, bool blend, u16 group, bool checkerboard, u8 mosaic, u8& mosaic_count_x,
                   int curyy, u16& srcpix) {
    const Gfx& g = g_gfx[gfxn];
    code %= g.elements;
    color = g.granularity * (color % g.colors);
    if (blend) color |= 0x8000;
    color |= group;
    if (dstwidth < 1) return;
    if (ypos < g_visarea.min_y || ypos > g_visarea.max_y) return;

    s32 cursrcx = 0;
    if (flipx) { cursrcx = (dstwidth - 1) * dx; dx = -dx; }
    const int row = flipy ? ((15 - curyy) & 0xf) : (curyy & 0xf);
    u16* destptr = &m_sprite_bitmap[ypos * WIDE_W + WIDE_M];
    u16* destzptr = &m_sprite_zbuffer[ypos * WIDE_W + WIDE_M];

    for (s32 curx = 0; curx < (s32)dstwidth; curx++, cursrcx += dx) {
        const int xdrawpos = xpos + curx;
        if (!mosaic) srcpix = gfx_pixel(g, code, (cursrcx >> 16) & 0xf, row);
        else if (mosaic_count_x == 0) { srcpix = gfx_pixel(g, code, (cursrcx >> 16) & 0xf, row); mosaic_count_x = mosaic; }
        else mosaic_count_x--;
        if (checkerboard) {   // like MAME, this overwrites srcpix (matters with mosaic)
            if (curx & 1) { if (!(ypos & 1)) srcpix = 0; }
            else          { if (ypos & 1) srcpix = 0; }
        }
        const u16 pix = srcpix;
        if (xdrawpos > g_visarea.max_x + g_spr_ext || xdrawpos < g_visarea.min_x - g_spr_ext) continue;
        if (zrev ? (zval >= destzptr[xdrawpos]) : (zval < destzptr[xdrawpos])) {
            if (pix != 0) { destzptr[xdrawpos] = (u16)zval; destptr[xdrawpos] = (u16)(color + pix); }
        }
    }
}

void draw_sprite_line(s32 curyy, s16 ypos, s16 xpos, int chainx, s32 dx, int ytileblock, int chaini, int currentsprite,
                      int chainy, int xflip, int yflip, u16 zval, bool zsort, bool blend, u16 group, bool checkerboard, u8 mosaic) {
    u32 srcpix_x = 0;
    u16 srcpix = 0;
    u8 mosaic_count_x = 0;
    for (int xdrw = 0; xdrw <= chainx; xdrw++) {
        u32 dstwidth = 0;
        do { srcpix_x += dx; dstwidth++; } while (srcpix_x < 0x100000);
        srcpix_x &= 0x0fffff;
        u32 tileno; u16 pal; u8 gfxregion;
        get_tile_details(chaini, currentsprite, xdrw, ytileblock, chainx, chainy, xflip, yflip, tileno, pal, gfxregion);
        zoom_transpen(gfxregion, tileno, pal, xflip, yflip, xpos, ypos, dx, dstwidth, zval, zsort, blend, group,
                      checkerboard, mosaic, mosaic_count_x, curyy, srcpix);
        xpos += dstwidth;
    }
}

inline int sext(int v, int bits) { return (int)((unsigned)v << (32 - bits)) >> (32 - bits); }

// Draw lines y0..y1 in parallel (LinePool, below).
void run_lines(int y0, int y1, const std::function<void(int)>& fn);

struct SpriteJob {
    int currentsprite;
    int ystart, xpos, height;
    s32 dx, dy;
    int chainx, chainy, chaini, xflip, yflip;
    u16 zval;
    bool blend;
    u16 group;
    bool checkerboard;
    u8 mosaic;
};
std::vector<SpriteJob> g_sprite_jobs;
bool g_sprite_zsort = false;

// One screen line of every queued sprite, in sprite-list order (MAME's per-sprite row loop).
void draw_sprites_line(int y) {
    for (const SpriteJob& j : g_sprite_jobs) {
        const int curyy = y - j.ystart;
        if (curyy < 0 || curyy >= j.height) continue;
        // MAME's mosaic row counter: realline repeats each (mosaic + 1) rows.
        const int realline = j.mosaic ? curyy - curyy % (j.mosaic + 1) : curyy;
        const u32 full_srcpix_y2 = realline * j.dy;
        const int used_ysource_pos = full_srcpix_y2 >> 16;
        draw_sprite_line(used_ysource_pos & 0xf, (s16)y, (s16)j.xpos, j.chainx, j.dx, used_ysource_pos / 0x10, j.chaini,
                         j.currentsprite, j.chainy, j.xflip, j.yflip, j.zval, g_sprite_zsort, j.blend, j.group,
                         j.checkerboard, j.mosaic);
    }
}

// "HUD at the screen edges" (widescreen): how far to move one front-layer sprite sideways.
// This game's fight display, as sprites (FATFURWA_SPRITES=<frame> on a fight prints them as "[blk]" lines;
// places on the 512-wide screen, lines counted with the 16 hidden ones at the top; all priority group 1
// except the credit counts, group 0):
//   TIME and its count / INSERT COIN   x 60-218 and 316-448, lines 28-44
//   health bars and frames             x 36-244 and 284-492, lines 40-76
//   portraits                          x 12-44 and 480-512, lines 36-84
//   clock                              x 228-292, lines 32-80            (stays in the middle)
//   names                              x 84-196 and 332-444, lines 72-88
//   1P / CPU plates                    x 12-60 and 460-508, lines 74-90
//   round markers                      x 188-244 and 284-340, lines 88-120
//   power gauges                       x 12-124 and 388-500, lines 372-420
//   CREDITS                            x 18-114 and 404-500, lines 422-438
// Left-hand parts move left and right-hand parts move right by `shift`; the clock and anything across
// the middle stay. Nothing else moves (hit counts, effects, banners).
//   top band (ends by line 124):      left / right half, except what lies wholly in the clock's zone
//                                     (x 224-296: its second digit, 258-290; the round markers next to
//                                     it, 212-244 and 284-316, do move)
//   bottom band (starts at line 360): left / right half
// Only when the fight display is on screen (hud_on_screen): the how-to-play demo is an arena scene too.
int hud_shift_for(int x, int y, int w, int h, int shift) {
    if (x < 256 && x + w > 256) return 0;                 // across the middle
    const int cx = x + w / 2;
    if (y + h <= 124) return (x >= 224 && x + w <= 296) ? 0 : cx < 256 ? -shift : shift;
    if (y >= 360) return cx < 256 ? -shift : shift;
    return 0;
}

// The fight display is there when the health bars are: a sprite block at least 150 wide in the top band on
// each side of the middle (the bars' frames, 208 wide and 32 tall). At most 64 tall: the select screen's
// fighter pictures are as wide but 128-160 tall, and without that limit the select screen counted as a fight
// (3D wide behind a 4:3 picture, its bottom corners pushed out to the edges). FATFURWA_HUDWHY lists the blocks.
bool hud_on_screen() {
    const int spriteoffsx = (m_spriteregs[1] >> 0) & 0xffff, spriteoffsy = (m_spriteregs[1] >> 16) & 0xffff;
    bool left = false, right = false;
    int cur = 0;
    while (cur < (0xc000 / 4) / 8) {
        const u32* s = &m_spriteram[cur * 8];
        const int chainy = s[2] & 0xf, chainx = (s[2] & 0xf0) >> 4;
        const int next = !(s[2] & 0x100) ? cur + 1 : cur + (chainx + 1) * (chainy + 1);
        const u32 zoomx = s[1] & 0xffff, zoomy = s[1] >> 16;
        if (zoomx && zoomy && ((s[4] >> 20) & 7) <= 2) {
            const u8 zoom_shift = ((m_spriteregs[0] >> 27) & 1) ? 4 : 8;
            const s32 dx = (s32)zoomx << zoom_shift;
            const int w = (int)(((int64_t)(chainx + 1) * 0x100000 + dx - 1) / dx);
            const int h = (chainy + 1) * 16;
            const int x = sext((s16)((s[0] & 0xffff) + spriteoffsx), 10), y = sext((s16)((s[0] >> 16) + spriteoffsy), 10);
            static const bool why = getenv("FATFURWA_HUDWHY") != nullptr;   // diagnostics: the wide blocks seen
            if (why && w >= 150 && y >= 16 && y < 72)
                fprintf(stderr, "[hud] frame %u block x %d y %d w %d h %d group %u\n", hw_frame_number(), x, y, w, h, (s[4] >> 20) & 7);
            if (w >= 150 && h <= 64 && y >= 16 && y < 72) { if (x + w <= 256) left = true; else if (x >= 256) right = true; }
        }
        cur = next;
    }
    return left && right;
}

// The intro's letterbox: a bar at the top and one at the bottom, each a single sprite tile blown up 16 times or
// more across over the arcade's whole width (sprite 0 at y -34 and sprite 1 at y 402, tile 1, 32 times wider).
bool letterbox_bars() {
    const int spriteoffsx = (m_spriteregs[1] >> 0) & 0xffff, spriteoffsy = (m_spriteregs[1] >> 16) & 0xffff;
    const u8 zoom_shift = ((m_spriteregs[0] >> 27) & 1) ? 4 : 8;
    bool top = false, bottom = false;
    int cur = 0;
    while (cur < (0xc000 / 4) / 8) {
        const u32* s = &m_spriteram[cur * 8];
        const int chainy = s[2] & 0xf, chainx = (s[2] & 0xf0) >> 4;
        const int next = !(s[2] & 0x100) ? cur + 1 : cur + (chainx + 1) * (chainy + 1);
        const u32 zoomx = s[1] & 0xffff, zoomy = s[1] >> 16;
        if (zoomx && zoomy && chainx == 0) {
            const s32 dx = (s32)zoomx << zoom_shift, dy = (s32)zoomy << zoom_shift;
            const int x = sext((s16)((s[0] & 0xffff) + spriteoffsx), 10), y = sext((s16)((s[0] >> 16) + spriteoffsy), 10);
            const int w = (int)((0x100000 + dx - 1) / dx), h = (int)(((int64_t)(chainy + 1) * 0x100000 + dy - 1) / dy);
            if (dx <= 0x1000 && x <= 0 && x + w >= VIDEO_W) {
                if (y + h <= PICTURE_TOP + 120) top = true;
                else if (y >= PICTURE_TOP + PICTURE_H - 120) bottom = true;
            }
        }
        cur = next;
    }
    return top && bottom;
}

void draw_sprites_buffer(int hud_shift = 0) {
    if (hud_shift && !hud_on_screen()) hud_shift = 0;
    memset(m_sprite_bitmap, 0, sizeof(m_sprite_bitmap));
    const int spriteoffsx = (m_spriteregs[1] >> 0) & 0xffff;
    const int spriteoffsy = (m_spriteregs[1] >> 16) & 0xffff;
    const bool zsort = !((m_spriteregs[0] >> 24) & 1);
    for (auto& z : m_sprite_zbuffer) z = zsort ? 0x0000 : 0x07ff;
    g_sprite_jobs.clear();
    g_sprite_zsort = zsort;

    int nextsprite = 0, currentsprite = 0;
    while (currentsprite < (0xc000 / 4) / 8) {
        const u32* s = &m_spriteram[currentsprite * 8];
        const u16 zval = (s[2] & 0x07ff0000) >> 16;
        s16 ypos = (s[0] & 0xffff0000) >> 16;
        s16 xpos = (s[0] & 0x0000ffff) >> 0;
        xpos += spriteoffsx;
        ypos += spriteoffsy;
        xpos = sext(xpos, 10);
        ypos = sext(ypos, 10);

        const bool blend = s[4] & 0x00800000;
        const u16 group = (s[4] & 0x00700000) >> 8;
        const bool checkerboard = s[4] & 0x04000000;
        // (A stippled sprite, such as the white flash over a rage gauge, is left as the arcade draws it. Turning
        //  it into a 50% blend for the enhanced renderer was tried: the flash then covers the gauge under it
        //  completely, because the sprite layer keeps only one sprite per pixel.)
        const u8 mosaic = (s[4] & 0xf0000000) >> 28;
        const int yflip = (s[4] & 0x01000000) >> 24;
        const int xflip = (s[4] & 0x02000000) >> 25;
        const int chainy = s[2] & 0x0000000f;
        const int chainx = (s[2] & 0x000000f0) >> 4;
        const int chaini = s[2] & 0x00000100;
        nextsprite = !chaini ? currentsprite + 1 : currentsprite + ((chainx + 1) * (chainy + 1));

        const u32 zoomy = (s[1] & 0xffff0000) >> 16;
        const u32 zoomx = (s[1] & 0x0000ffff) >> 0;
        const u8 zoom_shift = ((m_spriteregs[0] >> 27) & 1) ? 4 : 8;
        if (!zoomx || !zoomy || (zsort && zval == 0)) { currentsprite = nextsprite; continue; }

        const s32 dx = zoomx << zoom_shift;
        const s32 dy = zoomy << zoom_shift;
        u32 full_srcpix_y = 0, full_dstheight = 0;
        do { full_srcpix_y += dy; full_dstheight++; } while (full_srcpix_y < (u32)((chainy + 1) * 0x100000) && full_dstheight < 4096);

        // Widescreen: a fight-display sprite (priority group 2: health bars, the tap-the-button icon...) that lies
        // wholly outside the arcade's 512 columns is one the game has parked out of sight (the tap icon waits at
        // x -152, 112 wide), not one meant to be seen: the widescreen sides would show part of it.
        if (g_spr_ext > 0 && group == 0x2000) {
            const int width = (int)(((int64_t)(chainx + 1) * 0x100000 + dx - 1) / dx);
            if (xpos + width <= 0 || xpos >= VIDEO_W) { currentsprite = nextsprite; continue; }
        }

        // MAME draws each sprite's rows here, top to bottom. We queue the sprite and draw all
        // sprites line by line below (in parallel); per line they're still drawn in this order,
        // so the z-buffer results are identical.
        const bool big = g_apply_sprite_treat && g_spr_treat != TREAT_NONE &&
                         std::find(g_spr_big.begin(), g_spr_big.end(), currentsprite) != g_spr_big.end();
        if (big && g_spr_treat == TREAT_ART) { currentsprite = nextsprite; continue; }   // drawn from the player's picture
        s32 jdx = dx;
        if (big) {                                        // widescreen: stretched sideways about the middle
            const float k = video_wide_factor();
            xpos = (s16)std::lround(256.0 + (xpos - 256.0) * k);
            jdx = std::max<s32>(1, (s32)std::lround(dx / k));
        } else if (g_spr_ext > 0 && chainx == 0 && dx <= 0x1000 &&
                   xpos <= 0 && xpos + (0x100000 + dx - 1) / dx >= VIDEO_W) {
            // Widescreen: one tile blown up 16 times or more across, over the arcade's whole width, is a solid
            // fill, not a picture: the intro's letterbox bars are two (one 16x16 tile 32 times wider, at the top
            // and the bottom, fading from black to grey as the Terry close-up turns into the demo fight). Drawn
            // over the wide width too, or the bars stopped at the old edges with the scene beside them.
            xpos = (s16)-g_spr_ext;
            jdx = std::max<s32>(1, 0x100000 / (VIDEO_W + 2 * g_spr_ext));
        } else if (hud_shift && group < 0x4000) {         // a front-layer sprite: part of the fight display?
            const int width = (int)(((int64_t)(chainx + 1) * 0x100000 + dx - 1) / dx);
            xpos = (s16)(xpos + hud_shift_for(xpos, ypos, width, (int)full_dstheight, hud_shift));
        }
        g_sprite_jobs.push_back({currentsprite, ypos, xpos, (int)full_dstheight, jdx, dy, chainx, chainy, chaini,
                                 xflip, yflip, zval, blend, group, checkerboard, mosaic});
        currentsprite = nextsprite;
    }
    run_lines(g_visarea.min_y, g_visarea.max_y, draw_sprites_line);
}

void mixsprites_test(u16 priority, int y) {
    const u8 spriteblendtype = (m_tcram[0x4c / 4] >> 16) & 1;
    const u16* src = &m_sprite_bitmap[y * WIDE_W + WIDE_M];
    u32* dst = &g_draw[y * g_stride + g_xoff];
    for (int x = g_visarea.min_x - g_ext; x <= g_visarea.max_x + g_ext; x++) {
        const u16 srcpix = src[x];
        if ((srcpix & 0x0fff) && (srcpix & 0x7000) == priority) {
            if (srcpix & 0x8000) plot(&dst[x], pal_main[srcpix & 0x0fff], spriteblendtype ? 3 : 2);
            else plot(&dst[x], pal_main[srcpix & 0x0fff], 1);
        }
    }
}

// ---- 3D layer composite (MAME screen_update middle part) ----------------------------------
u32 m_fbscroll0() { return hw_phys_words(0x30000008)[0]; }

// DEVIATION FROM MAME. MAME spreads the 512-line 3D buffer over the shown lines only (row = (line - top)
// * 512 / shown lines). This game shows lines 16-447 of the board's 448, and with MAME's way its 3D comes
// out 8 lines low and 4% short against the 2D picture. Here the buffer covers all 448 lines and the top 16
// are hidden like the 2D ones. The intro shows it: its letterboxed shots set a 3D window of +-144 lines,
// which then lines up exactly with the 2D black bars (lines 80-367); MAME's way left a 13-line strip at
// the top of every shot with the background but no 3D (Geese's legs cut off above the shins). The game's
// full-screen 3D window is +-224 lines too, i.e. all 448 lines. (NOTES.md, "intro letterbox".)
//
// The 3D shown is the frame finished at the previous vblank (g_3d_shown), not the one being drawn: see
// video_swap_3d.
static u16 g_3d_shown[512 * 512];
static bool g_shown_has_3d = true;       // g_3d_shown was drawn (else it's empty: Enhanced drew the picture)
bool g_picture_has_3d = true;            // the same, for the picture made this frame (video_picture_has_3d)
void draw_3d_layer() {
    const u16 palbase = ((m_tcram[0x4c / 4] >> 16) & 1) ? 0x800 : 0x000;
    const int ysize = g_visarea.max_y - g_visarea.min_y;
    if (!ysize || (fbcontrol(0) & 0x01)) return;
    int xscroll = (m_fbscroll0() >> 21);
    if (xscroll & 0x400) xscroll -= 0x800;
    xscroll += 256;
    // Diagnostics: FATFURWA_3D_HOLES=1 paints magenta wherever the 3D layer has nothing (gaps between polygons,
    // see-through texels), to tell those from dark texels.
    static const bool holes = getenv("FATFURWA_3D_HOLES") != nullptr;
    for (int y = g_visarea.min_y; y <= g_visarea.max_y; y++) {
        const int realy = y * 512 / VIDEO_H;
        if (holes) {
            const u16* s = &g_3d_shown[(realy & 0x1ff) * 512];
            for (int x = g_visarea.min_x; x <= g_visarea.max_x; x++)
                if (!(s[((g_visarea.min_x + x) + xscroll) & 0x1ff] & 0x07ff)) g_bitmap[y * VIDEO_W + x] = 0xFF00FF;
        }
        const u16* src = &g_3d_shown[(realy & 0x1ff) * 512];
        u32* dst = &g_bitmap[y * VIDEO_W + g_visarea.min_x];
        for (int x = g_visarea.min_x; x <= g_visarea.max_x; x++, dst++) {
            const u16 srcpix = src[((g_visarea.min_x + x) + xscroll) & 0x1ff];
            if (srcpix & 0x07ff) {
                if (srcpix & 0x0800) *dst = alpha_blend_r32(*dst, pal_3d[(srcpix & 0xf7ff) | palbase], 0x80);
                else *dst = pal_3d[(srcpix & 0xf7ff) | palbase];
            }
        }
    }
}

// ---- whole frame (MAME screen_update) ----------------------------------------------------------
void update_visarea() {
    const u16 min_x = (m_tcram[1] & 0xffff0000) >> 16, min_y = m_tcram[1] & 0xffff;
    const u16 max_x = (m_tcram[2] & 0xffff0000) >> 16, max_y = m_tcram[2] & 0xffff;
    if (max_x == 0 || max_y == 0) { m_screen_dis = true; return; }
    m_screen_dis = false;
    g_visarea = {min_x, std::min<int>(min_x + max_x - 1, VIDEO_W - 1), min_y, std::min<int>(min_y + max_y - 1, VIDEO_H - 1)};
    // The window shows the rows product.h names; say so if the game ever asks for others.
    static bool told = false;
    if (!told && (g_visarea.min_y != PICTURE_TOP || g_visarea.max_y != PICTURE_TOP + PICTURE_H - 1 || min_x != 0 || max_x != VIDEO_W)) {
        told = true;
        fprintf(stderr, "[video] frame %u: the game shows x %d-%d, y %d-%d; the window shows rows %d-%d\n", hw_frame_number(),
                g_visarea.min_x, g_visarea.max_x, g_visarea.min_y, g_visarea.max_y, PICTURE_TOP, PICTURE_TOP + PICTURE_H - 1);
    }
}

// ---- drawing lines in parallel -----------------------------------------------------------------
// Each screen line only reads shared state and writes its own line, so lines can be drawn on
// several CPU cores at once with exactly the same result.
class LinePool {
public:
    void run(int y0, int y1, const std::function<void(int)>& fn) {
        if (y1 < y0) return;
        start_workers();
        if (m_workers.empty()) { for (int y = y0; y <= y1; y++) fn(y); return; }
        {
            std::lock_guard<std::mutex> lk(m_mu);
            m_fn = &fn; m_next = y0; m_last = y1; m_busy = (int)m_workers.size(); m_gen++;
        }
        m_cv.notify_all();
        work();
        std::unique_lock<std::mutex> lk(m_mu);
        m_done_cv.wait(lk, [&] { return m_busy == 0; });
        m_fn = nullptr;
    }
    ~LinePool() {
        { std::lock_guard<std::mutex> lk(m_mu); m_quit = true; m_gen++; }
        m_cv.notify_all();
        for (auto& t : m_workers) t.join();
    }
private:
    void start_workers() {
        if (m_started) return;
        m_started = true;
        unsigned n = std::thread::hardware_concurrency();
        n = n > 1 ? std::min(n - 1, 7u) : 0;    // the calling thread works too
        for (unsigned i = 0; i < n; i++) m_workers.emplace_back([this] { loop(); });
    }
    void work() {
        for (;;) {
            const int y = m_next.fetch_add(1);
            if (y > m_last) break;
            (*m_fn)(y);
        }
    }
    void loop() {
        uint64_t seen = 0;
        for (;;) {
            {
                std::unique_lock<std::mutex> lk(m_mu);
                m_cv.wait(lk, [&] { return m_gen != seen; });
                seen = m_gen;
                if (m_quit) return;
            }
            work();
            std::lock_guard<std::mutex> lk(m_mu);
            if (--m_busy == 0) m_done_cv.notify_one();
        }
    }
    std::vector<std::thread> m_workers;
    std::mutex m_mu;
    std::condition_variable m_cv, m_done_cv;
    const std::function<void(int)>* m_fn = nullptr;
    std::atomic<int> m_next{0};
    int m_last = 0, m_busy = 0;
    uint64_t m_gen = 0;
    bool m_quit = false, m_started = false;
};
LinePool g_lines;
void run_lines(int y0, int y1, const std::function<void(int)>& fn) { g_lines.run(y0, y1, fn); }

// One line of a layer picture prepared by prepare_wide_2d, put down the way the layer itself would have been.
void blit_wide_line(const u32* src, int y) {
    const u32* row = &src[y * WIDE_W + WIDE_M];
    u32* dst = &g_draw[y * g_stride + g_xoff];
    for (int x = -g_ext; x < VIDEO_W + g_ext; x++) {
        const u32 v = row[x], a = v >> 24;
        if (a) plot(&dst[x], v & 0xFFFFFFu, a == 0xFF ? 1 : a == 0x80 ? 2 : 3);
    }
}

inline void draw_layer_line(int j, int y) {
    if (g_use_layer_px && g_layer_treat[j] != TREAT_NONE) blit_wide_line(g_layer_px[j], y);
    else draw_tilemap(j, y);
}

inline void mix_sprites_line(u16 prio, int y) {
    mixsprites_test(prio, y);
    if (g_use_layer_px && g_spr_treat == TREAT_ART && prio == g_spr_prio) blit_wide_line(g_spr_px, y);
}

void draw_back_line(int y) {
    for (int i = 0x1f; i >= 0x10; i--) {
        for (int j = 0; j < 4; j++) if ((get_tileregs(j) & 0x1f) == i) draw_layer_line(j, y);
        if ((i & 3) == 0) mix_sprites_line((u16)((i / 4) << 12), y);
    }
}

void draw_front_line(int y) {
    for (int i = 0x0f; i >= 0x00; i--) {
        for (int j = 0; j < 4; j++) if ((get_tileregs(j) & 0x1f) == i) draw_layer_line(j, y);
        if ((i & 3) == 0) mix_sprites_line((u16)((i / 4) << 12), y);
    }
}

// The raster split (Fatal Fury: Wild Ambition's floor): rows above g_split_row are drawn with the video
// registers as they were when the raster interrupt came (g_regs_top), the rest with the current ones.
// No split this frame: g_split_row = -1. The registers are swapped between the two runs, never during one.
u32 g_regs_top[0x40];
int g_split_row = -1;
void run_split_lines(void (*fn)(int)) {
    const int lo = g_visarea.min_y, hi = g_visarea.max_y;
    if (g_split_row <= lo || g_split_row > hi) { g_lines.run(lo, hi, fn); return; }
    u32* live = m_videoregs;
    m_videoregs = g_regs_top;
    g_lines.run(lo, g_split_row - 1, fn);
    m_videoregs = live;
    g_lines.run(g_split_row, hi, fn);
}

void draw_front_layers() { run_split_lines(draw_front_line); }

} // namespace (reopened below)
void video_raster_split(int row) {
    memcpy(g_regs_top, m_videoregs, sizeof g_regs_top);
    g_split_row = row;
}
namespace {

// Draw into one of the wide layers / back into the normal picture.
void draw_to_wide(u32* buf) { g_draw = buf; g_stride = WIDE_W; g_xoff = WIDE_M; g_ext = WIDE_M; }
void draw_to_picture() { g_draw = g_bitmap; g_stride = VIDEO_W; g_xoff = 0; g_ext = 0; g_over_mode = false; }

void save_bmp(const std::string& path);

// Debug: FATFURWA_WIDE2D=<folder> (in a widescreen window). In widescreen the 2D layers are drawn with extra
// columns at each side. A 2D graphic made for the arcade's 512-pixel screen stops dead at the old left or
// right edge: there is picture in the last columns inside the 4:3 area and nothing in the first columns
// outside it. Each frame this counts the lines where that happens, for the layers in front of the 3D and
// the ones behind it, and when a pattern not seen before turns up it prints a line and saves the arcade
// picture of that frame to the folder. For listing what would need widescreen artwork.
void log_wide_overlays(u32 fill) {
    static const char* dir = getenv("FATFURWA_WIDE2D");
    if (!dir || !g_arena) return;
    static std::set<uint64_t> seen;
    const int in_l = WIDE_M, in_r = WIDE_M + VIDEO_W - 8, out_l = WIDE_M - 8, out_r = WIDE_M + VIDEO_W;
    for (int layer = 0; layer < 2; layer++) {
        const u32* buf = layer ? g_below_w : g_over_w;
        auto filled = [&](int y, int x0) {
            for (int x = x0; x < x0 + 8; x++) {
                const u32 v = buf[y * WIDE_W + x];
                if (layer ? ((v & 0xFFFFFF) != (fill & 0xFFFFFF)) : (v >> 24) != 0) return true;
            }
            return false;
        };
        int rows_l = 0, rows_r = 0, y0 = VIDEO_H, y1 = 0;
        uint64_t bands = 0;
        for (int y = g_visarea.min_y; y <= g_visarea.max_y; y++) {
            const bool l = filled(y, in_l) && !filled(y, out_l), r = filled(y, in_r) && !filled(y, out_r);
            rows_l += l; rows_r += r;
            if (l || r) { y0 = std::min(y0, y); y1 = std::max(y1, y); }
            if (l) bands |= 1ull << (y / 32);
            if (r) bands |= 1ull << (20 + y / 32);
        }
        if (rows_l + rows_r < 48) continue;
        const uint64_t sig = bands | (uint64_t)layer << 62;
        if (!seen.insert(sig).second) continue;
        fprintf(stderr, "[wide2d] frame %u: %s the 3D, cut at the left edge on %d lines and the right on %d (lines %d-%d)\n",
                hw_frame_number(), layer ? "behind" : "in front of", rows_l, rows_r, y0, y1);
        char name[64];
        snprintf(name, sizeof name, "/wide2d_%05u_%s.bmp", hw_frame_number(), layer ? "back" : "front");
        save_bmp(std::string(dir) + name);
    }
}

// Art extraction: FATFURWA_EXTRACT=<folder>. For the owner's own use (making widescreen versions of the
// game's screen-filling 2D graphics from their own ROMs); nothing it writes is ever part of the project.
// In an arena scene, each tilemap layer that is switched on is drawn once more by itself into an empty
// 512 x VIDEO_H picture, and kept if it is a big graphic: it covers an eighth of the screen or more, or it
// reaches both side edges on 48 lines or more. Each different picture is saved once, as a 32-bit .bmp
// whose top byte says how the pixel is combined with what is behind it (FF solid, C0 half see-through,
// 80 added on, 00 nothing). Frames that follow one another get the same sequence number, so an
// animation's frames stay together: seqNNN_layerJ_frameFFFFF.bmp. tools/extract_art.py runs the
// fights and turns the files into PNGs.
uint32_t extract_next_seq() { static uint32_t n = 0; return ++n; }
// Who is fighting (fighter number and version of each side), so tools/extract_art.py can work out
// whose picture a fighter-specific graphic is: the one fighter present every time it was seen.
// STILL SAMSHO 64'S ADDRESSES (only used with FATFURWA_EXTRACT; find Fatal Fury's before using it).
// The second fighter is read from 0x8006A508, the opponent actually in the arena (11 Yuga, 12 Gandara,
// 13 the puppet boss): the chosen-fighter word at 0x8006A864 keeps the ladder's opponent when a debug dip
// or the boss ladder puts someone else there.
const char* extract_who() {
    static char t[48];
    snprintf(t, sizeof t, "who %u.%u/%u.%u", hw_ram_byte(0x8006A863), hw_ram_byte(0x8006A89B),
             hw_ram_byte(0x8006A50B), hw_ram_byte(0x8006A89F));
    return t;
}
void extract_art() {
    static const char* dir = getenv("FATFURWA_EXTRACT");
    if (!dir || !g_arena) return;
    static std::vector<u32> buf((size_t)VIDEO_W * VIDEO_H);
    static std::set<uint64_t> seen;
    static uint32_t last_frame[4] = {}, seq[4] = {};
    static int saved = 0, seq_saved[4] = {};
    static u16 seq_regs[4] = {};
    const uint32_t frame = hw_frame_number();
    u32* const keep_draw = g_draw;
    const int keep_stride = g_stride, keep_xoff = g_xoff, keep_ext = g_ext;
    const bool keep_over = g_over_mode;
    for (int j = 0; j < 4; j++) {
        if (!((get_tileregs(j) >> 6) & 1)) continue;
        // Layers behind the 3D count too: the red screen and the night sky of a finishing blow are there.
        // So is the stage's own backdrop, which the game redraws at every step: see the limit below.
        std::fill(buf.begin(), buf.end(), 0u);
        g_draw = buf.data(); g_stride = VIDEO_W; g_xoff = 0; g_ext = 0; g_over_mode = true;
        g_lines.run(g_visarea.min_y, g_visarea.max_y, [j](int y) { draw_tilemap(j, y); });
        size_t covered = 0;
        int edge_l = 0, edge_r = 0;
        uint64_t h = 1469598103934665603ull;
        for (int y = 0; y < VIDEO_H; y++) {
            const u32* row = &buf[(size_t)y * VIDEO_W];
            bool l = false, r = false;
            for (int x = 0; x < VIDEO_W; x++) {
                const u32 v = row[x];
                if (v >> 24) { covered++; if (x < 8) l = true; if (x >= VIDEO_W - 8) r = true; }
                h = (h ^ v) * 1099511628211ull;
            }
            edge_l += l; edge_r += r;
        }
        const bool big = covered * 8 >= (size_t)VIDEO_W * VIDEO_H || (edge_l >= 48 && edge_r >= 48);
        if (!big) continue;
        const u32* sc = &m_videoram[(0x40000 + (get_scrollbase(j) << 4)) / 4];     // x, x middle, y, y middle
        // A new run of frames: the layer was not a big picture for a moment, or its settings changed (the
        // finishing-blow sky takes over the layer the stage backdrop was on, with other settings).
        if (frame - last_frame[j] > 6 || !seq[j] || seq_regs[j] != get_tileregs(j)) {
            seq[j] = extract_next_seq();
            seq_saved[j] = 0;
            seq_regs[j] = get_tileregs(j);
        }
        last_frame[j] = frame;
        // A piece of the stage (backdrop, a tree in front) is a new picture at every step for a whole fight.
        // 150 pictures of one run of frames are kept; tools/extract_art.py takes a run that long for stage
        // scenery and keeps a few samples. No screen graphic seen so far has half as many.
        if (seq_saved[j] >= 150) continue;
        if (!seen.insert(h).second || saved >= 20000) continue;
        saved++;
        seq_saved[j]++;
        char name[96];
        snprintf(name, sizeof name, "/seq%03u_layer%d_frame%05u.bmp", seq[j], j, frame);
        FILE* f = fopen((std::string(dir) + name).c_str(), "wb");
        if (!f) continue;
        const uint32_t img = (uint32_t)(VIDEO_W * VIDEO_H * 4);
        uint8_t hd[54] = {'B', 'M'};
        auto put32 = [&](int at, uint32_t v) { for (int i = 0; i < 4; i++) hd[at + i] = (uint8_t)(v >> (8 * i)); };
        put32(2, 54 + img); put32(10, 54); put32(14, 40); put32(18, (uint32_t)VIDEO_W); put32(22, (uint32_t)-VIDEO_H);
        hd[26] = 1; hd[28] = 32; put32(34, img);
        fwrite(hd, 1, 54, f);
        fwrite(buf.data(), 1, img, f);
        fclose(f);
        fprintf(stderr, "[extract] frame %u layer %d seq %u regs %04X covers %d%% edges %d/%d %s at %08X.%08X zoom %08X.%08X moved %d\n",
                frame, j, seq[j], get_tileregs(j), (int)(covered * 100 / ((size_t)VIDEO_W * VIDEO_H)), edge_l, edge_r,
                extract_who(), (unsigned)sc[0], (unsigned)sc[2], (unsigned)(sc[1] - sc[0]), (unsigned)(sc[3] - sc[2]), seq_saved[j]);
    }
    g_draw = keep_draw; g_stride = keep_stride; g_xoff = keep_xoff; g_ext = keep_ext; g_over_mode = keep_over;
}

// The other half of the extraction: big sprites. The fight display (bars, names, gauges) is sprites too,
// all of them small; an effect is big. So the sprites that cover a twelfth of the screen or more, or are
// 400 pixels wide or 300 tall, are drawn again by themselves, as they are on screen (place and zoom), and
// the picture saved once per different picture as seqNNN_layerS_frameFFFFF.bmp. Called when the frame's
// own drawing is finished: it uses the sprite buffers, which the next frame rebuilds.
void extract_sprites() {
    static const char* dir = getenv("FATFURWA_EXTRACT");
    if (!dir || !g_arena) return;
    static std::vector<u32> buf((size_t)VIDEO_W * VIDEO_H);
    static std::set<uint64_t> seen;
    static uint32_t last_frame = 0, seq = 0;
    static int saved = 0;
    std::vector<SpriteJob> big;
    unsigned groups = 0, zlo = 0xffff, zhi = 0;
    for (const SpriteJob& j : g_sprite_jobs) {
        const int w = (int)(((int64_t)(j.chainx + 1) * 0x100000 + j.dx - 1) / j.dx), h = j.height;
        const bool is_big = (int64_t)w * h * 12 >= (int64_t)VIDEO_W * VIDEO_H || w >= 400 || h >= 300;
        if (is_big && (j.zval >= 0x700 || (int64_t)w * h * 2 >= (int64_t)VIDEO_W * VIDEO_H)) {
            big.push_back(j);
            groups |= 1u << (j.group >> 12);
            zlo = std::min<unsigned>(zlo, j.zval); zhi = std::max<unsigned>(zhi, j.zval);
        }
    }
    if (big.empty()) return;
    g_sprite_jobs.swap(big);
    memset(m_sprite_bitmap, 0, sizeof(m_sprite_bitmap));
    for (auto& z : m_sprite_zbuffer) z = g_sprite_zsort ? 0x0000 : 0x07ff;
    const int keep_ext = g_spr_ext;
    g_spr_ext = 0;
    run_lines(g_visarea.min_y, g_visarea.max_y, draw_sprites_line);
    g_spr_ext = keep_ext;
    g_sprite_jobs.swap(big);
    const u8 spriteblendtype = (m_tcram[0x4c / 4] >> 16) & 1;
    uint64_t h = 1469598103934665603ull;
    size_t covered = 0;
    for (int y = 0; y < VIDEO_H; y++)
        for (int x = 0; x < VIDEO_W; x++) {
            const u16 px = m_sprite_bitmap[y * WIDE_W + WIDE_M + x];
            u32 v = 0;
            if (px & 0x0fff) {
                v = (pal_main[px & 0x0fff] & 0xFFFFFFu) | (!(px & 0x8000) ? OVER_OPAQUE : spriteblendtype ? OVER_HALF : OVER_ADD);
                covered++;
            }
            buf[(size_t)y * VIDEO_W + x] = v;
            h = (h ^ v) * 1099511628211ull;
        }
    if (covered * 40 < (size_t)VIDEO_W * VIDEO_H) return;       // next to nothing of it is on screen
    const uint32_t frame = hw_frame_number();
    if (frame - last_frame > 6 || !seq) seq = extract_next_seq();
    last_frame = frame;
    if (!seen.insert(h).second || saved >= 20000) return;
    saved++;
    char name[96];
    snprintf(name, sizeof name, "/seq%03u_layerS_frame%05u.bmp", seq, frame);
    FILE* f = fopen((std::string(dir) + name).c_str(), "wb");
    if (!f) return;
    const uint32_t img = (uint32_t)(VIDEO_W * VIDEO_H * 4);
    uint8_t hd[54] = {'B', 'M'};
    auto put32 = [&](int at, uint32_t v) { for (int i = 0; i < 4; i++) hd[at + i] = (uint8_t)(v >> (8 * i)); };
    put32(2, 54 + img); put32(10, 54); put32(14, 40); put32(18, (uint32_t)VIDEO_W); put32(22, (uint32_t)-VIDEO_H);
    hd[26] = 1; hd[28] = 32; put32(34, img);
    fwrite(hd, 1, 54, f);
    fwrite(buf.data(), 1, img, f);
    fclose(f);
    fprintf(stderr, "[extract] frame %u layer S seq %u regs 0000 covers %d%% edges 0/0 %s at %08X.%08X zoom 0.0 moved 0\n", frame, seq,
            (int)(covered * 100 / ((size_t)VIDEO_W * VIDEO_H)), extract_who(), groups, (zlo << 16) | zhi);
}

// A big front sprite: as extract_sprites (a twelfth of the screen, 400 wide or 300 tall; drawn at the very
// front, or half the screen at any depth). The fight display's sprites are all smaller.
bool is_big_front_sprite(const SpriteJob& j) {
    const int w = (int)(((int64_t)(j.chainx + 1) * 0x100000 + j.dx - 1) / j.dx), h = j.height;
    const bool is_big = (int64_t)w * h * 12 >= (int64_t)VIDEO_W * VIDEO_H || w >= 400 || h >= 300;
    return is_big && (j.zval >= 0x700 || (int64_t)w * h * 2 >= (int64_t)VIDEO_W * VIDEO_H);
}

// Does this wide picture stop dead at the arcade's screen edges? On the lines where it has something in the
// last 8 columns inside the 4:3 area, nothing in the 8 columns just outside: on 48 lines or more at each side,
// and on 90% of the lines that reach an edge at all. (A stage layer goes on past the edges by itself.)
bool stops_at_edges(const u32* buf, bool one_side) {
    int dead_l = 0, dead_r = 0, reach = 0, dead = 0;
    auto any = [&](int y, int x0) {
        const u32* r = &buf[y * WIDE_W + x0];
        for (int x = 0; x < 8; x++) if (r[x] >> 24) return true;
        return false;
    };
    for (int y = g_visarea.min_y; y <= g_visarea.max_y; y++) {
        const bool in_l = any(y, WIDE_M), in_r = any(y, WIDE_M + VIDEO_W - 8);
        const bool l = in_l && !any(y, WIDE_M - 8), r = in_r && !any(y, WIDE_M + VIDEO_W);
        reach += in_l + in_r; dead += l + r;
        dead_l += l; dead_r += r;
    }
    const bool sides = one_side ? (dead_l >= 48 || dead_r >= 48) : (dead_l >= 48 && dead_r >= 48);
    return sides && dead * 10 >= reach * 9;
}
bool stops_at_edges(const u32* buf) { return stops_at_edges(buf, false); }

// A picture cut off at only one edge (a portrait at one side of the screen) counts as well, except on a stage's
// own scenery. Fatal Fury's arena layers all wrap around (layer setting bit 8: 0FD1, 0FD6, 17DB in Cosmic
// Bowling) and scroll with the camera, so a piece of scenery that ends at one edge is part of the stage; only a
// layer that doesn't wrap (the screen layer, 0860) can hold a picture cut at one side.
bool stage_scenery_regs(u16 r) { return (r >> 8) & 1; }

// Put the player's picture (VIDEO_H lines, `w` wide, centred) into a wide buffer.
void place_art(u32* buf, const u32* art, int w) {
    memset(buf, 0, sizeof(u32) * WIDE_W * VIDEO_H);
    const int x0 = WIDE_M + 256 - w / 2;
    for (int y = 0; y < VIDEO_H; y++)
        for (int x = 0; x < w; x++) {
            const int c = x0 + x;
            if (c >= 0 && c < WIDE_W) buf[y * WIDE_W + c] = art[(size_t)y * w + x];
        }
}

// Stretch a wide buffer's middle 512 columns sideways about the screen's middle, k times.
void stretch_wide(u32* buf, float k) {
    run_lines(0, VIDEO_H - 1, [buf, k](int y) {
        u32 mid[VIDEO_W];
        u32* row = &buf[y * WIDE_W];
        memcpy(mid, row + WIDE_M, sizeof mid);
        for (int c = 0; c < WIDE_W; c++) {
            // (a column a hair outside the picture takes its edge pixel: rounding left the window's outermost
            // column empty, a line down the left edge on the intro's blue "WILD AMBITION" screen)
            const int sx = (int)std::floor(256.0f + ((float)(c - WIDE_M) + 0.5f - 256.0f) / k);
            row[c] = (sx >= -2 && sx < VIDEO_W + 2) ? mid[std::clamp(sx, 0, VIDEO_W - 1)] : 0;
        }
    });
}

// "Edges stretched": the middle of the picture stays as drawn and only the outer EDGE_SRC columns
// on each side are pulled out to the width on screen (k times the arcade's).
constexpr int EDGE_SRC = 86;
void stretch_edges(u32* buf, float k) {
    const float extra = (k - 1.0f) * 256.0f;                  // new columns on each side
    run_lines(0, VIDEO_H - 1, [buf, extra](int y) {
        u32 mid[VIDEO_W];
        u32* row = &buf[y * WIDE_W];
        memcpy(mid, row + WIDE_M, sizeof mid);
        const float s = (float)EDGE_SRC / ((float)EDGE_SRC + extra);
        for (int c = 0; c < WIDE_W; c++) {
            const float x = (float)(c - WIDE_M) + 0.5f;           // screen column, arcade units
            float sx;
            if (x < EDGE_SRC) sx = (x + extra) * s;                // -extra..EDGE_SRC -> 0..EDGE_SRC
            else if (x > VIDEO_W - EDGE_SRC) sx = VIDEO_W - (VIDEO_W + extra - x) * s;
            else sx = x;
            const int i = (int)std::floor(sx);
            row[c] = (x >= -extra - 2 && x < VIDEO_W + extra + 2) ? mid[std::clamp(i, 0, VIDEO_W - 1)] : 0;
        }
    });
}

// Which kind of full-screen picture this is, for the Widescreen page's choice per kind. Known pictures are
// listed by their fingerprint (wide_art_key) in wide_kinds.inc, made from the art rip (tools/wide_kinds.py).
// A picture not in the list that comes straight after one that was, in the same place, is taken as more of
// it (the rip doesn't have every frame of a fade); otherwise it counts as "everything else".
enum { WIDE_KIND_OTHER, WIDE_KIND_SPECIAL, WIDE_KIND_CLASH, WIDE_KIND_ROUND_WON, WIDE_KIND_SUPER,
       WIDE_KIND_DECIDED, WIDE_KIND_END_OF_MATCH, WIDE_KIND_BACKGROUND };
struct WideKind { uint64_t key; u8 kind; };
const WideKind k_wide_kinds[] = {
#include "wide_kinds.inc"
};
int wide_kind_of(int slot, uint64_t key) {           // slot: tilemap layer 0-3, 4 = the big front sprites
    static int last_kind[5];
    static u32 last_frame[5];
    const WideKind* e = std::lower_bound(std::begin(k_wide_kinds), std::end(k_wide_kinds), key,
                                         [](const WideKind& w, uint64_t k) { return w.key < k; });
    const u32 now = hw_frame_number();
    int kind = WIDE_KIND_OTHER;
    if (e != std::end(k_wide_kinds) && e->key == key) kind = e->kind;
    else if (last_kind[slot] && now - last_frame[slot] <= 2) kind = last_kind[slot];
    last_kind[slot] = kind;
    last_frame[slot] = now;
    return kind;
}

// "Faces moved out" (sword clash): the left half of the picture slides out to the new left edge and the right
// half to the new right edge, both as drawn; the middle between them is left clear for the fight.
void split_to_edges(u32* buf, float k) {
    const int extra = (int)std::lround((k - 1.0f) * 256.0f);
    run_lines(0, VIDEO_H - 1, [buf, extra](int y) {
        u32 mid[VIDEO_W];
        u32* row = &buf[y * WIDE_W];
        memcpy(mid, row + WIDE_M, sizeof mid);
        for (int c = 0; c < WIDE_W; c++) {
            const int x = c - WIDE_M;
            const int sx = x < VIDEO_W / 2 ? x + extra : x - extra;
            const bool ok = x < VIDEO_W / 2 ? (sx >= 0 && sx < VIDEO_W / 2) : (sx >= VIDEO_W / 2 && sx < VIDEO_W);
            row[c] = ok ? mid[sx] : 0;
        }
    });
}

// Does the picture fill the middle of the screen (columns 240-271) on a third of the lines or more? The white
// flash just before the sword-clash faces does; the faces themselves leave the middle clear.
static bool fills_middle(const u32* buf) {
    int n = 0;
    for (int y = 0; y < VIDEO_H; y++) {
        const u32* r = &buf[y * WIDE_W + WIDE_M + 240];
        for (int x = 0; x < 32; x++) if (r[x] >> 24) { n++; break; }
    }
    return n * 3 >= VIDEO_H;
}

void widen_buffer(u32* buf, float k, int mode) {
    if (mode == 3 && !fills_middle(buf)) split_to_edges(buf, k);   // (a picture across the middle: stretched)
    else if (mode == 3) stretch_wide(buf, k);
    else if (mode == 2) stretch_edges(buf, k);
    else stretch_wide(buf, k);
}

// Decide this frame's treatment of every tilemap layer and of the big front sprites (see g_widen2d_wanted).
// Leaves g_sprite_jobs as the normal sprite list. true = something is treated.
static bool PicProfOn() { static const bool v = getenv("FATFURWA_PICPROF") != nullptr; return v; }
double g_pw_t[8];   // (FATFURWA_PICPROF) prepare_wide_2d: layers, sprite buffer, rest, big draw, big colour, frames with big
bool prepare_wide_2d() {
    const bool prof = PicProfOn();
    auto pw0 = prof ? std::chrono::steady_clock::now() : std::chrono::steady_clock::time_point{};
    auto pw_mark = [&](int i) {
        if (!prof) return;
        const auto n = std::chrono::steady_clock::now(); g_pw_t[i] += std::chrono::duration<double>(n - pw0).count(); pw0 = n;
    };
    for (int& t : g_layer_treat) t = TREAT_NONE;
    g_spr_treat = TREAT_NONE;
    g_spr_big.clear();
    const float k = video_wide_factor();
    if (!g_widen2d_wanted || !g_arena || k <= 1.001f) return false;
    const bool art = wide_art_active();
    // Every kind left at Arcade 4:3 and no replacement pictures: nothing can be treated, so nothing to look at.
    if (!art && std::all_of(g_widen2d_mode, g_widen2d_mode + 8, [](int m) { return m == 0; })) return false;
    static const bool probe_check = getenv("FATFURWA_PROBE_CHECK") != nullptr;
    bool any = false;
    u32* const keep_draw = g_draw;
    const int keep_stride = g_stride, keep_xoff = g_xoff, keep_ext = g_ext;
    const bool keep_over = g_over_mode;
    // With the floor's raster split, the rows above it use the registers from the interrupt (run_split_lines):
    // a layer counts if it is on in either part, and is drawn the way the screen draws it.
    const bool split_now = g_split_row > g_visarea.min_y && g_split_row <= g_visarea.max_y;
    static int s_layer;
    // The edge columns of all the layers, for the look at the edges below (one pass over the lines).
    const bool probed = !art;
    static u32 (*probe_copy)[WIDE_W * VIDEO_H] = probe_check ? new u32[4][WIDE_W * VIDEO_H] : nullptr;
    if (probed) {
        g_stride = WIDE_W; g_xoff = WIDE_M; g_ext = WIDE_M; g_over_mode = true;
        g_edge_probe = true;
        run_split_lines([](int y) {
            for (int j = 0; j < 4; j++) {
                u32* row = &g_layer_px[j][y * WIDE_W];
                memset(row + WIDE_M - 8, 0, 16 * sizeof(u32));
                memset(row + WIDE_M + VIDEO_W - 8, 0, 16 * sizeof(u32));
                draw_tilemap(j, y);   // (into g_layer_px[j]: see tilemap_draw_roz_core_line)
            }
        });
        g_edge_probe = false;
        if (probe_check) memcpy(probe_copy, g_layer_px, sizeof g_layer_px);   // (checked against full draws below)
    }
    for (int j = 0; j < 4; j++) {
        u16 regs = get_tileregs(j);
        if (split_now && !((regs >> 6) & 1)) {
            u32* live = m_videoregs; m_videoregs = g_regs_top; regs = get_tileregs(j); m_videoregs = live;
        }
        if (!((regs >> 6) & 1)) continue;
        u32* buf = g_layer_px[j];
        g_draw = buf; g_stride = WIDE_W; g_xoff = WIDE_M; g_ext = WIDE_M; g_over_mode = true;
        s_layer = j;
        // Without a replacement picture, a layer is only treated if it stops dead at the screen edges. Most don't
        // (the stage scenery runs on), so look at the edge columns first and draw the whole layer only if it does:
        // drawing every layer in full each frame was the slowest part of a widescreen fight on older processors
        // (GitHub ReFury #2).
        // (The edge columns of every layer were drawn above, in one go.)
        if (probed && !probe_check && !stops_at_edges(buf, !stage_scenery_regs(regs)) && !getenv("FATFURWA_WIDE_TEST")) continue;
        memset(buf, 0, sizeof g_layer_px[j]);
        run_split_lines([](int y) { draw_tilemap(s_layer, y); });
        if (probe_check && !art) {   // (FATFURWA_PROBE_CHECK) the edge columns alone give the same answer?
            const u32* const strip = probe_copy[j];
            static unsigned checked = 0, differ = 0;
            checked++;
            bool same = stops_at_edges(strip, !stage_scenery_regs(regs)) == stops_at_edges(buf, !stage_scenery_regs(regs));
            for (int y = g_visarea.min_y; y <= g_visarea.max_y && same; y++)
                for (const int x0 : {WIDE_M - 8, WIDE_M + VIDEO_W - 8})
                    if (memcmp(&strip[y * WIDE_W + x0], &buf[y * WIDE_W + x0], 16 * sizeof(u32))) same = false;
            if (!same) {
                differ++;
                static int shown = 0;
                if (shown++ < 12) {
                    int fy = -1, fx = -1;
                    for (int y = g_visarea.min_y; y <= g_visarea.max_y && fy < 0; y++)
                        for (int x = 0; x < WIDE_W; x++)
                            if ((x >= WIDE_M - 8 && x < WIDE_M + 8) || (x >= WIDE_M + VIDEO_W - 8 && x < WIDE_M + VIDEO_W + 8))
                                if (strip[y * WIDE_W + x] != buf[y * WIDE_W + x]) { fy = y; fx = x - WIDE_M; break; }
                    fprintf(stderr, "[probe diff] frame %u L%d regs %04X live %04X split %d vr0 %08X decide %d/%d first y %d x %d strip %08X full %08X\n",
                            hw_frame_number(), j, regs, get_tileregs(j), (int)split_now, m_videoregs[0],
                            (int)stops_at_edges(strip, !stage_scenery_regs(regs)), (int)stops_at_edges(buf, !stage_scenery_regs(regs)),
                            fy, fx, fy >= 0 ? strip[fy * WIDE_W + fx + WIDE_M] : 0, fy >= 0 ? buf[fy * WIDE_W + fx + WIDE_M] : 0);
                }
            }
            if (checked % 600 == 0) fprintf(stderr, "[probe check] %u layers checked, %u differ\n", checked, differ);
        }
        int aw = 0;
        const u32* a = art ? wide_art_find(wide_art_key(buf + WIDE_M, WIDE_W), &aw) : nullptr;
        if (a) {
            place_art(buf, a, aw); g_layer_treat[j] = TREAT_ART; any = true;
            static int told = 0;
            if (told++ < 40) fprintf(stderr, "[wide art] frame %u: layer %d from your picture\n", hw_frame_number(), j);
        }
        else if (getenv("FATFURWA_WIDE_TEST") && (fprintf(stderr, "[layer] frame %u layer %d regs %04X stops %d one %d kind %d\n", hw_frame_number(), j, regs, (int)stops_at_edges(buf), (int)stops_at_edges(buf, true), wide_kind_of(j, wide_art_key(buf + WIDE_M, WIDE_W))), false)) {}
        else if (stops_at_edges(buf, !stage_scenery_regs(regs))) {
            const int mode = g_widen2d_mode[wide_kind_of(j, wide_art_key(buf + WIDE_M, WIDE_W))];
            if (mode) { widen_buffer(buf, k, mode); g_layer_treat[j] = TREAT_STRETCH; any = true; }
        }
    }
    g_draw = keep_draw; g_stride = keep_stride; g_xoff = keep_xoff; g_ext = keep_ext; g_over_mode = keep_over;

    pw_mark(0);
    // The big front sprites, drawn by themselves (with the wide margins) to see whether they stop dead.
    draw_sprites_buffer();
    pw_mark(1);
    std::vector<SpriteJob> big;
    int prio_count[8] = {};
    for (const SpriteJob& j : g_sprite_jobs)
        if (is_big_front_sprite(j)) { big.push_back(j); g_spr_big.push_back(j.currentsprite); prio_count[(j.group >> 12) & 7]++; }
    if (!big.empty()) {
        g_pw_t[5] += 1;
        g_sprite_jobs.swap(big);
        memset(m_sprite_bitmap, 0, sizeof(m_sprite_bitmap));
        for (auto& z : m_sprite_zbuffer) z = g_sprite_zsort ? 0x0000 : 0x07ff;
        run_lines(g_visarea.min_y, g_visarea.max_y, draw_sprites_line);
        g_sprite_jobs.swap(big);
        pw_mark(3);
        const u8 spriteblendtype = (m_tcram[0x4c / 4] >> 16) & 1;
        run_lines(0, VIDEO_H - 1, [spriteblendtype](int y) {   // (a line each, spread over the processor's cores)
            for (int i = y * WIDE_W; i < (y + 1) * WIDE_W; i++) {
                const u16 px = m_sprite_bitmap[i];
                g_spr_px[i] = (px & 0x0fff) ? ((pal_main[px & 0x0fff] & 0xFFFFFFu) |
                                               (!(px & 0x8000) ? OVER_OPAQUE : spriteblendtype ? OVER_HALF : OVER_ADD)) : 0;
            }
        });
        pw_mark(4);
        g_spr_prio = (u16)((std::max_element(prio_count, prio_count + 8) - prio_count) << 12);
        int aw = 0;
        const u32* a = art ? wide_art_find(wide_art_key(g_spr_px + WIDE_M, WIDE_W), &aw) : nullptr;
        if (a) {
            place_art(g_spr_px, a, aw); g_spr_treat = TREAT_ART; any = true;
            static int told = 0;
            if (told++ < 40) fprintf(stderr, "[wide art] frame %u: big sprites from your picture\n", hw_frame_number());
        }
        else if (stops_at_edges(g_spr_px)) {
            // stretched: drawn again with wider sprites (sharp); edges stretched: this picture reshaped
            // and drawn the way a replacement picture is
            const int mode = g_widen2d_mode[wide_kind_of(4, wide_art_key(g_spr_px + WIDE_M, WIDE_W))];
            if (mode >= 2) { widen_buffer(g_spr_px, k, mode); g_spr_treat = TREAT_ART; }
            else if (mode == 1) g_spr_treat = TREAT_STRETCH;
            any = any || mode != 0;
        }
    }
    if (g_spr_treat == TREAT_NONE) g_spr_big.clear();
    pw_mark(2);
    return any;
}

// Diagnostics (env FATFURWA_PICPROF): the time each step of a widescreen picture takes, averaged over 600 frames.
struct PicProf {
    static bool on() { static const bool v = getenv("FATFURWA_PICPROF") != nullptr; return v; }
    double t[8] = {}; int n = 0;
    std::chrono::steady_clock::time_point last;
    void start() { if (on()) last = std::chrono::steady_clock::now(); }
    void mark(int i) { if (!on()) return; const auto now = std::chrono::steady_clock::now(); t[i] += std::chrono::duration<double>(now - last).count(); last = now; }
    void frame() {
        if (!on() || ++n < 600) return;
        static const char* names[8] = {"setup", "prepare_wide_2d", "sprites", "back wide", "3D+front", "hud sprites", "back again", "front wide"};
        fprintf(stderr, "[picprof]");
        for (int i = 0; i < 8; i++) fprintf(stderr, " %s %.2f", names[i], t[i] * 1000 / n);
        extern double g_pw_t[8];
        fprintf(stderr, " ms | wide2d: layers %.2f sprites %.2f big: draw %.2f colour %.2f rest %.2f (frames with big %d)\n", g_pw_t[0] * 1000 / n, g_pw_t[1] * 1000 / n, g_pw_t[3] * 1000 / n, g_pw_t[4] * 1000 / n, g_pw_t[2] * 1000 / n, (int)g_pw_t[5]);
        for (double& x : g_pw_t) x = 0;
        for (double& x : t) x = 0;
        n = 0;
    }
};
static PicProf g_picprof;

void screen_update(bool split) {
    g_layers_ok = false;
    if (!split) video_set_wide_factor(1.0f);     // the original picture: nothing is shown wider than the arcade did
    update_visarea();
    update_all_palettes();
    const u32 fill = (fbcontrol(0) & 0x01) ? pal_main[0] : BLACK;
    for (auto& p : g_bitmap) p = fill;
    static const bool fadelog = getenv("FATFURWA_FADELOG") != nullptr;
    if (fadelog) fprintf(stderr, "[fade] frame %u tc14 %08X tc18 %08X tc1C %08X tc24 %08X mods %08X %08X %08X %08X %08X %08X %08X %08X\n",
                         hw_frame_number(), m_tcram[0x14 / 4], m_tcram[0x18 / 4], m_tcram[0x1c / 4], m_tcram[0x24 / 4],
                         m_tcram[0x28 / 4], m_tcram[0x2c / 4], m_tcram[0x30 / 4], m_tcram[0x34 / 4], m_tcram[0x38 / 4],
                         m_tcram[0x3c / 4], m_tcram[0x40 / 4], m_tcram[0x44 / 4]);
    if (m_screen_dis) return;

    // Widescreen layers: only when the picture uses the whole screen width.
    const bool wide = split && g_wide_wanted && g_visarea.min_x == 0 && g_visarea.max_x == VIDEO_W - 1;
    g_layers_wide = wide;
    g_spr_ext = wide ? WIDE_M : 0;
    // An arena scene: a perspective floor (an enabled tilemap in line mode) that isn't faded to
    // black. (On the style-intro screens the arena is there but blacked out, and the opponent
    // waits just off screen: those keep the arcade shape.)
    g_arena = false;
    for (int j = 0; j < 4; j++) {
        const u16 r = get_tileregs(j);
        if (!((r >> 6) & 1) || ((r >> 11) & 1) || (m_videoregs[0x00] & 0x00010000)) continue;
        const u32* clut = tilemap_clut(j);
        for (int i = 0; i < 0x1000 && !g_arena; i++) if (clut[i]) g_arena = true;
    }
    // (From Samurai Shodown 64, whose arenas are all 3D: its off-centre 3D window marks one. Fatal Fury only uses
    // the centred full window and the intro's letterbox, so here the floor tilemap above decides; NOTES.md.)
    if (video3d_arena()) g_arena = true;
    // The K.O. close-up (about 80 frames, the camera looking up from the floor) has no floor layer, but it is
    // still the fight: the health bars are on screen. Without this the picture dropped to 4:3 for it.
    if (!g_arena && hud_on_screen()) g_arena = true;
    // A fight goes on while its arena's layers are still set up, even when the floor is switched off for a moment:
    // the end of a win pose fading out, a white flash, the K.O. camera looking up from the floor, the frame before
    // the NEXT ENEMY screen. Each of those dropped the picture to 4:3 for 1 to 43 frames. The arena's layers wrap
    // round (layer setting bit 8: 0FD1, 0FD6, 17DB); the NEXT ENEMY, globe and other 4:3 screens set up layers that
    // don't (0E51, 0E56, 1E1B), so a real change of screen still ends it at once. Up to 4 s after the last frame
    // that was plainly a fight.
    {
        static uint32_t last_fight = 0;
        const uint32_t f = hw_frame_number();
        // (and still lit: a fade to black, as from the how-to-play demo to the select screen, is a change of screen)
        bool arena_layers = false;
        for (int j = 1; j < 4 && !arena_layers; j++) {
            if (!((get_tileregs(j) >> 8) & 1)) continue;
            const u32* clut = tilemap_clut(j);
            for (int i = 0; i < 0x1000 && !arena_layers; i++) if (clut[i]) arena_layers = true;
        }
        if (g_arena) last_fight = f;
        else if (arena_layers && last_fight && f - last_fight <= 240) g_arena = true;
    }
    {   // Diagnostics: FATFURWA_ARENA_WHY=a,b prints, for frames a to b, each tilemap layer's settings and whether its
        // palette has any colour, the global layer switch, and the arena decision so far.
        static uint32_t aa = 0, ab = 0;
        static const bool on = getenv("FATFURWA_ARENA_WHY") && sscanf(getenv("FATFURWA_ARENA_WHY"), "%u,%u", &aa, &ab) == 2;
        const uint32_t f = hw_frame_number();
        if (on && f >= aa && f <= ab) {
            fprintf(stderr, "[arena] %u arena %d global %d", f, (int)g_arena, (int)((m_videoregs[0x00] >> 16) & 1));
            for (int j = 0; j < 4; j++) {
                const u32* clut = tilemap_clut(j);
                int lit = 0;
                for (int i = 0; i < 0x1000; i++) lit += clut[i] != 0;
                fprintf(stderr, " | L%d %04X lit %d", j, get_tileregs(j), lit);
            }
            fprintf(stderr, "\n");
        }
    }
    // A letterboxed shot is a 4:3 cut scene, whatever is switched on behind it: at the end of the intro's Terry
    // close-up the demo fight's arena is already on, hidden behind the close-up's white 3D backdrop, and the
    // picture went wide for a second (white to the screen edges, the letterbox bars in the middle only) before
    // the title screen took it back to 4:3.
    if (g_arena && letterbox_bars()) {
        g_arena = false;
        static const bool why = getenv("FATFURWA_LETTERBOX") != nullptr;
        if (why) fprintf(stderr, "[letterbox] frame %u: 4:3\n", hw_frame_number());
    }
    g_picprof.start();
    extract_art();
    g_picprof.mark(0);
    const bool treat2d = wide && prepare_wide_2d();
    g_picprof.mark(1);

    draw_sprites_buffer();
    g_picprof.mark(2);
    if ((m_tcram[0x24 / 4] >> 17) & 1) return;

    if (wide) {
        // The back layers once, wide; the normal picture starts as their middle 512 columns.
        for (auto& p : g_below_w) p = fill;
        draw_to_wide(g_below_w);
        run_split_lines(draw_back_line);
        draw_to_picture();
        for (int y = 0; y < VIDEO_H; y++) memcpy(&g_bitmap[y * VIDEO_W], &g_below_w[y * WIDE_W + WIDE_M], VIDEO_W * sizeof(u32));
        g_picprof.mark(3);
        draw_3d_layer();
        draw_front_layers();
        g_picprof.mark(4);
        // HUD at the screen edges: the sprites once more, with the fight display's side parts moved
        // out, for the wide front layer only (the normal picture above is finished and untouched).
        // Widened full-screen 2D pictures: the same, with the big front sprites stretched or left out,
        // and the treated layer pictures in place of the layers.
        const int hud = (g_hud_shift_wanted > 0 && g_arena) ? std::min(g_hud_shift_wanted, WIDE_M) : 0;
        g_apply_sprite_treat = treat2d;
        if (hud || treat2d) draw_sprites_buffer(hud);
        g_picprof.mark(5);
        g_use_layer_px = treat2d;
        if (treat2d) {                       // the back layers again, wide, treated
            for (auto& p : g_below_w) p = fill;
            draw_to_wide(g_below_w);
            run_split_lines(draw_back_line);
        }
        g_picprof.mark(6);
        memset(g_over_w, 0, sizeof(g_over_w));
        draw_to_wide(g_over_w); g_over_mode = true;
        draw_front_layers();
        g_use_layer_px = false;
        g_apply_sprite_treat = false;
        draw_to_picture();
        log_wide_overlays(fill);
        g_layers_ok = true;
        g_picprof.mark(7);
        g_picprof.frame();
        return;
    }

    run_split_lines(draw_back_line);
    if (split) memcpy(g_below, g_bitmap, sizeof(g_below));
    draw_3d_layer();
    draw_front_layers();

    if (split) {
        // Same front layers again, into the separate layer for the high-resolution compositor.
        memset(g_over, 0, sizeof(g_over));
        g_draw = g_over; g_over_mode = true;
        draw_front_layers();
        g_draw = g_bitmap; g_over_mode = false;
        g_layers_ok = true;
    }
}

// ---- output: frame dumps (the window, Direct3D and the menu are in frontend/) ----------------------------------------------------------
void save_bmp(const std::string& path) {
    FILE* f = fopen(path.c_str(), "wb");
    if (!f) { fprintf(stderr, "[video] can't write %s\n", path.c_str()); return; }
    // The rows that are shown (product.h), as the window shows them.
    const u32 img = VIDEO_W * PICTURE_H * 4;
    u8 h[54] = {'B', 'M'};
    auto put32 = [&](int at, u32 v) { memcpy(h + at, &v, 4); };
    put32(2, 54 + img); put32(10, 54); put32(14, 40); put32(18, VIDEO_W); put32(22, (u32)-PICTURE_H);
    h[26] = 1; h[28] = 32; put32(34, img);
    fwrite(h, 1, 54, f);
    fwrite(g_bitmap + PICTURE_TOP * VIDEO_W, 1, img, f);
    fclose(f);
}


} // namespace

bool video_picture_has_3d(void) { return g_picture_has_3d; }

uint16_t g_color_buffer_3d[512 * 512];
const uint32_t* video_framebuffer() { return g_bitmap; }

// Assemble a picture from blocks of 16x16 8bpp sprite tiles, the way the sprite hardware draws a
// chained sprite without per-tile entries (tile = first + column + row * columns). Pixels are
// 0xAARRGGBB; colour 0 is transparent. Used for the menu art (menu_art.cpp).
bool video_build_sprite_picture(const SpritePiece* pieces, int count, const uint32_t* pal256,
                                std::vector<uint32_t>& out, int& w, int& h) {
    if (count <= 0 || g_sprtile.empty()) return false;
    int minx = 1 << 30, miny = 1 << 30, maxx = -(1 << 30), maxy = -(1 << 30);
    for (int i = 0; i < count; i++) {
        minx = std::min(minx, pieces[i].x); miny = std::min(miny, pieces[i].y);
        maxx = std::max(maxx, pieces[i].x + pieces[i].cols * 16); maxy = std::max(maxy, pieces[i].y + pieces[i].rows * 16);
    }
    w = maxx - minx; h = maxy - miny;
    if (w <= 0 || h <= 0 || w > 4096 || h > 4096) return false;
    out.assign((size_t)w * h, 0);
    const Gfx& g = g_gfx[5];   // 16x16, 8 bits per pixel
    for (int i = 0; i < count; i++) {
        const SpritePiece& p = pieces[i];
        const u32 first = (p.raw_tile & 0x7ffff) >> 1;   // MAME get_tile_details, 8bpp
        for (int ty = 0; ty < p.rows; ty++)
            for (int tx = 0; tx < p.cols; tx++) {
                const u32 code = (first + tx + ty * p.cols) % g.elements;
                for (int y = 0; y < 16; y++)
                    for (int x = 0; x < 16; x++) {
                        const u8 c = gfx_pixel(g, code, x, y);
                        if (!c) continue;
                        const int ox = p.x - minx + tx * 16 + x, oy = p.y - miny + ty * 16 + y;
                        out[(size_t)oy * w + ox] = 0xFF000000u | (pal256[c] & 0xFFFFFFu);
                    }
            }
    }
    return true;
}

extern "C" void video_init(const char* rom_dir) {
    std::string d = std::string(rom_dir) + "/fatfurwa/";
    // 8 MB chips, 64 MB region (MAME ROM_START(fatfurwa); the same layout as buriki).
    g_scrtile.assign(0x4000000, 0);
    load_interleaved(g_scrtile, d + "006sc01a.97", 0x0000000, 2);
    load_interleaved(g_scrtile, d + "006sc02a.99", 0x0000001, 2);
    load_interleaved(g_scrtile, d + "006sc05a.98", 0x1000000, 2);
    load_interleaved(g_scrtile, d + "006sc06a.100", 0x1000001, 2);
    load_interleaved(g_scrtile, d + "006sc03a.101", 0x2000000, 2);
    load_interleaved(g_scrtile, d + "006sc04a.103", 0x2000001, 2);
    load_interleaved(g_scrtile, d + "006sc07a.102", 0x3000000, 2);
    load_interleaved(g_scrtile, d + "006sc08a.104", 0x3000001, 2);
    hng64_reorder(g_scrtile);

    g_sprtile.assign(0x4000000, 0);
    const char* sp[8] = {"006sp01a.105", "006sp02a.109", "006sp03a.113", "006sp04a.117",
                         "006sp05a.106", "006sp06a.110", "006sp07a.114", "006sp08a.118"};
    for (int i = 0; i < 8; i++) load_interleaved(g_sprtile, d + sp[i], (i < 4 ? 0 : 0x2000000) + (i & 3), 4);

    auto mk = [](const std::vector<u8>& r, const Layout& l, u32 gran, u32 colors) {
        return Gfx{r.data(), &l, (u32)((uint64_t)r.size() * 8 / l.charinc), gran, colors};
    };
    g_gfx[0] = mk(g_scrtile, hng64_8x8x4_tilelayout, 16, 0x100);
    g_gfx[1] = mk(g_scrtile, hng64_8x8x8_tilelayout, 256, 0x10);
    g_gfx[2] = mk(g_scrtile, hng64_16x16x4_tilelayout, 16, 0x100);
    g_gfx[3] = mk(g_scrtile, hng64_16x16x8_tilelayout, 256, 0x10);
    g_gfx[4] = mk(g_sprtile, hng64_16x16x4_spritelayout, 16, 0x100);
    g_gfx[5] = mk(g_sprtile, hng64_16x16x8_spritelayout, 256, 0x10);

    m_videoram = hw_phys_words(0x20100000);
    m_videoregs = hw_phys_words(0x20190000);
    m_tcram = hw_phys_words(0x20208000);
    m_paletteram = hw_phys_words(0x20200000);
    m_spriteram = hw_phys_words(0x20000000);
    m_spriteregs = hw_phys_words(0x20010000);

    video3d_init(rom_dir);

    if (!g_video_cfg.headless) { fe_window_open(); hd3d_install(); }
    fprintf(stderr, "[video] graphics ROMs loaded, %s\n", g_video_cfg.headless ? "headless" : "window open");
}

// Diagnostics (env FATFURWA_SPRITES=frame,frame,...): dump the sprite list and sprite registers
// on those frames, to find which sprites make up a picture.
void dump_sprites() {
    static std::vector<uint32_t> frames = [] {
        std::vector<uint32_t> v;
        if (const char* e = getenv("FATFURWA_SPRITES")) {
            std::string s = e;
            size_t p = 0;
            while (p < s.size()) { size_t c = s.find(',', p); if (c == std::string::npos) c = s.size(); v.push_back((uint32_t)atoi(s.substr(p, c - p).c_str())); p = c + 1; }
        }
        return v;
    }();
    const uint32_t f = hw_frame_number();
    if (std::find(frames.begin(), frames.end(), f) == frames.end()) return;
    fprintf(stderr, "[spr %u] regs %08X %08X %08X tc4C %08X\n", f, m_spriteregs[0], m_spriteregs[1], m_spriteregs[2], m_tcram[0x4c / 4]);
    // one palette bank (FATFURWA_PALBANK, default 4), as raw palette RAM words
    static const int bank = getenv("FATFURWA_PALBANK") ? (int)strtol(getenv("FATFURWA_PALBANK"), nullptr, 16) & 0xF : 4;
    fprintf(stderr, "[pal %u bank %X]", f, bank);
    for (int i = bank * 0x100; i < bank * 0x100 + 0x100; i++) fprintf(stderr, " %08X", m_paletteram[i]);
    fprintf(stderr, "\n");
    for (int i = 0; i < (0xc000 / 4) / 8; i++) {
        const u32* s = &m_spriteram[i * 8];
        if (!(s[1] & 0xffff) || !(s[1] >> 16)) continue;   // zero zoom: not drawn
        if (!s[0] && !s[4]) continue;
        fprintf(stderr, "[spr %u] #%4d pos %08X zoom %08X ctl %08X pal %08X tile %08X\n", f, i, s[0], s[1], s[2], s[3], s[4]);
    }
    // The same list as drawn: one line per sprite block, its place and size on the 512-wide screen.
    const int offx = m_spriteregs[1] & 0xffff, offy = (m_spriteregs[1] >> 16) & 0xffff;
    const u8 zshift = ((m_spriteregs[0] >> 27) & 1) ? 4 : 8;
    for (int cur = 0; cur < (0xc000 / 4) / 8;) {
        const u32* s = &m_spriteram[cur * 8];
        const int cy = s[2] & 0xf, cx = (s[2] >> 4) & 0xf;
        const int next = !(s[2] & 0x100) ? cur + 1 : cur + (cx + 1) * (cy + 1);
        const u32 zx = s[1] & 0xffff, zy = s[1] >> 16;
        if (zx && zy && (s[0] || s[4])) {
            const int x = sext((s16)((s[0] & 0xffff) + offx), 10), y = sext((s16)((s[0] >> 16) + offy), 10);
            const s32 dx = zx << zshift, dy = zy << zshift;
            const int w = (int)(((int64_t)(cx + 1) * 0x100000 + dx - 1) / dx);
            const int h = (int)(((int64_t)(cy + 1) * 0x100000 + dy - 1) / dy);
            fprintf(stderr, "[blk %u] #%4d x %4d..%4d y %4d..%4d group %d tile %08X\n", f, cur, x, x + w, y, y + h,
                    (int)((s[4] >> 20) & 7), s[4]);
        }
        cur = next;
    }
}

// Diagnostics (env FATFURWA_LOGVID): print the video/transition registers whenever they change,
// to see what the game asks the hardware for on a given screen.
void log_video_state() {
    static bool on = getenv("FATFURWA_LOGVID") != nullptr;
    if (!on) return;
    static u32 last[0x18 + 0x0e] = {};
    u32 cur[0x18 + 0x0e];
    for (int i = 0; i < 0x18; i++) cur[i] = m_tcram[i];
    for (int i = 0; i < 0x0e; i++) cur[0x18 + i] = m_videoregs[i];
    if (!memcmp(cur, last, sizeof(cur))) return;
    fprintf(stderr, "[vid %u]", hw_frame_number());
    for (int i = 0; i < 0x18 + 0x0e; i++)
        if (cur[i] != last[i]) {
            if (i < 0x18) fprintf(stderr, " tc%02X=%08X", i * 4, cur[i]);
            else fprintf(stderr, " vr%X=%08X", i - 0x18, cur[i]);
        }
    fprintf(stderr, "\n");
    memcpy(last, cur, sizeof(cur));
}

void video_set_wide_layers(bool on, int hud_shift) { g_wide_wanted = on; g_hud_shift_wanted = on ? hud_shift : 0; }
void video_set_widen_2d(bool on, const int modes[8]) {
    g_widen2d_wanted = on;
    for (int i = 0; i < 8; i++) g_widen2d_mode[i] = modes[i];
}

bool video_hd_layers(HdLayers* out) {
    if (!g_layers_ok) return false;
    out->width = g_layers_wide ? WIDE_W : VIDEO_W;
    out->margin = g_layers_wide ? WIDE_M : 0;
    out->arena = g_arena;
    out->below = g_layers_wide ? g_below_w : g_below;
    out->over = g_layers_wide ? g_over_w : g_over;
    out->pal_3d = pal_3d;
    out->palbase = ((m_tcram[0x4c / 4] >> 16) & 1) ? 0x800 : 0x000;
    int xscroll = (m_fbscroll0() >> 21);
    if (xscroll & 0x400) xscroll -= 0x800;
    out->xscroll = xscroll + 256;
    out->enable3d = !(fbcontrol(0) & 0x01) && (g_visarea.max_y - g_visarea.min_y) > 0;
    return true;
}

extern "C" void video_frame(void) {
    // The high-resolution renderer needs the picture split around the 3D layer, plus this
    // frame's 3D triangles (taken before the vblank clear below). Rendering only: game state
    // and the 512 x VIDEO_H picture are unchanged either way.
    // (Also when the picture has no 3D of its own, drawn the old way: just after Enhanced was switched off, see
    // the end of this function, the high-resolution renderer still draws that frame.)
    const bool hd = !g_video_cfg.headless && (fe_setting_enhanced() || !g_shown_has_3d);
    g_picture_has_3d = g_shown_has_3d;
    log_video_state();
    dump_sprites();
    {
        // Diagnostics: average time per frame for the 2D/3D picture, and how many 3D triangles
        // were drawn since the last 3D clear, every 600 frames.
        static double t_total = 0; static uint64_t tris_total = 0;
        auto t0 = std::chrono::steady_clock::now();
        static const bool wide_test = getenv("FATFURWA_WIDE_TEST") != nullptr;
        if (wide_test && !hd) {
            static int modes[8] = {1, 3, 1, 1, 1, 1, 1, 1};
            if (const char* m = getenv("FATFURWA_WIDE_TEST_MODES")) for (int i = 0; i < 8 && m[i]; i++) modes[i] = m[i] - 48;
            video_set_wide_factor(4.0f / 3.0f); video_set_wide_layers(true, 85); video_set_widen_2d(true, modes);
            screen_update(true);
            const uint32_t fr = hw_frame_number();
            if (g_layers_wide && g_video_cfg.dump_dir && std::find(g_video_cfg.dump_frames.begin(), g_video_cfg.dump_frames.end(), fr) != g_video_cfg.dump_frames.end()) {
                char name[160]; snprintf(name, sizeof name, "%s/wide_%05u.raw", g_video_cfg.dump_dir, fr);
                if (FILE* f = fopen(name, "wb")) { fwrite(g_below_w, 4, (size_t)WIDE_W * VIDEO_H, f); fwrite(g_over_w, 4, (size_t)WIDE_W * VIDEO_H, f); fclose(f); }
            }
        } else
        screen_update(hd);
        g_split_row = -1;                // the next frame has no split unless its raster interrupt comes
        extract_sprites();
        t_total +=std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
        size_t n = 0; video3d_live_tri_count(&n); tris_total += n;
        if (hw_frame_number() % 600 == 0) {
            fprintf(stderr, "[perf] picture %.2f ms/frame, 3D triangles %llu/frame\n", t_total * 1000 / 600, (unsigned long long)(tris_total / 600));
            t_total = 0; tris_total = 0;
        }
    }
    const uint32_t frame = hw_frame_number();
    bool dump = g_video_cfg.dump_dir && ((g_video_cfg.dump_every && frame % g_video_cfg.dump_every == 0) ||
        std::find(g_video_cfg.dump_frames.begin(), g_video_cfg.dump_frames.end(), frame) != g_video_cfg.dump_frames.end());
    if (dump) {
        char name[64];
        snprintf(name, sizeof(name), "/frame_%05u.bmp", frame);
        save_bmp(std::string(g_video_cfg.dump_dir) + name);
    }

    // Show it (paced to ~59.43 Hz). While the pause menu is open this doesn't return, so the game stops.
    if (!g_video_cfg.headless) fe_present_frame(g_bitmap + PICTURE_TOP * VIDEO_W, VIDEO_W, PICTURE_H);   // the rows shown (product.h)

    // DEVIATION FROM MAME: the 3D buffers swap here. The board has two 3D frame buffers (MAME's memory map:
    // "framebuffer A0 / A1"; its vblank handler is labelled "rising edge and buffer swap" but only clears).
    // The 3D drawn during a frame is shown from the next vblank, so the picture just shown used the 3D
    // finished at the previous vblank, and what was drawn this frame is shown next. The game is timed for
    // that: at the cut to Geese's feet in the intro it sends the new 3D scene one frame before it starts the
    // fade from black and loads the scene's first palette bank, and with the 3D shown straight away (MAME)
    // the new scene flashed on screen for a frame in the old palettes. NOTES.md, "the flash at the cut".
    memcpy(g_3d_shown, g_color_buffer_3d, sizeof g_3d_shown);
    g_shown_has_3d = video3d_software();
    if (hd) video3d_hd_snapshot();
    // The next frame's 3D is drawn the old way only if the high-resolution renderer won't draw the picture:
    // Original graphics, a test run without a window, or that renderer just failed.
    video3d_set_software(g_video_cfg.headless || !fe_setting_enhanced() || !hd3d_drew_last_frame());
    // MAME screen_vblank: at the start of vblank, clear the 3D buffers if tcram 0x50 bit 16 is set.
    if ((m_tcram[0x50 / 4] >> 16) & 1) video3d_clear();
}
