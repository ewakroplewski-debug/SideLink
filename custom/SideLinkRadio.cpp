// On-demand MP3 streaming using the engine's existing ESP8266Audio dependency.
// No ESP32-audioI2S/PSRAM dependency and no persistent station credentials.
#include "configuration.h"
#include "SideLinkRadio.h"
#include <algorithm>
#include <cstring>
#include <cstdio>
#if HAS_WIFI && defined(HAS_I2S)
#include "main.h"
#include "AudioThread.h"
#include "AudioFileSourceHTTPStream.h"
#include "AudioFileSourceBuffer.h"
#include "AudioGeneratorMP3.h"
#include "Driver/es8311/es8311.h"
#include <WiFi.h>
#include <Wire.h>
#include <Esp.h>
#include <esp_heap_caps.h>
#include <memory>
#include <new>
#endif

namespace advui {
namespace {
struct Station { const char *name; const char *url; };
const Station stations[] = {
    {"SomaFM / Groove Salad", "http://ice1.somafm.com/groovesalad-128-mp3"},
    {"SomaFM / Drone Zone", "http://ice1.somafm.com/dronezone-128-mp3"},
    {"Radio Paradise", "http://stream.radioparadise.com/mp3-128"},
};
int station = 0;
unsigned volume = 30;
char state[64] = "Wi-Fi required; ENTER starts MP3";
#if HAS_WIFI && defined(HAS_I2S)
std::unique_ptr<AudioFileSourceHTTPStream> source;
std::unique_ptr<AudioFileSourceBuffer> buffered;
std::unique_ptr<AudioGeneratorMP3> decoder;
AudioOutputI2S *output = nullptr;

bool initCodec()
{
    // The ADV's ES8311 derives its internal clock from SCLK/BCLK, not the
    // engine's dummy MCLK pin. Reuse the already initialized shared Wire bus.
    Wire.beginTransmission(0x18);
    if (Wire.endTransmission() != 0) return false;
    codec_config_t cfg = {};
    cfg.input_device = ADC_INPUT_NONE;
    cfg.output_device = DAC_OUTPUT_ALL;
    cfg.i2s.mode = MODE_SLAVE;
    cfg.i2s.fmt = I2S_NORMAL;
    cfg.i2s.rate = RATE_44K;
    cfg.i2s.bits = BIT_LENGTH_16BITS;
    cfg.i2s.channels = CHANNELS2;
    if (es8311_codec_init(&cfg, static_cast<i2c_bus_handle_t>(&Wire), 1, 0x18) != RESULT_OK) return false;
    if (es8311_codec_config_i2s(CODEC_MODE_DECODE, &cfg.i2s) != RESULT_OK) return false;
    if (es8311_codec_ctrl_state_active(CODEC_MODE_DECODE, true) != RESULT_OK) return false;
    es8311_codec_set_voice_volume(75);
    es8311_set_voice_mute(false);
    return true;
}
#endif
void message(const char *s) { snprintf(state, sizeof(state), "%s", s); }
}

bool sidelinkRadioPlaying()
{
#if HAS_WIFI && defined(HAS_I2S)
    return decoder && decoder->isRunning();
#else
    return false;
#endif
}
const char *sidelinkRadioStation() { return stations[station].name; }
const char *sidelinkRadioStatus() { return state; }
unsigned sidelinkRadioVolume() { return volume; }

void sidelinkRadioStop()
{
#if HAS_WIFI && defined(HAS_I2S)
    if (decoder) decoder->stop();
    decoder.reset();
    if (buffered) buffered->close();
    buffered.reset();
    if (source) source->close();
    source.reset();
    if (output && audioThread) audioThread->releaseSideLinkOutput();
    output = nullptr;
#endif
    message("Stopped");
}

void sidelinkRadioToggle()
{
#if HAS_WIFI && defined(HAS_I2S)
    if (sidelinkRadioPlaying()) { sidelinkRadioStop(); return; }
    sidelinkRadioStop();
    if (!config.network.wifi_enabled || WiFi.status() != WL_CONNECTED) { message("No Wi-Fi: W opens Wi-Fi settings"); return; }
    // Both fragmentation and total space matter on this no-PSRAM device.
    if (ESP.getFreeHeap() < 90000 || heap_caps_get_largest_free_block(MALLOC_CAP_8BIT) < 32000) {
        message("Not enough RAM; try MQTT off"); return;
    }
    if (!audioThread) { message("Audio output unavailable"); return; }
    try {
        output = audioThread->borrowSideLinkOutput();
        if (!output || !initCodec()) { sidelinkRadioStop(); message("Speaker codec could not start"); return; }
        output->SetGain(volume * 0.005f);
        source.reset(new (std::nothrow) AudioFileSourceHTTPStream());
        if (!source) { sidelinkRadioStop(); message("No RAM for stream"); return; }
        source->SetReconnect(0, 0);
        if (!source->open(stations[station].url)) { sidelinkRadioStop(); message("Stream unavailable; try next station"); return; }
        buffered.reset(new (std::nothrow) AudioFileSourceBuffer(source.get(), 4096));
        decoder.reset(new (std::nothrow) AudioGeneratorMP3());
        if (!buffered || !decoder || !decoder->begin(buffered.get(), output)) {
            sidelinkRadioStop(); message("MP3 could not start; try next station"); return;
        }
        message("PLAYING / MP3 over Wi-Fi");
    } catch (const std::bad_alloc &) {
        sidelinkRadioStop(); message("Not enough RAM for MP3");
    }
#else
    message("Wi-Fi audio unavailable in this build");
#endif
}
void sidelinkRadioNext(int direction)
{
    sidelinkRadioStop();
    station = (station + (direction < 0 ? 2 : 1)) % 3;
    message("Station selected; ENTER plays");
}
void sidelinkRadioAdjustVolume(int delta)
{
    volume = static_cast<unsigned>(std::max(0, std::min(100, static_cast<int>(volume) + delta)));
#if HAS_WIFI && defined(HAS_I2S)
    if (output) output->SetGain(volume * 0.005f);
#endif
}
void sidelinkRadioLoop()
{
#if HAS_WIFI && defined(HAS_I2S)
    if (!decoder || !decoder->isRunning()) return;
    if (WiFi.status() != WL_CONNECTED) { sidelinkRadioStop(); message("Wi-Fi disconnected"); return; }
    if (!decoder->loop()) { sidelinkRadioStop(); message("Stream ended; ENTER retries"); }
#endif
}
}
