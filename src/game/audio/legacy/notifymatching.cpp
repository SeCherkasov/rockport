#include "core/original_data/shared/shared_numeric_constants.h"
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

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
void* NFS_THISCALL GetRoadblock_704e00(void* self);
}  // namespace nfs::audio
namespace nfs::stl {
}  // namespace nfs::stl



// NotifyMatching, zSpeech.obj.

namespace nfs::stl {void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl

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

void* NFS_THISCALL Current_704e00(void* self) {
    return ::nfs::Named<void* NFS_THISCALL(void*)>(&::nfs::audio::GetRoadblock_704e00)(self);
}

void* FindPair_5d51f0(void* first, void* last, void* key) {
    using Fn = void*(void*, void*, void*);
    return ::nfs::CodeAt<Fn>(0x005d51f0u)(first, last, key);
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x00708050  299 bytes. The same walk, gated on three fields of the world and
// filtered by the class word the argument carries: whatever matches is asked
// whether it accepts, and told otherwise.
void NFS_STDCALL NotifyMatching_708050(void* source) {
    void* const world = AtGlobal<void*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
    if (At<int>(world, 0x138) != 2) {
        return;
    }
    const int state = At<int>(world, 0x1d4);
    if (state != 0 && state != 1) {
        return;
    }
    if (At<short>(world, 0x148) > 1) {
        return;
    }

    const int wanted = At<int>(source, 0x40);
    void** entry = At<void**>(world, 0x5c);
    void** const last = At<void**>(world, 0x60);
    for (; entry != last; entry += 2) {
        void* const item = entry[1];

        using HandleFn = void* NFS_THISCALL(void*);
        void* const handle = At<HandleFn**>(item, 0x00)[10](item);
        if (handle == nullptr) {
            continue;
        }

        const unsigned count = AtGlobal<unsigned>(NFS_AT_INT(bss_0092FEB0, __builtin_offsetof(::nfs::copy::Bss_0092FEB0, count_0C)));
        unsigned char* const base = AtGlobal<unsigned char*>(NFS_AT_INT(bss_0092FEB0, __builtin_offsetof(::nfs::copy::Bss_0092FEB0, field_04)));
        void* const record = FindPair_5d51f0(base, base + count * 8, handle);
        if (record == nullptr) {
            continue;
        }

        void* const owner = At<void*>(record, 0x04);
        if (owner == nullptr) {
            continue;
        }

        using ClassFn = int NFS_THISCALL(void*);
        if (At<ClassFn**>(owner, 0x00)[28](owner) != wanted) {
            continue;
        }

        void* const attrib =
            stl::SortedFindValue8(At<void*>(owner, 0x04),
                                  CodeAddress(0x004040e0));
        if (attrib == nullptr) {
            continue;
        }

        using ReachFn = float NFS_THISCALL(void*);
        const float reach = At<ReachFn**>(attrib, 0x00)[36](attrib);
        const float limit =
            AtGlobal<float>(NFS_AT_INT(sharedMilesPerHourPerMetrePerSecond)) * reach + AtGlobal<float>(NFS_AT_INT(earlySharedFloatFifty));
        if (!(At<float>(world, 0x108) > limit)) {
            continue;
        }

        bool handled = false;
        void* const current = Current_704e00(world);
        if (current != nullptr) {
            using AskFn = void* NFS_THISCALL(void*);
            void* const asked = At<AskFn**>(owner, 0x00)[13](owner);
            using AcceptFn = int NFS_THISCALL(void*, void*);
            handled = At<AcceptFn**>(current, 0x00)[22](current, asked) != 0;
        }
        if (!handled) {
            using TellFn = void NFS_THISCALL(void*);
            At<TellFn**>(item, 0x00)[80](item);
        }
    }
}

}  // namespace nfs::sweep28

NFS_BIND_CODE(0x00708050, nfs::sweep28::NotifyMatching_708050);
NFS_DIAGNOSTIC_CODE(0x00708050, nfs::sweep28::NotifyMatching_708050);
