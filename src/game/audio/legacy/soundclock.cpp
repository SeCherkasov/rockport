#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"

// The clock of the sound library's slot tables: a hook the host may set at
// 0x009C2C08. Read by TakeSlot_8320b7 (audio/findentry12.cpp),
// audio/delivermessage.cpp and audio/pickbestentry.cpp; belongs next to
// audio/pickbestentry.cpp.

namespace nfs::audio {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// The hook at 0x009C2C08: no stack words (all three callers push nothing
// for it and clean nothing after), answer in eax.
using Clock834580Fn = unsigned();

// 0x00834580, 15 bytes. With the hook set, tail-jumps to it (ecx holds
// the hook, the stack passes through untouched); without it answers 0.
// cdecl, no words, bare `ret`.
unsigned Clock_834580() {
    Clock834580Fn* const hook = Global<Clock834580Fn*>(NFS_AT(bss_009C2C08));
    if (hook == nullptr) {
        return 0;
    }
    return hook();
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00834580, nfs::audio::Clock_834580);
NFS_DIAGNOSTIC_CODE(0x00834580, nfs::audio::Clock_834580);
