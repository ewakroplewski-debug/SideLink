#pragma once
#include <cstdint>

// SideLink visual layer only. No protocol, key, routing or packet changes.
// Pink/cyan/green derive from the supplied sideLink.ino RGB565 palette.
// Panel/border are lifted slightly so they survive the existing RGB332 canvas.
namespace advui { namespace sidelink {
constexpr uint16_t Background = 0x0841;
constexpr uint16_t Panel = 0x2108;
constexpr uint16_t Border = 0x420C;
constexpr uint16_t Accent = 0xF94F;
constexpr uint16_t Selection = 0x38C5;
constexpr uint16_t Outgoing = 0x38C5;
constexpr uint16_t Cyan = 0x077F;
constexpr uint16_t Green = 0x07EC;
constexpr uint16_t Text = 0xE73D;
constexpr uint16_t Dim = 0x7C14;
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
}} // namespace advui::sidelink
