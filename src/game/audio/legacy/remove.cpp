#include "game/audio/speech/speech_cache_owner.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep28 {
}  // namespace nfs::sweep28



namespace nfs::audio {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

using PushFn = void NFS_THISCALL(void* self, const void* value);

}  // namespace

// ---------------------------------------------------------------------------
// 0x007159D0, 297 bytes. thiscall, `ret 0x4`; called from 0x0071B940 and
// 0x0071CB10. With the pursuers at +0x58 non-empty and one found under
// `key` (0x004CC9E0, thiscall, `ret 0x4`): its id (slot +0x30) leaves the
// list at 0x009922C8 (0x0070C490); the first entry of the vector at +0xEC
// whose slot +0x28 matches the pursuer's is erased (0x0070B0B0 on +0xE8,
// the iterator answered into the argument's own slot); +0xFC is cleared
// on the same match, and +0xDC, +0xE0 and +0x100 when they hold the
// pursuer; the owner at +0x1FC runs its slot +0x20 with it; its id goes on
// the vector at +0x68 (0x00713670), and it is deleted through slot +0x00.
void NFS_THISCALL Remove_7159d0(void* self, unsigned key) {
    unsigned char* const base = static_cast<unsigned char*>(self);
    const unsigned first = At<unsigned>(base, 0x5c);
    if (first == 0u || (At<unsigned>(base, 0x60) - first) >> 3 == 0u) {
        return;
    }
    using FindFn = void* NFS_THISCALL(void* self, unsigned key);
    void* const pursuer = ::nfs::CodeAt<FindFn>(0x004cc9e0u)(base + 0x58, key);
    if (pursuer == nullptr) {
        return;
    }
    using IdFn = unsigned NFS_THISCALL(void* self);
    using RemoveFn = void NFS_THISCALL(void* self, unsigned id);
    ::nfs::CodeAt<RemoveFn>(0x0070c490u)(
        &::nfs::audio::SharedSpeechCache(),
        Slot<IdFn>(pursuer, 0x30)(pursuer));
    void** const begin = At<void**>(base, 0xec);
    if (begin != nullptr && At<void**>(base, 0xf0) != begin) {
        for (void** cursor = begin; cursor != At<void**>(base, 0xf0);
             ++cursor) {
            void* const entry = *cursor;
            if (entry == nullptr) {
                continue;
            }
            const unsigned kind = Slot<IdFn>(entry, 0x28)(entry);
            if (kind == Slot<IdFn>(pursuer, 0x28)(pursuer)) {
                using EraseFn = void** NFS_THISCALL(void* self,
                                                    void*** result,
                                                    void** where);
                void** after = nullptr;
                ::nfs::CodeAt<EraseFn>(0x0070b0b0u)(base + 0xe8, &after,
                                                    cursor);
                break;
            }
        }
    }
    void* const current = At<void*>(base, 0xfc);
    if (current != nullptr) {
        const unsigned kind = Slot<IdFn>(current, 0x28)(current);
        if (kind == Slot<IdFn>(pursuer, 0x28)(pursuer)) {
            At<void*>(base, 0xfc) = nullptr;
        }
    }
    if (At<void*>(base, 0xdc) == pursuer) {
        At<void*>(base, 0xdc) = nullptr;
    }
    if (At<void*>(base, 0xe0) == pursuer) {
        At<void*>(base, 0xe0) = nullptr;
    }
    if (At<void*>(base, 0x100) == pursuer) {
        At<void*>(base, 0x100) = nullptr;
    }
    void* const owner = At<void*>(base, 0x1fc);
    using TakeFn = void NFS_THISCALL(void* self, void* pursuer);
    Slot<TakeFn>(owner, 0x20)(owner, pursuer);
    const unsigned id = Slot<IdFn>(pursuer, 0x30)(pursuer);
    ::nfs::CodeAt<PushFn>(0x00713670u)(base + 0x68, &id);
    using DeleteFn = void NFS_THISCALL(void* self, unsigned flags);
    Slot<DeleteFn>(pursuer, 0x0)(pursuer, 1u);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x007159d0, nfs::audio::Remove_7159d0);
NFS_DIAGNOSTIC_CODE(0x007159d0, nfs::audio::Remove_7159d0);
