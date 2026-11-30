#pragma once
#include <cstdint>
namespace advui {
bool sidelinkRadioPlaying();
void sidelinkRadioToggle();
void sidelinkRadioStop();
void sidelinkRadioNext(int direction);
void sidelinkRadioAdjustVolume(int delta);
void sidelinkRadioLoop();
const char *sidelinkRadioStation();
const char *sidelinkRadioStatus();
unsigned sidelinkRadioVolume();
}
