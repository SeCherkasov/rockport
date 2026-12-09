#include "game/audio/speech/current_sound_ai.h"
#include "game/sim/world.h"
#include "game/audio/state/audio_feature_gates.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/memory/legacy/memory.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
void* NFS_THISCALL Construct_7200c0(void* self);
}  // namespace nfs::audio



// Create, zSpeech.obj.

// zSpeech.obj: the factory registered at 0x009926EC (0x00889C50).

namespace nfs::audio {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x005D29D0 -- FastMem_Alloc: thiscall, `ret 0x8`.
// 0x007200C0 -- the manager's constructor: thiscall, bare `ret`, `self`.
using Construct7207c0Fn = void* NFS_THISCALL(void* self);

}  // namespace

// 0x007207C0, 134 bytes. Nothing (0) while the word at 0x008F86F8 is zero
// or in user mode 1 (0x006E8DF0). An existing manager at 0x00993CC8 counts
// one more user at 0x009922B4 and is answered as its part at +0x2C.
// Otherwise 0x258 bytes come from gFastMem (0x00925B30, FastMem_Alloc
// 0x005D29D0 with tag 0); a null block answers 0, else the constructor
// (0x007200C0) runs and a non-null answer is returned at +0x2C -- without
// the count, `jne` at 0x00720833 lands past the increment. The EH frame only
// unwinds the allocation. cdecl, no stack words, bare `ret`.
void* Create_7207c0() {
    if (Global<int>(NFS_ADDR(::nfs::audio::AudioGates().masterMask)) == 0) {
        return nullptr;
    }
    if (::nfs::sim::SimulationWorld::UserMode() == 1) {
        return nullptr;
    }
    unsigned char* const manager = Global<unsigned char*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
    if (manager != nullptr) {
        ++Global<int>(NFS_AT(bss_009922B4));
        return manager + 0x2c;
    }
    void* const block = ::nfs::memory::FastMemAlloc(
        ::nfs::memory::kFastMem, 0x258, nullptr);
    if (block == nullptr) {
        return nullptr;
    }
    unsigned char* const made = static_cast<unsigned char*>(
        ::nfs::Named<Construct7207c0Fn>(&::nfs::audio::Construct_7200c0)(block));
    if (made == nullptr) {
        return nullptr;
    }
    return made + 0x2c;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x007207c0, nfs::audio::Create_7207c0);
NFS_DIAGNOSTIC_CODE(0x007207c0, nfs::audio::Create_7207c0);
