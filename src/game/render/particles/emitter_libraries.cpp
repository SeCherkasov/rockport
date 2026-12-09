#include "game/containers/pair_sequence.h"
#include "game/containers/sorted_pair_lookup.h"
#include "game/render/particles/emittersystem.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::render {
namespace {
template<class T> T& At(void* base, unsigned offset) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<Aliased*>(static_cast<unsigned char*>(base) + offset);
}

}

void EmitterSystem::DetachLibrary(void* library) {
    EmitterSystem* const obj = this;
    const unsigned name = At<unsigned>(library, 0x0u);
    unsigned char* const last = obj->field_3a0;
    struct {
        unsigned name;
        void* library;
    } key = {name, library};
    void* found = nullptr;
    ::nfs::containers::SortedPairLookup::LowerBoundTo(
        &found, obj->field_39c, last, &key);
    unsigned char* pair = static_cast<unsigned char*>(found);
    if (pair == last) {
        return;
    }
    while (At<unsigned>(pair, 0x0u) == name) {
        if (At<void*>(pair, 0x4u) == library) {
            void* after = nullptr;
            ::nfs::containers::PairSequence::EraseAt(
                reinterpret_cast<::nfs::containers::PairSequenceState*>(
                    reinterpret_cast<unsigned char*>(this) + 0x398),
                &after, pair);
            return;
        }
        pair += 8;
        if (pair == last) {
            return;
        }
    }
}

void EmitterSystem::AttachLibrary(void* library) {
    unsigned pair[2];
    pair[0] = At<unsigned>(library, 0x0);
    pair[1] = reinterpret_cast<unsigned>(library);
    void* where;
    unsigned char* const last = field_3a0;
    unsigned char* const first = field_39c;
    ::nfs::containers::SortedPairLookup::UpperBoundTo(
        &where, first, last, &pair[0]);
    ::nfs::containers::PairSequence::InsertPooled(reinterpret_cast<::nfs::containers::PairSequenceState*>(reinterpret_cast<unsigned char*>(this) + 0x398), where, 1u, pair);
}

void NFS_THISCALL RemoveLibrary_5095a0(void* self, void* library) {
    static_cast<EmitterSystem*>(self)->DetachLibrary(library);
}
void NFS_THISCALL AddLibrary_50be80(void* self, void* library) {
    static_cast<EmitterSystem*>(self)->AttachLibrary(library);
}
}

NFS_BIND_CODE(0x005095a0, nfs::render::RemoveLibrary_5095a0);
NFS_DIAGNOSTIC_CODE(0x005095a0, nfs::render::RemoveLibrary_5095a0);
NFS_BIND_CODE(0x0050be80, nfs::render::AddLibrary_50be80);
NFS_DIAGNOSTIC_CODE(0x0050be80, nfs::render::AddLibrary_50be80);
