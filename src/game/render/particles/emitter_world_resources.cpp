#include "game/render/geometry/render_pools.h"
#include "game/containers/pair_sequence.h"
#include "game/containers/sorted_pair_lookup.h"
#include "game/render/particles/emittersystem.h"
#include "game/render/particles/emittergroup.h"
#include "game/render/particles/emitterlibraryheader.h"
#include "game/render/particles/emitterworldprefix.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::stl {
unsigned NFS_THISCALL RingPositionOf(const void* self, const void* node);
}

namespace nfs::render {
namespace {
template<class T> T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
unsigned char* AlignedPayload(const void* chunk) {
    return reinterpret_cast<unsigned char*>(
        (reinterpret_cast<unsigned>(chunk) + 0x17u) & 0xfffffff0u);
}
unsigned char* RingHead(unsigned address) {
    return ::nfs::OpaqueAt<unsigned char>(address);
}
void* Object(unsigned address) {
    return ::nfs::OpaqueAt<unsigned char>(address);
}
using RingPositionFn = unsigned NFS_THISCALL(const void*, const void*);
using PoolFreeFn = void(void*, void*);
}

// Chunk records keep their binary layout: a 0x50-byte library prefix followed
// by WORD-counted 0x30-byte trigger cells. Callbacks can change the container,
// so each outer iteration reads its count again.
int EmitterSystem::LoadWorldEffectsChunk(void* chunk) {


    const unsigned tag = At<unsigned>(chunk, 0);
    if (tag == 0x0003bb00u) {
        return 1;
    }
    if (tag != 0x0003bc00u) {
        return 0;
    }

    unsigned char* const container = AlignedPayload(chunk);
    auto* const library = reinterpret_cast<EmitterLibraryHeader*>(container);
    library->PrepareRecords();

    for (int index = 0; index < At<int>(container, 8); ++index) {
        unsigned char* record = container + 0x10;
        for (int step = 0; step < index; ++step) {
            record += static_cast<unsigned>(At<unsigned short>(record, 0xa)) * 48u +
                      0x50u;
        }

        const unsigned entries = At<unsigned short>(record, 0xa);

        unsigned char* const cells =
            static_cast<unsigned char*>(library->TriggerCells(index));

        unsigned pair[2];
        pair[0] = reinterpret_cast<::nfs::render::WorldEffectItemPrefix*>(record)->key;
        pair[1] = reinterpret_cast<unsigned>(record);

        void* slot = nullptr;
        auto& system = Current();
        ::nfs::containers::SortedPairLookup::UpperBoundTo(
            &slot, system.field_39c, system.field_3a0, pair);
        auto* const storage = reinterpret_cast<::nfs::containers::PairSequenceState*>(
            reinterpret_cast<unsigned char*>(&system) + offsetof(EmitterSystem, field_398));
        ::nfs::containers::PairSequence::InsertPooled(storage, slot, 1u, pair);

        const unsigned short kind = At<unsigned short>(record, 8);
        if (kind == 0) {
            continue;
        }

        if (entries == 0) {
            if (kind != 0xa28) {
                continue;
            }
            unsigned char* const made = reinterpret_cast<unsigned char*>(Current().CreateGroupFromKey(
                reinterpret_cast<const unsigned*>(record), 0x08020000u));
            if (made == nullptr) {
                continue;
            }
            auto& group = *reinterpret_cast<EmitterGroup*>(made);
            group.field_60 = reinterpret_cast<unsigned>(record);
            group.field_6c = CodeAddress(0x004fdfd0u);
            reinterpret_cast<::nfs::render::WorldEffectItemPrefix*>(record)->group = made;
            group.SetTransform(record + 0x10);
            group.field_18 |= 1u;
            continue;
        }

        unsigned char* cell = cells;
        for (unsigned left = entries; left != 0; --left) {
            reinterpret_cast<::nfs::render::WorldEffectResetPrefix*>(cell)->field_26 = 1;
            At<unsigned char*>(cell, 8) = record;

            unsigned char* const tail = static_cast<unsigned char*>(system.field_384);
            reinterpret_cast<::nfs::stl::ListLinkPrefix*>(tail)->next = cell;
            system.field_384 = cell;
            reinterpret_cast<::nfs::stl::ListLinkPrefix*>(cell)->previous = tail;
            reinterpret_cast<::nfs::stl::ListLinkPrefix*>(cell)->next = reinterpret_cast<unsigned char*>(&system.field_380);

            system.field_388 = static_cast<int>(
                static_cast<unsigned>(system.field_388) + 1u);
            cell += 0x30;
        }
    }

    return 1;
}

int EmitterSystem::UnloadWorldEffectsChunk(void* chunk) {
    const unsigned kind = At<unsigned>(chunk, 0x0);
    unsigned char* const body = reinterpret_cast<unsigned char*>(
        (reinterpret_cast<unsigned>(chunk) + 0x17u) & 0xfffffff0u);

    if (kind == 0x0003bb00u) {
        unsigned char* entry = body + 0x10;
        int left = At<int>(body, 0xc);
        while (left != 0) {
            // CodeAt, not OriginalAt: 0x0045D3A0 is ours -- it stands in
            // src/game/stl/legacy/rings.cpp as nfs::stl::RingPositionOf -- and
            // OriginalAt there would land on our own jump.
            if (::nfs::Named<RingPositionFn>(&::nfs::stl::RingPositionOf)(
                    Object(reinterpret_cast<::nfs::Address>(&Current().field_378)), entry) != 0) {
                --Current().field_390;
                unsigned char* const next = At<unsigned char*>(entry, 0x0);
                unsigned char* const previous = At<unsigned char*>(entry, 0x4);
                ::nfs::StoreWord<void*>(previous, 0x0, next);
                ::nfs::StoreWord<void*>(next, 0x4, previous);
            }
            entry += 0x80;
            --left;
        }
        return 1;
    }

    if (kind != 0x0003bc00u) {
        return 0;
    }

    for (int index = 0; index < At<int>(body, 0x8); ++index) {
        unsigned char* entry = body + 0x10;
        for (int walked = 0; walked < index;) {
            const unsigned stride =
                static_cast<unsigned>(At<unsigned short>(entry, 0xa)) * 0x30u +
                0x50u;
            ++walked;
            entry += stride;
        }

        void* const held = At<void*>(entry, 0xc);
        if (held != nullptr) {
            static_cast<EmitterGroup*>(held)->ReleaseResources();
            ::nfs::CodeAt<PoolFreeFn>(0x00463ca0u)(Global<void*>(::nfs::render::kEmitterGroupPool.Address()),
                                                   held);
        }

        unsigned char* const head = RingHead(reinterpret_cast<::nfs::Address>(&Current().field_380));
        unsigned char* node = static_cast<unsigned char*>(Current().field_380);
        while (node != head) {
            unsigned char* const next = At<unsigned char*>(node, 0x0);
            if (At<void*>(node, 0x8) == entry) {
                unsigned char* const previous = At<unsigned char*>(node, 0x4);
                ::nfs::StoreWord<void*>(previous, 0x0, next);
                ::nfs::StoreWord<void*>(next, 0x4, previous);
                --Current().field_388;
            }
            node = next;
        }

        Current().DetachLibrary(entry);
    }
    return 1;
}

}  // namespace nfs::render

namespace nfs::file {
int EmitterSystem_Loader(void* chunk) {
    return render::EmitterSystem::LoadWorldEffectsChunk(chunk);
}
int EmitterSystem_Unloader(void* chunk) {
    return render::EmitterSystem::UnloadWorldEffectsChunk(chunk);
}
}

NFS_BIND_CODE(0x0050cc60, nfs::file::EmitterSystem_Loader);
NFS_DIAGNOSTIC_CODE(0x0050cc60, nfs::file::EmitterSystem_Loader);
NFS_BIND_CODE(0x005099c0, nfs::file::EmitterSystem_Unloader);
NFS_DIAGNOSTIC_CODE(0x005099c0, nfs::file::EmitterSystem_Unloader);
