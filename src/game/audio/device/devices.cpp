#include "game/audio/registry/audio_group_registry.h"
#include "game/audio/registry/audio_group_registry_slots.h"
#include "game/thread/cooperative_timers.h"
#include "game/memory/runtime_memory.h"
#include "game/memory/release_transport.h"
#include "game/memory/scalar_deleting_entry.h"
#include "game/file/async/async_file.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
void* NFS_THISCALL Construct_82a280(void* self);;
using Construct_82a280Fn = void* NFS_THISCALL(void* self);;
int SetByte_f0_81d06c(int handle, int value);
using SetByte_f0_81d06cFn = int(int handle, int value);
}  // namespace nfs::audio

// Declared here because the definitions live in a sibling file of the
// same wave; the original calls these by address, and hooking them
// would send an OriginalAt call back to us.
namespace nfs::audio {
int SetChannelValue_81cfcc(int handle, int channel, int value);
}  // namespace nfs::audio

// One contiguous run of the library that sits between 0x0082AA60 and
// 0x0082D030 -- a device layer built out of four objects whose vtables are
// 0x008C5DE8, 0x008C5E98, 0x008C5F30, 0x008C5FD8 and 0x008C60B0, plus the
// free functions that read the four resident bank slots.
//
// Nothing here allocates or frees on its own: every block still goes back
// through 0x008294A0, the same entry the original hands it to, and the one
// allocation goes through 0x00829480.







namespace nfs::audio {
namespace {

// 0x82A1A0 is the shared audio device's base deletion slot.
__attribute__((naked, noipa))
void* NFS_THISCALL DeleteAudioDeviceBase(void*, unsigned) {
    NFS_DELETE_AFTER_FRAMED_BASE_DISPATCH_KEEP_ECX(
        NFS_AT(rdata_008C5DE8), &memory::runtime::ReleaseUnspecified);
}

}  // namespace

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// Still the original's: the pool allocator pair, the lock pair, and the
// records the objects below hand work to.
using AllocFn = void*(unsigned);                    // 0x00829480
using FreeFn = int (void*);                         // 0x008294A0
using LockFn = int ();                              // 0x0081BCCB
using UnlockFn = int ();                            // 0x0081BCD9
using ClaimFn = int();                              // 0x00829410
using ReleaseFn = void();                           // 0x00829450


}  // namespace

// 0x0082CD10. How many of the four heads stand and carry something at +0x18.
// The four addresses are named one by one here because the original names
// them one by one.
namespace {

int Standing(void* head) {
    return head != nullptr && At<void*>(head, 0x18) != nullptr ? 1 : 0;
}

}  // namespace

int CountStanding_82cd10() {
    const auto& slots = ResidentBankSlots();
    int total = Standing(slots[0]);
    total += Standing(slots[1]);
    total += Standing(slots[2]);
    total += Standing(slots[3]);
    return total;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0082cd10, nfs::audio::CountStanding_82cd10);
NFS_DIAGNOSTIC_CODE(0x0082cd10, nfs::audio::CountStanding_82cd10);
NFS_BIND_CODE(0x0082a1a0, nfs::audio::DeleteAudioDeviceBase);
NFS_DIAGNOSTIC_CODE(0x0082a1a0, nfs::audio::DeleteAudioDeviceBase);
