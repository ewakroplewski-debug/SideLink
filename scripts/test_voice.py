#!/usr/bin/env python3
"""Compile the production memo state machine with fault-injected FS/I2S APIs.

This checks storage and cleanup, not physical microphone or speaker quality.
"""
from pathlib import Path
import os
import subprocess
import tempfile

root=Path(__file__).resolve().parents[1]
stub=r'''
#pragma once
#include <algorithm>
#include <cstdint>
#include <cstddef>
#include <cstring>
#include <map>
#include <string>
#include <vector>
#include <cstdarg>
inline uint32_t nowMs=0;
inline uint32_t millis(){return nowMs;}
namespace lgfx {
namespace fonts {inline int Font0;}
struct LGFXBase {
 void setFont(int*){} void setTextSize(int){} void fillScreen(uint16_t){}
 void fillRect(int,int,int,int,uint16_t){} void drawFastHLine(int,int,int,uint16_t){}
 void setTextColor(uint16_t){} void setCursor(int,int){} void print(const char*){}
 void printf(const char*,...){}
};
}
inline std::map<std::string,std::vector<uint8_t>> disk;
inline bool throwRename=false;
inline size_t diskFree=1024*1024, heapFree=100000, heapBlock=50000;
struct File {
 std::string name; size_t pos=0; bool opened=false;
 explicit operator bool()const{return opened;}
 size_t write(const uint8_t *p,size_t n){if(!opened)return 0;auto &v=disk[name];v.resize(std::max(v.size(),pos+n));std::copy(p,p+n,v.begin()+pos);pos+=n;return n;}
 size_t read(uint8_t *p,size_t n){if(!opened)return 0;auto &v=disk[name];n=std::min(n,v.size()-pos);std::copy(v.begin()+pos,v.begin()+pos+n,p);pos+=n;return n;}
 bool seek(size_t n){if(!opened||n>disk[name].size())return false;pos=n;return true;}
 size_t position(){return pos;} size_t size(){return disk[name].size();}
 void flush(){} void close(){opened=false;}
};
struct Filesystem {
 size_t totalBytes(){return 1572864;} size_t usedBytes(){return totalBytes()-diskFree;}
 bool exists(const char *p){return disk.count(p);}
 File open(const char *p,const char *mode){File f;if(*mode=='w')disk[p].clear();else if(!exists(p))return f;f.name=p;f.opened=true;return f;}
 bool rename(const char *a,const char *b){if(throwRename)throw std::bad_alloc();if(!exists(a)||exists(b))return false;disk[b]=disk[a];disk.erase(a);return true;}
 bool remove(const char *p){return disk.erase(p)>0;}
};
inline Filesystem FSCom;
struct AudioThread {
 bool leased=false;
 void *borrowSideLinkOutput(){if(leased)return nullptr;leased=true;return this;}
 void releaseSideLinkOutput(){leased=false;}
};
inline AudioThread audioInstance;
inline AudioThread *audioThread=&audioInstance;
inline size_t heap_caps_get_free_size(int){return heapFree;}
inline size_t heap_caps_get_largest_free_block(int){return heapBlock;}
constexpr int MALLOC_CAP_8BIT=1;
using esp_err_t=int; using i2s_port_t=int; using i2s_mode_t=int;
constexpr int I2S_NUM_1=1,I2S_MODE_MASTER=1,I2S_MODE_RX=2,I2S_MODE_TX=4;
constexpr int ESP_OK=0, ESP_ERR_TIMEOUT=1, ESP_INTR_FLAG_LEVEL1=1;
constexpr int I2S_BITS_PER_SAMPLE_16BIT=16,I2S_CHANNEL_FMT_RIGHT_LEFT=0,I2S_COMM_FORMAT_STAND_I2S=1,I2S_PIN_NO_CHANGE=-1;
constexpr int DAC_I2S_BCK=41,DAC_I2S_WS=43,DAC_I2S_DOUT=42,DAC_I2S_DIN=46;
struct i2s_config_t {int mode,sample_rate,bits_per_sample,channel_format,communication_format,intr_alloc_flags,dma_buf_count,dma_buf_len;bool use_apll,tx_desc_auto_clear;};
struct i2s_pin_config_t {int mck_io_num,bck_io_num,ws_io_num,data_out_num,data_in_num;};
inline bool driver=false, failInstall=false, failRead=false;
inline int i2s_driver_install(int,i2s_config_t*,int,void*){if(failInstall)return 2;driver=true;return 0;}
inline int i2s_set_pin(int,i2s_pin_config_t*){return 0;}
inline int i2s_driver_uninstall(int){driver=false;return 0;}
inline int i2s_read(int,void *p,size_t n,size_t *count,int){if(failRead)return 2;std::memset(p,64,n);*count=n;return 0;}
inline int i2s_write(int,void*,size_t n,size_t *count,int){*count=n;return 0;}
constexpr int ADC_INPUT_ALL=1,ADC_INPUT_NONE=0,DAC_OUTPUT_ALL=1,MODE_SLAVE=0,I2S_NORMAL=0,RATE_16K=16000,BIT_LENGTH_16BITS=16,CHANNELS2=2,CODEC_MODE_ENCODE=1,CODEC_MODE_DECODE=2,RESULT_OK=0,ES8311MIC_GAIN_24DB=24;
struct Definition{int mode,fmt,rate,bits,channels;};struct codec_config_t{int input_device,output_device;Definition i2s;};
using i2c_bus_handle_t=void*;
inline int Wire=0,codecResult=0;
inline int es8311_codec_init(codec_config_t*,void*,int,int){return codecResult;}
inline int es8311_codec_config_i2s(int,Definition*){return 0;}
inline int es8311_codec_ctrl_state_active(int,bool){return 0;}
inline int es8311_set_mic_gain(int){return 0;} inline int es8311_codec_set_voice_volume(int){return 0;} inline int es8311_set_voice_mute(bool){return 0;}
'''
test=r'''
#include "SideLinkVoice.h"
#include <cassert>
using namespace advui;
void released(){assert(!sidelinkVoiceBusy()&&!driver&&!audioInstance.leased);}
int main(){
 sidelinkVoiceOpen();released();
 sidelinkVoiceKey(13);assert(sidelinkVoiceBusy()&&driver&&audioInstance.leased);
 sidelinkVoiceLoop();nowMs=10000;sidelinkVoiceLoop();released();
 const std::string path="/sidelink-voice-1.pcm";
 assert(disk.count(path)&&disk[path].size()>8&&!disk.count(path+".tmp"));
 auto saved=disk[path];sidelinkVoiceKey(13);released();assert(disk[path]==saved);
 sidelinkVoiceKey('p');assert(sidelinkVoiceBusy());
 for(int i=0;i<100&&sidelinkVoiceBusy();++i) {sidelinkVoiceLoop();}
 released();assert(disk[path]==saved);
 sidelinkVoiceKey('d');sidelinkVoiceKey('n');assert(disk[path]==saved);
 sidelinkVoiceKey('d');sidelinkVoiceKey('y');assert(!disk.count(path));
 diskFree=0;sidelinkVoiceKey(13);released();diskFree=1024*1024;
 heapFree=100;sidelinkVoiceKey(13);released();heapFree=100000;
 heapBlock=100;sidelinkVoiceKey(13);released();heapBlock=50000;
 failInstall=true;sidelinkVoiceKey(13);released();failInstall=false;
 codecResult=1;sidelinkVoiceKey(13);released();codecResult=0;
 sidelinkVoiceKey('p');released();
 sidelinkVoiceKey('2');sidelinkVoiceKey(13);assert(sidelinkVoiceBusy());
 failRead=true;sidelinkVoiceLoop();released();failRead=false;
 assert(!disk.count("/sidelink-voice-2.pcm"));
 sidelinkVoiceKey(13);sidelinkVoiceLoop();throwRename=true;sidelinkVoiceStop();released();throwRename=false;
 sidelinkVoiceKey('3');sidelinkVoiceKey(13);sidelinkVoiceLoop();sidelinkVoiceStop();released();
 assert(disk.count("/sidelink-voice-3.pcm"));
 disk["/sidelink-voice-3.pcm"].resize(5);sidelinkVoiceKey('p');released();
}
'''
with tempfile.TemporaryDirectory() as d:
    tmp=Path(d);(tmp/'stub.h').write_text(stub)
    for name in ('configuration.h','AdvDisplay.h','FSCommon.h','main.h','AudioThread.h','Wire.h','esp_heap_caps.h','Driver/es8311/es8311.h','driver/i2s.h'):
        p=tmp/name;p.parent.mkdir(parents=True,exist_ok=True);p.write_text('#include "stub.h"\n')
    cpp=tmp/'test.cpp';cpp.write_text(test);exe=tmp/'test'
    subprocess.run([os.environ.get('CXX','c++'),'-std=c++17','-Wall','-Wextra','-Werror',
                    '-fsanitize=address,undefined','-fno-omit-frame-pointer','-I',str(tmp),'-I',str(root/'custom'),
                    str(root/'custom/SideLinkVoice.cpp'),str(cpp),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
print('Voice memo record/play/delete, corruption, capacity and resource cleanup checks passed.')
