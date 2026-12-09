#include "game/audio/state/audio_clock_state.h"
#include "game/audio/registry/audio_group_registry_slots.h"
#include "game/audio/registry/audio_group_registry.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "core/original_data/shared/objects.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.

// TellSelectedDevices, EA library unit 22.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x0082E090 -- tell every device that the given mask selects, four passes
// over the table, what the caller wants it to do.
//
// cdecl, four stack arguments, bare `ret`. The answer is -18 when the
// subsystem would not open at all, -8 when nothing was told anything, and 0
// when at least one device was.
//
// The table is the array the pointer at 0x009C2964 names, walked by byte
// offset from 0x40 to 0x9C -- twenty-four slots -- with the slot's own index
// selecting a bit of the mask. Each pass is guarded by 0x0082E390, which is
// asked with the pass number and the mask, and the whole thing is bracketed by
// 0x00829410 and 0x00829450.
//
// A device that is told anything gets four words written, and the fifth comes
// out of a virtual call -- slot 11 of the object at +0x12C -- whose sixteen-bit
// answer lands at +0x18. The flag byte is written twice: sign-extended to a
// word at +0x1A, and as itself at +0x03.
int TellSelectedDevices_82e090(unsigned mask, unsigned char flag, unsigned what,
                               unsigned short extra) {
    using GuardFn = unsigned (int pass, unsigned mask);
    using AskFn = unsigned short NFS_THISCALL(void* owner);
    using CloseFn = int ();

    if (::nfs::audio::AudioGroupRegistry::Acquire() == 0) {
        return -18;
    }

    int answer = -8;
    for (int pass = 0; pass < 4; ++pass) {
        if (AudioGroupRegistry::ActivateBank(pass, mask) == 0) {
            continue;
        }
        int index = 0;
        for (unsigned offset = 0x40; offset < 0xa0; offset += 4) {
            void* const device =
                At<void*>(Global<unsigned char*>(::nfs::audio::ActiveBankAddress()), offset);
            if (device != nullptr && (mask & (1u << index)) != 0) {
                At<unsigned>(device, 0x14) = what;
                At<unsigned>(device, 0x10) = ::nfs::audio::AudioGroupTimestamp();
                At<unsigned short>(device, 0x1c) = extra;
                void* const owner = At<void*>(device, 0x12c);
                At<unsigned short>(device, 0x18) =
                    ::nfs::CodeAt<AskFn>(At<unsigned>(At<void*>(owner, 0),
                                                      0x2c))(owner);
                At<short>(device, 0x1a) = static_cast<signed char>(flag);
                At<unsigned char>(device, 0x03) = flag;
                answer = 0;
            }
            index += 1;
        }
    }

    ::nfs::audio::AudioGroupRegistry::Release();
    return answer;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0082e090, nfs::audio::TellSelectedDevices_82e090);
NFS_DIAGNOSTIC_CODE(0x0082e090, nfs::audio::TellSelectedDevices_82e090);
