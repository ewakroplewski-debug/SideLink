#include "configuration.h"
#include "SideLinkApps.h"
#include "SideLinkTools.h"
#include "SideLinkTheme.h"
#include "FSCommon.h"
#include "SafeFile.h"
#include <cstdio>
#include <cstring>
#include <ctime>
#include <new>

namespace advui {
namespace {
// Only the active app owns this state. No duplicated framebuffer or heap arena.
char note[513] = {}, expression[65] = {}, answer[40] = {};
bool noteDirty = false;
const char *noteState = "ENTER newline / TAB save";
int year = 2026, month = 1, todayYear = 0, todayMonth = 0, todayDay = 0;
bool clockSet = false;
sidelink::Shooter game;
uint32_t lastStep = 0;
bool saveNote() {
    if (!noteDirty) return true;
    try {
        // Leave at least 128 KiB free for the messenger's atomic transactions.
        if (FSCom.totalBytes() <= FSCom.usedBytes() + 128*1024 + sizeof(note)) {
            noteState = "Storage full; note stays open"; return false;
        }
        SafeFile f("/sidelink-note.txt", true);
        const size_t n = strlen(note);
        const bool wrote = f.write(reinterpret_cast<const uint8_t *>(note), n) == n;
        const bool closed = f.close();
        if (!wrote || !closed) { noteState = "Save failed; TAB retries"; return false; }
    } catch (const std::bad_alloc &) { noteState = "Low RAM; TAB retries"; return false; }
    noteDirty = false; noteState = "Saved locally"; return true;
}
void line(lgfx::LGFXBase *g, int y, const char *s, uint16_t color=sidelink::Text) {
    g->setTextColor(color); g->setCursor(5,y); g->print(s);
}
}
void sidelinkAppOpen(PocketApp app, uint32_t epoch, int32_t utcMinutes) {
    if (app == PocketApp::Notes) {
        noteState = "ENTER newline / TAB save";
        // Never overwrite edits after a failed save.
        if (!noteDirty) {
            note[0] = 0;
            try { auto f=FSCom.open("/sidelink-note.txt","r"); if(f) { size_t n=f.read(reinterpret_cast<uint8_t *>(note),512); note[n]=0; f.close(); } }
            catch(const std::bad_alloc &) { noteState="Low RAM; reopen to load"; }
        }
    } else if (app == PocketApp::Calendar) {
        clockSet = epoch >= 1600000000U;
        if (clockSet) {
            time_t local = static_cast<time_t>(static_cast<int64_t>(epoch)+utcMinutes*60);
            struct tm t = {}; gmtime_r(&local,&t);
            todayYear=year=t.tm_year+1900; todayMonth=month=t.tm_mon+1; todayDay=t.tm_mday;
        } else { todayDay=0; }
    } else if(app == PocketApp::Shooter) { game.reset(); lastStep=millis(); }
}
bool sidelinkAppLeave(PocketApp app) { return app != PocketApp::Notes || saveNote(); }
void sidelinkAppKey(PocketApp app, unsigned char key) {
    if(app == PocketApp::Notes) {
        if(key==9) { saveNote(); return; }
        size_t n=strlen(note);
        if((key==8 || key==127) && n) { note[n-1]=0; noteDirty=true; }
        else if(n<512 && (key==13 || (key>=32 && key<127))) { note[n]=key==13?'\n':key; note[n+1]=0; noteDirty=true; }
    } else if(app == PocketApp::Calculator) {
        size_t n=strlen(expression);
        if(key==13) { double result=0; if(sidelink::Calculator(expression).evaluate(result)) snprintf(answer,sizeof(answer),"= %.10g",result); else snprintf(answer,sizeof(answer),"Error: expression / divide by zero"); }
        else if(key=='c'||key=='C') expression[0]=answer[0]=0;
        else if((key==8||key==127)&&n) { expression[n-1]=0; answer[0]=0; }
        else if(n<64 && ((key>='0'&&key<='9')||strchr(".+-*/() ",key))) { expression[n]=key; expression[n+1]=0; answer[0]=0; }
    } else if(app == PocketApp::Calendar) {
        if(key==0xb4 && !(year==1970&&month==1)) { if(--month<1) {month=12;--year;} }
        if(key==0xb7 && !(year==2099&&month==12)) { if(++month>12) {month=1;++year;} }
        if((key=='t'||key=='T')&&clockSet) { year=todayYear; month=todayMonth; }
    } else {
        if(key==0xb4||key=='a'||key=='A') game.move(-8);
        if(key==0xb7||key=='d'||key=='D') game.move(8);
        if(key==' ')game.fire();
        if(key==13&&game.over)game.reset();
    }
}
void sidelinkAppLoop(PocketApp app, uint32_t now) {
    if(app==PocketApp::Shooter && now-lastStep>=50) { lastStep=now; game.step(); }
}
void sidelinkAppDraw(lgfx::LGFXBase *g, PocketApp app) {
    static const char *titles[]={"NOTES","CALCULATOR","CALENDAR","SPACE SHOOTER"};
    g->setFont(&lgfx::fonts::Font0); g->setTextSize(1); g->fillScreen(sidelink::Background);
    sidelink::window(g,titles[static_cast<int>(app)],12+static_cast<int>(app));
    if(app==PocketApp::Notes) {
        // Show the final 11 wrapped rows, keeping the insertion point visible.
        int rows=0, col=0;
        for(const char *p=note;*p;++p) { if(*p=='\n'||++col==38) {++rows;col=0;} }
        int row=0;col=0;const char *start=note;
        for(const char *p=note;*p && row<rows-10;++p) { if(*p=='\n'||++col==38) {++row;col=0;start=p+1;} }
        int x=5,y=24;g->setTextColor(sidelink::Text);
        for(const char *p=start;*p&&y<=104;++p) { if(*p=='\n') {x=5;y+=8;continue;} g->setCursor(x,y);g->write(*p);x+=6;if(x>=233){x=5;y+=8;} }
        g->setCursor(5,113);g->setTextColor(sidelink::Yellow);g->printf("%u/512 %s",(unsigned)strlen(note),noteDirty?"unsaved":"saved");
        line(g,126,noteState,sidelink::Dim);
    } else if(app==PocketApp::Calculator) {
        char part[39]={};
        for(int i=0;i<2;++i) { snprintf(part,sizeof(part),"%.38s",expression+((strlen(expression)>38&&i)?38:0));if(i==0||strlen(expression)>38)line(g,30+i*12,part); }
        line(g,65,answer,sidelink::Green); line(g,94,"+ - * / ( )  decimals",sidelink::Cyan);
        line(g,126,"ENTER =  C clear  ESC home",sidelink::Dim);
    } else if(app==PocketApp::Calendar) {
        g->setTextColor(sidelink::Yellow);g->setCursor(5,22);g->printf("%04d - %02d%s",year,month,clockSet?"":"  (clock unset)");
        static const char *days[]={"Su","Mo","Tu","We","Th","Fr","Sa"};
        for(int i=0;i<7;++i) {g->setCursor(10+i*33,36);g->setTextColor(sidelink::Cyan);g->print(days[i]);}
        const int first=sidelink::firstWeekday(year,month);
        for(int d=1;d<=sidelink::monthDays(year,month);++d) {int cell=first+d-1;g->setCursor(10+(cell%7)*33,49+(cell/7)*11);g->setTextColor(d==todayDay&&month==todayMonth&&year==todayYear?sidelink::Green:sidelink::Text);g->printf("%2d",d);}
        line(g,126,"</> month  T today  ESC home",sidelink::Dim);
    } else {
        g->setTextColor(sidelink::Yellow);g->setCursor(165,5);g->printf("%lu",(unsigned long)game.score);
        for(int i=0;i<6;++i)sidelink::icon(g,15,game.enemyX[i],game.enemyY[i],sidelink::Accent);
        g->fillTriangle(game.ship,116,game.ship+4,107,game.ship+8,116,sidelink::Cyan);
        if(game.bulletY>=20)g->fillRect(game.bulletX,game.bulletY,2,5,sidelink::Yellow);
        if(game.over) {line(g,67,"GAME OVER",sidelink::Green);line(g,81,"ENTER restarts");}
        line(g,126,"A/D move  SPACE fire  ESC home",sidelink::Dim);
    }
}
}
