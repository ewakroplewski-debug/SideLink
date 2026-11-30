#pragma once
#include "AdvDisplay.h"
namespace advui {
bool sidelinkVoiceBusy();
void sidelinkVoiceOpen();
void sidelinkVoiceKey(unsigned char key);
void sidelinkVoiceStop();
void sidelinkVoiceLoop();
void sidelinkVoiceDraw(lgfx::LGFXBase *g);
bool sidelinkAudioCodec(bool recording); // shared by short retro alerts
}
