#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/audio/speech/current_sound_ai.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/legacy/audiomem.h"
#include "game/memory/allocation/heap.h"
#include "game/memory/legacy/memory.h"
#include "game/string/string.h"
#include "core/original_data/shared/objects.h"

// UpdateBlend, zSpeech.obj.

namespace nfs::sweep28 {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
T& AtGlobal(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x00704AD0  92 bytes. Two of the four modes pick the blend from a distance
// against a threshold; mode zero forces it to one and the rest are left alone.
void NFS_THISCALL UpdateBlend_704ad0(void* self) {
    void* const world = AtGlobal<void*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
    if (world == nullptr) {
        return;
    }

    const int mode = At<int>(self, 0x04);
    if (mode == 2 || mode == 3) {
        using Fn = void NFS_THISCALL(void*, int);
        Fn* const pick = At<Fn**>(self, 0x00)[3];
        if (At<float>(world, 0x13c) > AtGlobal<float>(NFS_AT_INT(earlySharedFloatFifty))) {
            pick(self, 0);
            At<float>(self, 0x28) = 0.8f;
        } else {
            pick(self, 1);
            At<float>(self, 0x28) = 0.5f;
        }
    } else if (mode == 0) {
        At<float>(self, 0x28) = 1.0f;
    }
}

}  // namespace nfs::sweep28

NFS_BIND_CODE(0x00704ad0, nfs::sweep28::UpdateBlend_704ad0);
NFS_DIAGNOSTIC_CODE(0x00704ad0, nfs::sweep28::UpdateBlend_704ad0);
