#!/usr/bin/env python3
"""Exercise real allocation-free app logic under ASan/UBSan on the host."""
from pathlib import Path
import os
import subprocess
import tempfile

root=Path(__file__).resolve().parents[1]
source=r'''
#include "SideLinkTools.h"
#include "SideLinkStartup.h"
#include <cassert>
#include <cstring>
using namespace advui::sidelink;
struct G {
    unsigned total=0;
    void drawFastHLine(int x,int y,int n,uint16_t) {
        assert(x>=0&&x+n<=240&&y>=0&&y<135&&n>0);total+=n;
    }
};
int main() {
    double v=0;
    assert(Calculator("2+3*4").evaluate(v)&&v==14);
    assert(Calculator("-(2+3)/.5").evaluate(v)&&v==-10);
    assert(Calculator("0.1+0.2").evaluate(v)&&std::abs(v-.3)<1e-12);
    for(auto text:{"", "1/0", "0/0", "1+", "(1", "1)", "nan", "inf", ".", "1 2", "1e999", "abcdefghijkl", "((((((((((((((((1))))))))))))))))"})
        assert(!Calculator(text).evaluate(v));
    assert(leapYear(2000)&&leapYear(2028)&&!leapYear(2100)&&!leapYear(2026));
    assert(monthDays(2028,2)==29&&monthDays(2026,2)==28&&monthDays(2026,4)==30);
    assert(firstWeekday(1970,1)==4&&firstWeekday(2026,11)==0&&firstWeekday(2027,1)==5);
    Shooter game; game.reset();
    for(int i=0;i<1000;++i)game.move(-8);
    assert(game.ship==4);
    for(int i=0;i<1000;++i)game.move(8);
    assert(game.ship==228);
    game.ship=game.enemyX[0];game.fire();
    for(int i=0;i<30&&!game.score;++i)game.step();
    assert(game.score>0);
    game.reset();for(int i=0;i<1000;++i)game.step();assert(game.over);
    const auto ticks=game.ticks;game.step();assert(game.ticks==ticks);
    game.reset();assert(!game.over&&game.score==0&&game.bulletY<0);
    G g;drawStartup(&g);assert(g.total==240*135);
    static_assert(sizeof(StartupRuns)<12000,"Startup flash budget");
    static_assert(sizeof(Shooter)<128,"Game state RAM budget");
}
'''
with tempfile.TemporaryDirectory() as d:
    cpp=Path(d)/'tools.cpp';exe=Path(d)/'tools'
    cpp.write_text(source.replace('#include <cstring>','#include <cstring>\n#include <initializer_list>'))
    subprocess.run([os.environ.get('CXX','c++'),'-std=c++17','-Wall','-Wextra','-Werror',
                    '-fsanitize=address,undefined','-fno-omit-frame-pointer','-I',str(root/'custom'),str(cpp),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
print('Calculator, calendar, shooter and startup image checks passed.')
