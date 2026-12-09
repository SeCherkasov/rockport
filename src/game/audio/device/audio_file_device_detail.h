#pragma once
#include "game/audio/device/audio_file_device.h"
#include "game/audio/registry/audio_group_registry.h"
#include "game/thread/cooperative_timers.h"
#include "game/file/async/async_file.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"
namespace nfs::audio {
int Offset_4b2b70(int,int,int);
}
namespace nfs::file { unsigned CurrentTick(); }
namespace nfs::audio::file_device_detail {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
inline unsigned LoadWord(const volatile unsigned& word) { unsigned answer;asm volatile("mov %1,%0" : "=r"(answer) : "m"(word) : "memory");return answer; }
inline unsigned BaseTable(){return NFS_AT(rdata_008C5FD8);}
inline unsigned AsyncTable(){return NFS_AT(rdata_008C5FD8,0x34);}
inline thread::CooperativeTimers::Callback* ServiceCallback() {
    return &AudioGroupRegistry::ServiceTimer;
}
}
