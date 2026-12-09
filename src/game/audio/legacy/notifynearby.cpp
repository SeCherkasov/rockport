#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/time/published_clock_ticks.h"
#include "game/audio/speech/current_sound_ai.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/legacy/rawmath.h"
#include "game/audio/legacy/audiomem.h"
#include "game/memory/allocation/heap.h"
#include "game/memory/legacy/memory.h"
#include "game/string/string.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// NotifyNearby, zSpeech.obj.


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

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using ::nfs::math::SquareRootRawFn;

// ---------------------------------------------------------------------------
// 0x00707F90  177 bytes. Once the object has been idle for less than the
// threshold, everything in the world's list that is closer than the radius is
// told so. The distance is the plain three-component one, and the original
// spells the square root out as a call rather than an fsqrt.
void NFS_THISCALL NotifyNearby_707f90(void* self) {
    const int elapsed = static_cast<int>(AtGlobal<unsigned>(NFS_AT_INT(publishedWorldClockTicks)) -
                                         At<unsigned>(self, 0x50));
    const float scaled =
        static_cast<float>(elapsed) * AtGlobal<float>(NFS_AT_INT(sharedQuarterMillisecond));
    if (!(scaled < AtGlobal<float>(NFS_AT_INT(earlySharedFloatFifteen)))) {
        return;
    }

    void* const world = AtGlobal<void*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
    void** entry = At<void**>(world, 0x5c);
    void** const last = At<void**>(world, 0x60);
    for (; entry != last; entry += 2) {
        void* const item = entry[1];

        float position[3];
        using PosFn = void NFS_THISCALL(void*, float*);
        At<PosFn**>(item, 0x00)[19](item, position);

        const float dx = At<float>(self, 0x6c) - position[0];
        const float dy = At<float>(self, 0x70) - position[1];
        const float dz = At<float>(self, 0x74) - position[2];
        const float distance =
            ::nfs::Named<SquareRootRawFn>(&::nfs::math::SquareRootRaw)(dz * dz + dx * dx + dy * dy);

        if (distance < AtGlobal<float>(NFS_AT_INT(earlySharedFloatFifty))) {
            using TellFn = void NFS_THISCALL(void*, int);
            At<TellFn**>(item, 0x00)[63](item, 2);
        }
    }
}

}  // namespace nfs::sweep28

NFS_BIND_CODE(0x00707f90, nfs::sweep28::NotifyNearby_707f90);
NFS_DIAGNOSTIC_CODE(0x00707f90, nfs::sweep28::NotifyNearby_707f90);
