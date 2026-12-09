#include "game/audio/state/proximity_sound_state_manager.h"
#include "game/audio/state/engine_sound_registries.h"
#include "game/audio/legacy/cstatemgr_base.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
unsigned ReadWord(unsigned address) {
    return *reinterpret_cast<const volatile unsigned*>(address);
}
void* ReadPointer(void* object, unsigned offset) {
    return *reinterpret_cast<void* const volatile*>(
        static_cast<unsigned char*>(object) + offset);
}
template<class Function>
Function* Method(void* object, unsigned offset) {
    void* const table = ReadPointer(object, 0);
    return *reinterpret_cast<Function* const volatile*>(
        static_cast<unsigned char*>(table) + offset);
}
unsigned SourceArray() { return reinterpret_cast<unsigned>(static_cast<volatile array::Array&>(ProximitySoundSources()).data); }
unsigned SourceCount() { return static_cast<unsigned>(static_cast<volatile array::Array&>(ProximitySoundSources()).count); }
}

void ProximitySoundStateManager::UpdateSourceProximityIncoming(
    ProximitySoundStateManager* self, const volatile unsigned* actualStep) {
    if (__builtin_bit_cast(int, ReadWord(NFS_AT_INT(data_008EF998))) < 1)
        return;

    // The initial native end calculation reads count before the array base.
    const unsigned initialCount = SourceCount();
    unsigned cursor = SourceArray();
    unsigned end = cursor + initialCount * 4u;
    while (cursor != end) {
        void* const source = reinterpret_cast<void*>(ReadWord(cursor));
        using Position = void* NFS_THISCALL(void*);
        using Closest = void*(void*);
        using Near = unsigned char(void*, void*, float);
        void* const firstPosition = Method<Position>(source, 0)(source);
        void* const car = CodeAt<Closest>(0x004ba5c0u)(firstPosition);
        void* const secondPosition = Method<Position>(source, 0)(source);
        const unsigned char near = CodeAt<Near>(0x004b0950u)(car, secondPosition, 70.0f);

        void* state = static_cast<volatile ProximitySoundStateManager*>(self)->field_10;
        while (state != nullptr && ReadPointer(state, 0x1c) != source)
            state = ReadPointer(state, 4);
        if (state != nullptr) {
            if (near == 0) {
                using Leave = void NFS_THISCALL(void*);
                Method<Leave>(state, 0x1c)(state);
            }
        } else if (near != 0) {
            using Find = void* NFS_THISCALL(void*, void*);
            void* const available = Method<Find>(self, 0x0c)(self, source);
            if (available != nullptr) {
                using Enter = void NFS_THISCALL(void*, void*);
                Method<Enter>(available, 0x0c)(available, source);
            }
        }

        // Every source callback may replace the array and its count.
        const unsigned freshArray = SourceArray();
        const unsigned freshCount = SourceCount();
        cursor += 4u;
        end = freshArray + freshCount * 4u;
    }
    // Native reads its original S4 only after all source callbacks finish.
    CSTATEMGR_Base::UpdateParams(reinterpret_cast<CSTATEMGR_Base*>(self), *actualStep);
}

void ProximitySoundStateManager::UpdateSourceProximity(
    ProximitySoundStateManager* self, unsigned rawStep) {
    const volatile unsigned actualStep = rawStep;
    UpdateSourceProximityIncoming(self, &actualStep);
}

void NFS_THISCALL ProximitySoundStateManager::UpdateSourceProximityEntry(
    ProximitySoundStateManager*, unsigned) {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%ebp,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register %%ebp\n\t"
        "lea 8(%%ebp),%%eax\n\tand $-16,%%esp\n\tsub $8,%%esp\n\t"
        "push %%eax\n\tpush %%ecx\n\tcall %P[body]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore %%ebp\n\t"
        ".cfi_def_cfa %%esp,4\n\tret $4"
        : : [body] "i"(&ProximitySoundStateManager::UpdateSourceProximityIncoming) : "memory");
}
} // namespace nfs::audio

NFS_BIND_CODE(0x004e61d0, nfs::audio::ProximitySoundStateManager::UpdateSourceProximityEntry);
NFS_DIAGNOSTIC_CODE(0x004e61d0, nfs::audio::ProximitySoundStateManager::UpdateSourceProximityEntry);
