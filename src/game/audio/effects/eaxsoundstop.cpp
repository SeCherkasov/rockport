#include "core/hook.h"
#include "game/audio/effects/sfx_object.h"

namespace nfs::audio {
// 004F4BA0 retains the StopAll full EAX and normalizes only its low byte.
unsigned NFS_THISCALL StopAll_4f4ba0(void*) __attribute__((naked, noipa));
unsigned NFS_THISCALL StopAll_4f4ba0(void*) {
    asm volatile("call %P[stop]\n\ttest %%al,%%al\n\tsetne %%al\n\tret"
        :: [stop] "i"(&SFXObj::StopAll) : "memory", "cc");
}
} // namespace nfs::audio
NFS_BIND_CODE(0x004f4ba0, nfs::audio::StopAll_4f4ba0);
NFS_DIAGNOSTIC_CODE(0x004f4ba0, nfs::audio::StopAll_4f4ba0);
