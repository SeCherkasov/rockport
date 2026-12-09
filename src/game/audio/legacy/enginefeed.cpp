#include "game/audio/voices/voice_channel_feed.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::audio {
// This output callback rotates the actual caller packet before the tail feed.
// Keeping those cells matters when the encoded source aliases the packet, or
// when the clock callback changes a later flag/data/size word.
__attribute__((naked))
int Feed_8648b0(void*, unsigned, void*, unsigned) {
    asm volatile("mov 12(%%esp),%%eax\n\tcmpl $1,0x44(%%eax)\n\tjne 1f\n\t"
                 "mov 8(%%esp),%%edx\n\tmov 4(%%esp),%%ecx\n\t"
                 "mov %%edx,12(%%esp)\n\tmov %%ecx,8(%%esp)\n\t"
                 "mov %%eax,4(%%esp)\n\tjmp %P[feed]\n\t1: ret"
                 : : [feed] "i"(&VoiceChannelFeed::Feed) : "memory");
}
} // namespace nfs::audio
NFS_BIND_CODE(0x008648b0, nfs::audio::Feed_8648b0);
NFS_DIAGNOSTIC_CODE(0x008648b0, nfs::audio::Feed_8648b0);
