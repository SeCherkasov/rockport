#include "game/audio/speech/current_sound_ai.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/legacy/audiomem.h"
#include "game/audio/legacy/soundai.h"
#include "game/memory/allocation/heap.h"
#include "game/memory/legacy/memory.h"
#include "game/string/string.h"
#include "core/original_data/shared/objects.h"

// NotifyIfBeyond, zSpeech.obj.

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
// 0x0070A6E0  116 bytes. Two thresholds off the world's settings object gate a
// message to whichever entry scores lowest; a third decides which of the two
// numbers the message carries.
void NFS_STDCALL NotifyIfBeyond_70a6e0(float first, float second) {
    void* const world = AtGlobal<void*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
    auto* const soundAI = static_cast<::nfs::audio::SoundAI*>(world);
    if (soundAI->field_148 <= 0) {
        return;
    }

    void* const settings = soundAI->field_184;
    if (!(first >= At<float>(settings, 0x84))) {
        return;
    }
    if (!(second >= At<float>(settings, 0x3c))) {
        return;
    }

    void* const pick = ::nfs::audio::SoundAI::FindClosestCop(world, 1, 1);
    if (pick == nullptr) {
        return;
    }

    void* const again = soundAI->field_184;
    const int what = soundAI->field_108 < At<float>(again, 0x70) ? 1 : 2;
    using TellFn = void NFS_THISCALL(void*, int);
    At<TellFn**>(pick, 0x00)[99](pick, what);
}

}  // namespace nfs::sweep28

NFS_BIND_CODE(0x0070a6e0, nfs::sweep28::NotifyIfBeyond_70a6e0);
NFS_DIAGNOSTIC_CODE(0x0070a6e0, nfs::sweep28::NotifyIfBeyond_70a6e0);
