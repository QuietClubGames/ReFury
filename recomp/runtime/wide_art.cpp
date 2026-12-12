// Widescreen replacement art (see wide_art.h).
#include "wide_art.h"
#include "video.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <mutex>
#include <string>
#include <vector>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <objbase.h>
#include <wincodec.h>
#endif

namespace {

uint32_t g_crc_table[256];

// The same CRC-32, 8 bytes a step ("slicing by 8"): the same results, several times faster. The picture keys
// (wide_art_key) are a CRC of the whole picture, worked out every frame a full-screen picture is on in a widescreen
// fight; a byte at a time that was the slowest part of those frames on older processors (GitHub ReFury #2).
uint32_t g_crc8[8][256];
bool g_crc8_ok = false;
uint32_t crc32_bytewise(uint32_t crc, const uint8_t* p, size_t n) {
    crc = ~crc;
    while (n--) crc = g_crc_table[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}
uint32_t crc32(uint32_t crc, const uint8_t* p, size_t n) {
    if (!g_crc8_ok) return crc32_bytewise(crc, p, n);
    crc = ~crc;
    for (; n >= 8; n -= 8, p += 8) {
        uint32_t lo, hi;
        memcpy(&lo, p, 4); memcpy(&hi, p + 4, 4);   // (little-endian, as every PC this runs on)
        lo ^= crc;
        crc = g_crc8[7][lo & 0xFF] ^ g_crc8[6][(lo >> 8) & 0xFF] ^ g_crc8[5][(lo >> 16) & 0xFF] ^ g_crc8[4][lo >> 24] ^
              g_crc8[3][hi & 0xFF] ^ g_crc8[2][(hi >> 8) & 0xFF] ^ g_crc8[1][(hi >> 16) & 0xFF] ^ g_crc8[0][hi >> 24];
    }
    while (n--) crc = g_crc_table[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

struct Entry {
    std::string path;
    bool tried = false;
    int w = 0;
    std::vector<uint32_t> px;     // "over" format
};

std::mutex g_mu;
std::map<uint64_t, Entry> g_entries;
bool g_scanned = false;

std::string art_dir() {
#ifdef _WIN32
    char exe[MAX_PATH] = {0};
    GetModuleFileNameA(nullptr, exe, MAX_PATH);
    std::string d = exe;
    const size_t slash = d.find_last_of("\\/");
    d = slash == std::string::npos ? std::string(".") : d.substr(0, slash);
    return d + "\\widescreen_art";
#else
    return "widescreen_art";
#endif
}

void scan() {
    g_scanned = true;
    for (uint32_t i = 0; i < 256; i++) {
        uint32_t c = i;
        for (int k = 0; k < 8; k++) c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
        g_crc_table[i] = c;
    }
    for (int i = 0; i < 256; i++) {
        g_crc8[0][i] = g_crc_table[i];
        for (int t = 1; t < 8; t++) g_crc8[t][i] = (g_crc8[t - 1][i] >> 8) ^ g_crc_table[g_crc8[t - 1][i] & 0xFF];
    }
    {   // Check it against the byte-at-a-time CRC before using it (any length, any start).
        uint8_t test[1031];
        uint32_t r = 12345;
        for (uint8_t& b : test) { r = r * 1103515245u + 12345u; b = (uint8_t)(r >> 16); }
        g_crc8_ok = true;
        for (size_t off = 0; off < 9 && g_crc8_ok; off++)
            for (size_t n : {(size_t)0, (size_t)1, (size_t)7, (size_t)8, (size_t)9, (size_t)1000})
                if (crc32(0x1234u * (uint32_t)n, test + off, n) != crc32_bytewise(0x1234u * (uint32_t)n, test + off, n)) g_crc8_ok = false;
        if (!g_crc8_ok) fprintf(stderr, "[wide art] fast CRC check failed: using the slow one\n");
    }
#ifdef _WIN32
    const std::string dir = art_dir();
    WIN32_FIND_DATAA fd;
    HANDLE h = FindFirstFileA((dir + "\\*.png").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        const char* n = fd.cFileName;
        if (strlen(n) != 20) continue;                     // 16 hex digits + ".png"
        char* end = nullptr;
        const unsigned long long key = strtoull(std::string(n, 16).c_str(), &end, 16);
        if (!end || *end) continue;
        g_entries[(uint64_t)key].path = dir + "\\" + n;
    } while (FindNextFileA(h, &fd));
    FindClose(h);
    if (!g_entries.empty()) fprintf(stderr, "[wide art] %zu picture(s) in %s\n", g_entries.size(), dir.c_str());
#endif
}

#ifdef _WIN32
const GUID k_CLSID_WICImagingFactory = {0xcacaf262, 0x9370, 0x4615, {0xa1, 0x3b, 0x9f, 0x55, 0x39, 0xda, 0x4c, 0x0a}};
const GUID k_IID_IWICImagingFactory = {0xec5ec8a9, 0xc395, 0x4314, {0x9c, 0x77, 0x54, 0xd7, 0xa9, 0x35, 0xff, 0x70}};
const GUID k_GUID_WICPixelFormat32bppBGRA = {0x6fddc324, 0x4e03, 0x4bfe, {0xb1, 0x85, 0x3d, 0x77, 0x76, 0x8d, 0xc9, 0x0f}};

bool decode(Entry& e) {
    CoInitializeEx(nullptr, COINIT_MULTITHREADED);         // (already initialised on this thread: that's fine)
    IWICImagingFactory* wic = nullptr;
    if (FAILED(CoCreateInstance(k_CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, k_IID_IWICImagingFactory, (void**)&wic)))
        return false;
    wchar_t wpath[MAX_PATH * 2];
    MultiByteToWideChar(CP_ACP, 0, e.path.c_str(), -1, wpath, MAX_PATH * 2);
    IWICBitmapDecoder* dec = nullptr;
    IWICBitmapFrameDecode* frame = nullptr;
    IWICFormatConverter* conv = nullptr;
    bool ok = false;
    UINT w = 0, h = 0;
    if (SUCCEEDED(wic->CreateDecoderFromFilename(wpath, nullptr, GENERIC_READ, WICDecodeMetadataCacheOnLoad, &dec)) &&
        SUCCEEDED(dec->GetFrame(0, &frame)) && SUCCEEDED(wic->CreateFormatConverter(&conv)) &&
        SUCCEEDED(conv->Initialize(frame, k_GUID_WICPixelFormat32bppBGRA, WICBitmapDitherTypeNone, nullptr, 0,
                                   WICBitmapPaletteTypeCustom)) &&
        SUCCEEDED(conv->GetSize(&w, &h)) && h == VIDEO_H && w > 0 && w <= 4096) {
        std::vector<uint8_t> bgra((size_t)w * h * 4);
        if (SUCCEEDED(conv->CopyPixels(nullptr, w * 4, (UINT)bgra.size(), bgra.data()))) {
            e.w = (int)w;
            e.px.resize((size_t)w * h);
            for (size_t i = 0; i < e.px.size(); i++) {
                const uint8_t* p = &bgra[i * 4];
                const uint32_t rgb = (uint32_t)p[2] << 16 | (uint32_t)p[1] << 8 | p[0];
                const uint8_t a = p[3];
                const uint32_t mode = a >= 192 ? 0xFF000000u : a >= 96 ? 0xC0000000u : a >= 32 ? 0x80000000u : 0;
                e.px[i] = mode ? (mode | rgb) : 0;
            }
            ok = true;
        }
    }
    if (conv) conv->Release();
    if (frame) frame->Release();
    if (dec) dec->Release();
    wic->Release();
    if (!ok) fprintf(stderr, "[wide art] could not read %s (it must be a PNG as high as the picture)\n", e.path.c_str());
    return ok;
}
#else
bool decode(Entry&) { return false; }
#endif

}  // namespace

uint64_t wide_art_key(const uint32_t* px, int stride) {
    {
        std::lock_guard<std::mutex> lk(g_mu);
        if (!g_scanned) scan();
    }
    uint8_t line[512 * 4];
    uint32_t c[2] = {0, 0};
    for (int y = 0; y < VIDEO_H; y++) {
        const uint32_t* row = px + (size_t)y * stride;
        for (int x = 0; x < 512; x++) {
            const uint32_t v = row[x], a = v >> 24;
            uint8_t* o = &line[x * 4];
            o[0] = (uint8_t)(v >> 16); o[1] = (uint8_t)(v >> 8); o[2] = (uint8_t)v;
            if (a >= 0xF0) o[3] = 255;
            else if (a >= 0xB0) o[3] = 128;
            else if (a >= 0x70) o[3] = std::max(o[0], std::max(o[1], o[2]));
            else { o[0] = o[1] = o[2] = 0; o[3] = 0; }
        }
        uint32_t& cc = c[y >= 224];
        cc = crc32(cc, line, sizeof line);
    }
    return (uint64_t)c[0] << 32 | c[1];
}

bool wide_art_active(void) {
    std::lock_guard<std::mutex> lk(g_mu);
    if (!g_scanned) scan();
    return !g_entries.empty();
}

const uint32_t* wide_art_find(uint64_t key, int* w) {
    std::lock_guard<std::mutex> lk(g_mu);
    if (!g_scanned) scan();
    auto it = g_entries.find(key);
    if (it == g_entries.end()) return nullptr;
    Entry& e = it->second;
    if (!e.tried) { e.tried = true; decode(e); }
    if (e.px.empty()) return nullptr;
    *w = e.w;
    return e.px.data();
}
