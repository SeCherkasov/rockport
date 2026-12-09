#pragma once
#include "game/audio/formats/audio_parameter_record.h"
#include "game/audio/players/aems_bank_player.h"
#include "game/audio/voices/voice_group_playback.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"
namespace nfs::audio {
int ValidateHandle_81f7cb(int);
int Position_81f7ff(int);
}
namespace nfs::audio::aems_player_detail {
template<class T>T& At(void* p,unsigned off){return *reinterpret_cast<T*>(static_cast<unsigned char*>(p)+off);}
template<class T>T& Global(unsigned address){return *reinterpret_cast<T*>(address);}
#define AEMS_X87 "st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)"
#define AEMS_KERNEL __attribute__((noipa,optimize("no-omit-frame-pointer")))
#define AEMS_FRAME volatile unsigned anchor=0; asm volatile("" : : "m"(anchor) : "memory")
inline AemsBankPlayer* Capture(volatile unsigned* words){auto* player=reinterpret_cast<AemsBankPlayer*>(words[0]);asm volatile("" : "+r"(player) : : "memory");return player;}
int ResetPlayer(AemsBankPlayer* player);
inline int Signed(unsigned word){return __builtin_bit_cast(int,word);}
}
