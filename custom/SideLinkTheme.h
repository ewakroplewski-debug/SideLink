#pragma once
#include <cstdint>

// SideLink visual layer only. No protocol, key, routing or packet changes.
// Neon colors sampled from the approved startup artwork, quantized to RGB565.
// Panel/border are lifted slightly so they survive the existing RGB332 canvas.
namespace advui { namespace sidelink {
constexpr uint16_t Background = 0x0000;
constexpr uint16_t Panel = 0x2008;
constexpr uint16_t Border = 0x5810;
constexpr uint16_t Accent = 0xF81B;
constexpr uint16_t Selection = 0x3810;
constexpr uint16_t Outgoing = 0x3810;
constexpr uint16_t Cyan = 0x07DF;
constexpr uint16_t Green = 0x2FE4;
constexpr uint16_t Text = 0xF7BF;
constexpr uint16_t Dim = 0xAD3B;
constexpr uint16_t Purple = 0x801D;
constexpr uint16_t Yellow = 0xFFE0;
constexpr int HomeCount = 16;
constexpr int BubblePadding = 6;
struct Bubble { int x, y, width, height; };
constexpr int wrapWidth(bool outgoing, bool failed) {
    return !outgoing ? 216 : (failed ? 138 : 190);
}
constexpr Bubble bubbleGeometry(bool outgoing, int contentWidth, int y, int height) {
    const int padded = contentWidth + BubblePadding * 2;
    const int width = padded < 48 ? 48 : (padded > 228 ? 228 : padded);
    return {outgoing ? 236 - width : 4, y, width, height > 0 ? height : 1};
}
template <typename Gfx>
void drawBubble(Gfx *g, const Bubble &box, bool outgoing, bool selected) {
    g->fillRoundRect(box.x, box.y, box.width, box.height, 3, outgoing ? Outgoing : Panel);
    g->drawRoundRect(box.x, box.y, box.width, box.height, 3,
                     selected ? Cyan : (outgoing ? Accent : Border));
}

struct HomeAction { uint8_t selection; int launch; bool search; };
constexpr HomeAction homeInput(uint8_t selected, unsigned char key) {
    int next = selected < HomeCount ? selected : 0;
    const int base = (next / 6) * 6;
    const int count = HomeCount - base < 6 ? HomeCount - base : 6;
    if (key >= '1' && key <= '6') {
        const int item = base + key - '1';
        return {static_cast<uint8_t>(item < HomeCount ? item : next), item < HomeCount ? item : -1, false};
    }
    if (key == 13) return {static_cast<uint8_t>(next), next, false};
    if (key == 9) next = ((next / 6 + 1) % ((HomeCount + 5) / 6)) * 6;
    else if (key == 0xb4) next = base + (next - base + count - 1) % count;
    else if (key == 0xb7) next = base + (next - base + 1) % count;
    else if (key == 0xb5 || key == 0xb6) {
        const int candidate = (next - base + 3) % 6;
        if (candidate < count) next = base + candidate;
    }
    else if (key == 'h' || key == 'H') return {static_cast<uint8_t>(next), 11, false};
    else if (key >= 32 && key < 127) return {static_cast<uint8_t>(next), -1, true};
    return {static_cast<uint8_t>(next), -1, false};
}
// 16x16 pixel art, stored in flash: speech, channel, contacts, satellite,
// battery, Wi-Fi, network, Bluetooth, microphone, clock, gear, help and tools.
constexpr uint16_t Icons[16][16] = {
 {0,0x7ffe,0x4002,0x5ff2,0x4002,0x5f82,0x4002,0x7ffe,0x0800,0x1000,0x2000,0,0,0,0,0},
 {0,0x0660,0x0660,0x3ffc,0x0660,0x0660,0x0660,0x3ffc,0x0660,0x0660,0,0,0,0,0,0},
 {0,0x0e70,0x0e70,0x0e70,0,0x1ff8,0x3ffc,0x3ffc,0x318c,0x318c,0x318c,0,0,0,0,0},
 {0x7000,0x7800,0x3c00,0x1e00,0x0f00,0x0780,0x03c0,0x01e0,0x30f0,0x7878,0x3c3c,0x1e1e,0x0f0e,0x0784,0x0300,0},
 {0,0x0ff0,0x1818,0x1008,0x17e8,0x17e8,0x17e8,0x17e8,0x17e8,0x17e8,0x1008,0x1ff8,0,0,0,0},
 {0,0,0x0ff0,0x300c,0x4002,0x07e0,0x1818,0x2004,0x03c0,0x0420,0,0x0180,0x0180,0,0,0},
 {0x0180,0x03c0,0x0180,0x0180,0x3ffc,0x2004,0x2004,0x2004,0x2004,0x700e,0x700e,0x700e,0,0,0,0},
 {0x0100,0x0180,0x0140,0x0920,0x0540,0x0380,0x0100,0x0380,0x0540,0x0920,0x0140,0x0180,0x0100,0,0,0},
 {0x03c0,0x0660,0x0660,0x0660,0x0660,0x0660,0x2664,0x2664,0x2184,0x1ff8,0x0180,0x0180,0x07e0,0,0,0},
 {0x03c0,0x0180,0x07e0,0x1818,0x2184,0x4182,0x4182,0x4182,0x41e2,0x4002,0x2004,0x1818,0x07e0,0,0,0},
 {0x0180,0x399c,0x3ffc,0x1818,0x37ec,0x27e4,0x6186,0x6186,0x27e4,0x37ec,0x1818,0x3ffc,0x399c,0x0180,0,0},
 {0,0x07e0,0x1818,0x2004,0x43c2,0x4422,0x4022,0x4042,0x4082,0x4082,0x4002,0x2184,0x1818,0x07e0,0,0},
 {0x7ffe,0x4002,0x5ff2,0x4002,0x5ff2,0x4002,0x5ff2,0x4002,0x5ff2,0x4002,0x7ffe,0,0,0,0,0},
 {0x3ffc,0x2004,0x2ff4,0x2004,0x2aa4,0x2004,0x2aa4,0x2004,0x3ffc,0,0,0,0,0,0,0},
 {0x3ffc,0x2424,0x3ffc,0x2004,0x2aa4,0x2004,0x2aa4,0x2004,0x3ffc,0,0,0,0,0,0,0},
 {0x2400,0x7e00,0xdb00,0xff00,0xa500,0x2400,0x5a00,0x8100,0,0,0,0,0,0,0,0}
};
template <typename Gfx>
void icon(Gfx *g, int which, int x, int y, uint16_t color) {
    const int index = which >= 0 && which < HomeCount ? which : 11;
    for (int row = 0; row < 16; ++row)
        for (int col = 0; col < 16; ++col)
            if (Icons[index][row] & (0x8000u >> col)) g->fillRect(x + col, y + row, 1, 1, color);
}
template <typename Gfx>
void window(Gfx *g, const char *title, int which) {
    g->setTextSize(1);
    g->fillRect(0, 0, 240, 18, Accent);
    icon(g, which, 3, 1, Text);
    g->setTextColor(Text); g->setCursor(23, 5); g->print(title);
    g->drawFastHLine(0, 18, 240, Border);
}

}} // namespace advui::sidelink

