#include "game/audio/network/network_voice_engine.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"




// Next to net/channelmask.cpp: one channel of the table switched on through
// the mask applier 0x00865020 there.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// The channel in eax, its index in ecx (`shl edx,cl`), the table in esi --
// as the three calls in 0x008652D0 lay them down (0x00865394..0x00865398).
int SwitchOn_8650a0Body(void* channel, unsigned index, void* table) {
    At<int>(channel, 0x24) = 1;
    At<int>(channel, 0x28) = 2;
    const unsigned bit = 1u << (index & 31u);
    const unsigned held = At<unsigned>(table, 0x18);
    if (held != (held | bit)) {
        At<unsigned>(table, 0x18) = held | bit;
    }
    return audio::NetworkVoiceEngine::ApplyVoiceMask(
        static_cast<audio::NetworkVoiceEngineState*>(table), At<unsigned>(table, 0x1c) | bit);
}

}  // namespace

// 0x008650A0, 47 bytes. The channel's +0x24 set to 1 and +0x28 to 2; the
// channel's bit is added to the table's +0x18 (stored only when it was
// missing) and the mask +0x1C with that bit goes to 0x00865020, whose eax
// is left as it is. Nothing on the stack, bare `ret`.
NFS_TAKE_EAX_ECX_ESI_CDECL_R(0, int, SwitchOn_8650a0, (), SwitchOn_8650a0Body)

}  // namespace nfs::net

NFS_BIND_CODE(0x008650a0, nfs::net::SwitchOn_8650a0);
NFS_DIAGNOSTIC_CODE(0x008650a0, nfs::net::SwitchOn_8650a0);
