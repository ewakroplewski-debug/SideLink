#pragma once
#include "AdvDisplay.h"
#include <cstdint>
namespace advui {
enum class PocketApp : uint8_t { Notes, Calculator, Calendar, Shooter };
void sidelinkAppOpen(PocketApp app, uint32_t epoch, int32_t utcMinutes);
void sidelinkAppKey(PocketApp app, unsigned char key);
void sidelinkAppDraw(lgfx::LGFXBase *g, PocketApp app);
void sidelinkAppLoop(PocketApp app, uint32_t now);
bool sidelinkAppLeave(PocketApp app); // false keeps an unsaved note open
}
