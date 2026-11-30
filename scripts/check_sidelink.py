#!/usr/bin/env python3
"""Compile/exercise actual theme helpers and prove packet handlers are unchanged."""
from pathlib import Path
import argparse
import os
import re
import subprocess
import tempfile


def body(source, signature):
    begin = source.index(signature)
    opening = source.index('{', begin)
    # Strip comments and quoted literals for brace counting only.
    tail = source[opening:]
    masked = re.sub(r'//[^\n]*|/\*[\s\S]*?\*/|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'',
                    lambda m: ' ' * len(m[0]), tail)
    depth = 0
    for i, token in enumerate(masked):
        depth += (token == '{') - (token == '}')
        if depth == 0:
            return source[begin:opening + i + 1]
    raise ValueError('Unbalanced function ' + signature)


def main():
    p = argparse.ArgumentParser()
    p.add_argument('--root', type=Path, required=True)
    p.add_argument('--original', type=Path, required=True)
    a = p.parse_args()
    theme = a.root / 'overlay/src/advui'
    source = (theme / 'AdvUI.cpp').read_text()
    original = a.original.read_text()
    for signature in ('static SendResult sendTextPacket(', 'SendFailure AdvUI::sendMessage(',
                      'SendFailure AdvUI::sendChannel(', 'SendFailure AdvUI::sendReaction(',
                      'bool AdvUI::handleFromRadio('):
        if body(source, signature) != body(original, signature):
            raise SystemExit('Unexpected messaging/input change: ' + signature)
    cpp = r'''
#include "SideLinkTheme.h"
#include <cassert>
#include <cstdint>
#include <vector>
using namespace advui::sidelink;
struct Call { int x, y, w, h; uint16_t color; };
struct Graphics {
    std::vector<Call> fills, edges;
    void fillRoundRect(int x,int y,int w,int h,int,uint16_t c) { fills.push_back({x,y,w,h,c}); }
    void drawRoundRect(int x,int y,int w,int h,int,uint16_t c) { edges.push_back({x,y,w,h,c}); }
    void fillRect(int x,int y,int w,int h,uint16_t) { assert(x>=0 && y>=0 && x+w<=240 && y+h<=135); }
    void setTextSize(int) {}
    void setTextColor(uint16_t) {}
    void setCursor(int,int) {}
    void print(const char*) {}
    void drawFastHLine(int,int,int,uint16_t) {}
};
constexpr unsigned rgb332(uint16_t v) {
    return ((v >> 8) & 0xe0) | ((v >> 6) & 0x1c) | ((v >> 3) & 3);
}
int main() {
    static_assert(rgb332(Background) != rgb332(Panel), "panel vanishes on 8-bit canvas");
    static_assert(rgb332(Panel) != rgb332(Border), "border vanishes on 8-bit canvas");
    static_assert(rgb332(Accent) != rgb332(Outgoing), "bubble edge vanishes");
    for (bool outgoing : {false,true}) {
        for (int width : {0,10,36,138,190,216,500}) {
            auto b = bubbleGeometry(outgoing,width,-20,180);
            assert(b.x >= 4 && b.x + b.width <= 236);
            assert(b.width >= 48 && b.width <= 228);
            assert(b.y == -20 && b.height == 180); // caller owns thread clipping
            if(outgoing) assert(b.x + b.width == 236);
            else assert(b.x == 4);
            Graphics g;
            drawBubble(&g,b,outgoing,false);
            assert(g.fills.size()==1 && g.edges.size()==1);
            assert(g.fills[0].color==(outgoing?Outgoing:Panel));
            assert(g.edges[0].color==(outgoing?Accent:Border));
            drawBubble(&g,b,outgoing,true);
            assert(g.edges.back().color==Cyan);
        }
    }
    assert(wrapWidth(false,false)==216);
    assert(wrapWidth(true,true)<wrapWidth(true,false));
    assert(bubbleGeometry(true,20,0,0).height==1);
    for (int i=0;i<HomeCount;++i) {
        const int base=(i/6)*6, count=HomeCount-base<6?HomeCount-base:6;
        assert(homeInput(i,13).launch==i);
        assert(homeInput(i,9).selection==((i/6+1)%3)*6);
        assert(homeInput(i,0xb7).selection==base+(i-base+1)%count);
        assert(homeInput(i,0xb4).selection==base+(i-base+count-1)%count);
        assert(homeInput(i,'1').launch==base);
        assert(homeInput(i,'6').launch==(base+5<HomeCount?base+5:-1));
        Graphics g; icon(&g,i,10,10,Text); window(&g,"TEST",i);
    }
    assert(homeInput(0,'h').launch==11);
    assert(homeInput(0,'n').search);
}
'''
    with tempfile.TemporaryDirectory() as tmp:
        f = Path(tmp) / 'theme.cpp'
        exe = Path(tmp) / 'theme'
        f.write_text(cpp)
        subprocess.run([os.environ.get('CXX','c++'),'-std=c++17','-Wall','-Wextra','-Werror',
                        '-fsanitize=address,undefined','-fno-omit-frame-pointer','-I',str(theme),str(f),'-o',str(exe)],check=True)
        subprocess.run([str(exe)],check=True)
    print('SideLink theme rendering/geometry/8-bit palette checks passed.')
    print('Packet send, receive, and reaction handlers match upstream exactly.')


if __name__ == '__main__':
    main()

