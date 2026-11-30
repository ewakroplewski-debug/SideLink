// 3 local 10-second slots, 16 kHz unsigned 8-bit PCM, no SD/PSRAM required.
// I2S DMA and 512-byte transfers are allocated only while recording/playing.
#include "configuration.h"
#include "SideLinkVoice.h"
#include "SideLinkTheme.h"
#include "FSCommon.h"
#include "main.h"
#include "AudioThread.h"
#include "Driver/es8311/es8311.h"
#include <Wire.h>
#include <driver/i2s.h>
#include <esp_heap_caps.h>
#include <cstdio>
#include <cstring>
#include <new>

namespace advui {
namespace {
constexpr uint32_t Rate=16000, MaxBytes=Rate*10, Reserve=256*1024;
constexpr uint32_t Magic=0x31564c53; // SLV1; uint32 length then unsigned PCM
int slot=0;
enum class Activity { Idle, Record, Play };
Activity activity=Activity::Idle;
bool confirmDelete=false, enabled=false, leased=false;
constexpr i2s_port_t Port=I2S_NUM_1;
bool installed=false;
File file;
uint32_t bytes=0, remaining=0, started=0;
const char *state="ENTER record / P play";
char path[32]={}, temporary[36]={};
void paths() {snprintf(path,sizeof(path),"/sidelink-voice-%d.pcm",slot+1);snprintf(temporary,sizeof(temporary),"%s.tmp",path);}
bool room() { return FSCom.totalBytes()>FSCom.usedBytes()+Reserve+MaxBytes+8; }
bool beginChannel(bool record) {
    if(heap_caps_get_free_size(MALLOC_CAP_8BIT)<60000 || heap_caps_get_largest_free_block(MALLOC_CAP_8BIT)<12000) {
        state="Low RAM; close other activity"; return false;
    }
    if(!audioThread || !audioThread->borrowSideLinkOutput()) {state="Audio busy / unavailable";return false;}
    leased=true;
    if(!sidelinkAudioCodec(record)) {state="ES8311 codec unavailable";return false;}
    // The pinned Meshtastic ESP8266Audio fork uses the legacy IDF driver.
    // Mixing i2s_std with it aborts at startup even if both are never active.
    i2s_config_t cfg={};
    cfg.mode=static_cast<i2s_mode_t>(I2S_MODE_MASTER|(record?I2S_MODE_RX:I2S_MODE_TX));
    cfg.sample_rate=Rate;cfg.bits_per_sample=I2S_BITS_PER_SAMPLE_16BIT;
    cfg.channel_format=I2S_CHANNEL_FMT_RIGHT_LEFT;
    cfg.communication_format=I2S_COMM_FORMAT_STAND_I2S;
    cfg.intr_alloc_flags=ESP_INTR_FLAG_LEVEL1;
    cfg.dma_buf_count=4;cfg.dma_buf_len=128;cfg.use_apll=false;
    cfg.tx_desc_auto_clear=true;
    if(i2s_driver_install(Port,&cfg,0,nullptr)!=ESP_OK) {state="I2S driver unavailable";return false;}
    installed=true;
    i2s_pin_config_t pins={};
    pins.mck_io_num=I2S_PIN_NO_CHANGE;
    pins.bck_io_num=DAC_I2S_BCK;pins.ws_io_num=DAC_I2S_WS;
    pins.data_out_num=record?I2S_PIN_NO_CHANGE:DAC_I2S_DOUT;
    pins.data_in_num=record?DAC_I2S_DIN:I2S_PIN_NO_CHANGE;
    enabled=i2s_set_pin(Port,&pins)==ESP_OK;
    if(!enabled)state="I2S pins unavailable";
    return enabled;
}
void finish(bool commit) {
    const bool recording=activity==Activity::Record;
    if(installed) {i2s_driver_uninstall(Port);installed=false;}
    enabled=false;
    activity=Activity::Idle;
    if(leased&&audioThread) {sidelinkAudioCodec(false);audioThread->releaseSideLinkOutput();}
    leased=false;
    // Release the audio lease before filesystem methods can allocate or throw.
    bool good=true;
    if(file) {
        if(recording&&commit) {
            good=file.seek(4)&&file.write(reinterpret_cast<const uint8_t *>(&bytes),4)==4;
            file.flush();
        }
        file.close();
    }
    if(recording) {
        if(commit&&good&&bytes) {good=FSCom.rename(temporary,path);state=good?"Saved locally / P play":"Save failed";}
        else state="Recording discarded";
        if(!commit||!good||!bytes)FSCom.remove(temporary);
    }

}
void begin(bool record) {
    paths();
    if(record&&FSCom.exists(path)){state="Slot full: D then Y deletes";return;}
    if(record&&!room()){state="Storage low; recording refused";return;}
    if(!beginChannel(record)){finish(false);return;}
    bytes=0;
    if(record) {
        file=FSCom.open(temporary,"w");activity=Activity::Record;
        const uint32_t header[]={Magic,0};
        if(!file||file.write(reinterpret_cast<const uint8_t *>(header),8)!=8){finish(false);state="Cannot create memo";return;}
        started=millis();state="RECORDING: ENTER stops (10 sec max)";
    } else {
        file=FSCom.open(path,"r");uint32_t header[2]={};
        if(!file||file.read(reinterpret_cast<uint8_t *>(header),8)!=8 || header[0]!=Magic || !header[1] || header[1]>MaxBytes || file.size()!=header[1]+8) {
            finish(false);state="Empty or incomplete memo";return;
        }
        remaining=header[1];activity=Activity::Play;state="PLAYING: ENTER stops";
    }
}
}
bool sidelinkAudioCodec(bool recording) {
    codec_config_t cfg={};
    cfg.input_device=recording?ADC_INPUT_ALL:ADC_INPUT_NONE;
    cfg.output_device=DAC_OUTPUT_ALL;
    cfg.i2s.mode=MODE_SLAVE;cfg.i2s.fmt=I2S_NORMAL;cfg.i2s.rate=RATE_16K;
    cfg.i2s.bits=BIT_LENGTH_16BITS;cfg.i2s.channels=CHANNELS2;
    const auto mode=recording?CODEC_MODE_ENCODE:CODEC_MODE_DECODE;
    if(es8311_codec_init(&cfg,static_cast<i2c_bus_handle_t>(&Wire),1,0x18)!=RESULT_OK)return false;
    if(es8311_codec_config_i2s(mode,&cfg.i2s)!=RESULT_OK)return false;
    if(es8311_codec_ctrl_state_active(mode,true)!=RESULT_OK)return false;
    if(recording)es8311_set_mic_gain(ES8311MIC_GAIN_24DB);
    es8311_codec_set_voice_volume(65);es8311_set_voice_mute(recording);
    return true;
}
bool sidelinkVoiceBusy(){return activity!=Activity::Idle;}
void sidelinkVoiceOpen(){confirmDelete=false;state="ENTER record / P play";paths();}
void sidelinkVoiceStop(){try{finish(true);}catch(const std::bad_alloc &){state="Storage operation failed";}}
void sidelinkVoiceKey(unsigned char key) {
    try {
        if(confirmDelete){confirmDelete=false;if(key=='y'||key=='Y'){paths();state=FSCom.remove(path)?"Memo deleted":"Slot empty / delete failed";}else state="Delete cancelled";return;}
        if(sidelinkVoiceBusy()){if(key==13)sidelinkVoiceStop();return;}
        if(key>='1'&&key<='3'){slot=key-'1';paths();state="ENTER record / P play";}
        else if(key==13)begin(true);
        else if(key=='p'||key=='P')begin(false);
        else if(key=='d'||key=='D'){confirmDelete=true;state="Delete selected memo? Y confirms";}
    }catch(const std::bad_alloc &){finish(false);state="Low RAM; operation cancelled";}
}
void sidelinkVoiceLoop() {
    if(!sidelinkVoiceBusy())return;
    try {
        // Each pass transfers at most 32ms of audio; reads never wait for DMA.
        for(int pass=0;pass<4&&sidelinkVoiceBusy();++pass) {
            int16_t stereo[256]={};uint8_t pcm[128]={};size_t count=0;
            if(activity==Activity::Record) {
                const esp_err_t result=i2s_read(Port,stereo,sizeof(stereo),&count,0);
                if(result!=ESP_OK&&result!=ESP_ERR_TIMEOUT){finish(false);state="Microphone read failed";return;}
                const size_t n=count/4;
                for(size_t i=0;i<n;++i)pcm[i]=static_cast<uint8_t>((static_cast<int32_t>(stereo[i*2])>>8)+128);
                if(n&&file.write(pcm,n)!=n){finish(false);state="Storage write failed";return;}
                bytes+=n;
                if(bytes>=MaxBytes||millis()-started>=10000){finish(true);return;}
                if(!n)return;
            } else {
                // Rewind samples that did not fit DMA; never busy-wait on TX.
                const size_t n=remaining<sizeof(pcm)?remaining:sizeof(pcm);
                const size_t pos=file.position();
                if(file.read(pcm,n)!=n){finish(false);state="Memo read failed";return;}
                for(size_t i=0;i<n;++i)stereo[i*2]=stereo[i*2+1]=(static_cast<int>(pcm[i])-128)*256;
                const esp_err_t result=i2s_write(Port,stereo,n*4,&count,0);
                if(result!=ESP_OK&&result!=ESP_ERR_TIMEOUT){finish(false);state="Speaker write failed";return;}
                const size_t consumed=count/4;remaining-=consumed;bytes+=consumed;
                if(!file.seek(pos+consumed)){finish(false);state="Memo seek failed";return;}
                if(!remaining){finish(false);state="Playback complete";return;}
                if(consumed<n)return;
            }
        }
    }catch(const std::bad_alloc &){finish(false);state="Low RAM; memo stopped";}
}
void sidelinkVoiceDraw(lgfx::LGFXBase *g) {
    g->setFont(&lgfx::fonts::Font0);g->setTextSize(1);g->fillScreen(sidelink::Background);
    sidelink::window(g,"VOICE MEMOS",8);
    g->setTextColor(sidelink::Yellow);g->setCursor(5,27);g->printf("Slot %d / 3   %.1f sec",slot+1,bytes/static_cast<float>(Rate));
    g->setTextColor(activity==Activity::Record?sidelink::Accent:sidelink::Text);g->setCursor(5,46);g->print(state);
    g->setTextColor(sidelink::Cyan);g->setCursor(5,67);g->print("Local only / 10 seconds per memo");
    g->setTextColor(sidelink::Dim);g->setCursor(5,84);g->print("1-3 slot  ENTER record/stop");
    g->setCursor(5,98);g->print("P play  D delete (then Y)");
    g->setCursor(5,126);g->print("ESC saves/stops and returns home");
}
}
