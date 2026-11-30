#pragma once
#include <cmath>
#include <cstdint>
#include <cstdlib>

namespace advui { namespace sidelink {
// Bounded, allocation-free expression parser: normal precedence, unary signs,
// parentheses, decimals. Depth and input length are bounded by the caller.
class Calculator {
    const char *p;
    bool good = true;
    unsigned depth = 0;
    void spaces() { while (*p == ' ') ++p; }
    double atom() {
        spaces();
        if (++depth > 12) { good = false; --depth; return 0; }
        double v = 0;
        if (*p == '+' || *p == '-') { const char sign = *p++; v = atom(); if (sign == '-') v = -v; }
        else if (*p == '(') { ++p; v = sum(); spaces(); if (*p == ')') ++p; else good = false; }
        else {
            char *end = nullptr;
            if ((*p < '0' || *p > '9') && *p != '.') good = false;
            else { v = std::strtod(p, &end); if (end == p) good = false; else p = end; }
        }
        --depth;
        return v;
    }
    double product() {
        double v = atom(); spaces();
        while (good && (*p == '*' || *p == '/')) {
            const char op = *p++; const double rhs = atom();
            if (op == '*') v *= rhs;
            else if (rhs == 0) good = false;
            else v /= rhs;
            spaces();
        }
        return v;
    }
    double sum() {
        double v = product(); spaces();
        while (good && (*p == '+' || *p == '-')) {
            const char op = *p++; const double rhs = product();
            v += op == '+' ? rhs : -rhs; spaces();
        }
        return v;
    }
public:
    explicit Calculator(const char *text) : p(text) {}
    bool evaluate(double &result) { result = sum(); spaces(); return good && !*p && std::isfinite(result); }
};
constexpr bool leapYear(int year) { return year % 4 == 0 && (year % 100 != 0 || year % 400 == 0); }
constexpr int monthDays(int year, int month) {
    return month == 2 ? (leapYear(year) ? 29 : 28) :
        ((month == 4 || month == 6 || month == 9 || month == 11) ? 30 : 31);
}
// Sunday=0, valid for the UI's 1970..2099 browsing range.
inline int firstWeekday(int year, int month) {
    static constexpr int offset[] = {0,3,2,5,0,3,5,1,4,6,2,4};
    const int y = year - (month < 3);
    return (y + y/4 - y/100 + y/400 + offset[month-1] + 1) % 7;
}
struct Shooter {
    int16_t ship = 116, bulletX = 0, bulletY = -1;
    int16_t enemyX[6] = {}, enemyY[6] = {};
    uint32_t score = 0, ticks = 0;
    bool over = false;
    void reset() { *this = Shooter{}; for (int i=0;i<6;++i) { enemyX[i]=12+i*37; enemyY[i]=24+(i%2)*15; } }
    void move(int d) { ship += d; if(ship<4)ship=4; if(ship>228)ship=228; }
    void fire() { if (!over && bulletY < 0) { bulletX=ship+3; bulletY=108; } }
    void step() {
        if (over) return;
        ++ticks;
        if (bulletY >= 0) bulletY -= 7;
        for(int i=0;i<6;++i) {
            if (ticks%5==0) ++enemyY[i];
            if (bulletY>=0 && bulletX>=enemyX[i] && bulletX<=enemyX[i]+9 && bulletY<=enemyY[i]+8 && bulletY+7>=enemyY[i]) {
                ++score; bulletY=-1; enemyY[i]=22; enemyX[i]=4+((ticks*13+i*37)%220);
            }
            if (enemyY[i]>=106) over=true;
        }
    }
};
}} // namespace advui::sidelink
