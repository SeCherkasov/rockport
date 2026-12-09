#include "game/world/original_data/world_object_slots.h"
#include "game/memory/runtime_memory.h"
#include "game/world/collision/collision_world_publication.h"
#include "game/memory/scalar_deleting_storage.h"
#include "game/file/archives/chunk_registration.h"
#include "game/memory/pools/slotpool.h"
#include "game/world/streaming/track_streamer_region.h"
#include "game/world/roads/world_prop_restoration.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/world/roads/trackstreamer.h"
#include "game/file/archives/stream_pack_registry.h"
#include "game/world/legacy/skinlayer.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

#include "game/memory/legacy/memory.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::memory {
}  // namespace nfs::memory
namespace nfs::race {
}  // namespace nfs::race
namespace nfs::world {
}  // namespace nfs::world



namespace nfs::world {

alignas(16) constinit TrackStreamer TrackStreamer::current_{};

namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

using PlainFn = void NFS_THISCALL(void* self);

}  // namespace

// 0x0072BC50 (TrackStreamer::TrackStreamer in the reference map). Thiscall
// (self), plain `ret`, answering self. Clears the streamer's state, lets
// 0x00727C40 clear the current zones, and hands it the 0xAF0-byte block at
// 0x009A2DE0, whose first 0x15E bytes it clears (`rep stos` of 0x57 words and
// one halfword). The two words at +0x848 and +0x84C are cleared first and
// set at the end, as in the original.

void* NFS_THISCALL TrackStreamer_72bc50(void* self) {
    auto* const trackStreamer = static_cast<::nfs::world::TrackStreamer*>(self);
    ::nfs::StoreWord<unsigned>(self, 0x84cu, 0u);
    trackStreamer->field_848 = 0;
    trackStreamer->field_0 = nullptr;
    trackStreamer->field_4 = 0;
    trackStreamer->field_8 = nullptr;
    trackStreamer->field_c = nullptr;
    trackStreamer->field_1c = 0u;
    trackStreamer->field_20 = 0u;
    trackStreamer->field_24 = 0u;
    trackStreamer->field_28 = 0u;
    trackStreamer->field_2c = 0u;
    ::nfs::ZeroWordsBlock(static_cast<unsigned char*>(self) + offsetof(TrackStreamer, field_30), 0x20u);
    trackStreamer->field_b0 = 0u;
    trackStreamer->field_b1 = 0u;
    trackStreamer->field_b4 = nullptr;
    trackStreamer->field_b8 = nullptr;
    trackStreamer->field_bc = 0u;
    trackStreamer->field_14 = 0;
    trackStreamer->field_18 = nullptr;
    trackStreamer->field_2c0 = 0u;
    trackStreamer->field_6c4 = 0u;
    trackStreamer->field_2b0 = 0u;
    trackStreamer->field_2b1 = 0u;
    trackStreamer->field_2b4 = 0u;
    trackStreamer->field_2b8 = 0u;
    trackStreamer->field_2bc = 0u;
    ::nfs::world::ClearTrackCurrentZones(trackStreamer);
    trackStreamer->field_dc = 0u;
    trackStreamer->field_dd = 0u;
    trackStreamer->field_140 = 0u;
    trackStreamer->field_141 = 0u;
    trackStreamer->field_838 = 0u;
    trackStreamer->field_83c = 0u;
    trackStreamer->field_840 = 0u;
    trackStreamer->field_844 = nullptr;
    trackStreamer->field_848 = 0xaf0;
    void* const block = reinterpret_cast<void*>(NFS_AT(bss_009A2DD8, 0x8));
    trackStreamer->field_84c = block;
    ::nfs::FillBlock(block, 0u, 0x15eu);
    trackStreamer->field_850 = 0u;
    trackStreamer->field_854 = 0u;
    trackStreamer->field_858 = 0u;
    trackStreamer->field_85c = 0u;
    trackStreamer->field_860 = 0u;
    trackStreamer->field_864 = 0u;
    trackStreamer->field_868 = 0u;
    return self;
}
// 74D320: no arguments; retain the final callee's raw return through the owner.
__attribute__((naked)) void World_RestoreProps_74d320() {
    asm volatile("jmp %P[restore]"
                 : : [restore] "i"(&WorldPropRestoration::RestoreAll) : "memory");
}
// 0x00789550. Thiscall (self), bare `ret`: the destructor behind the
// deleting one at 0x007897A0. The 0xA8C cells of the array at 0x009B38A0
// each hold a 0x18-byte record from gFastMem (0x00925B30); every one is
// wiped (its first five words) and returned there with its size, and the
// cell cleared through the array as read afresh. The array itself goes back
// through 0x00652B10. Then the object at +0x08 is torn down (0x007853B0) and
// freed, and every node of the tree at +0x18 gives back the block at its
// +0x10 before the tree is torn down (0x007853F0) and freed. The tree walk
// is the in-order step of MSVC's map: left +0x00, parent +0x04, right +0x08,
// head flag at +0x15.
namespace {

unsigned char* TreeStep(unsigned char* node) {
    if (node[0x15] != 0) {
        return node;
    }
    unsigned char* right = At<unsigned char*>(node, 0x8);
    if (right[0x15] == 0) {
        while (At<unsigned char*>(right, 0x0)[0x15] == 0) {
            right = At<unsigned char*>(right, 0x0);
        }
        return right;
    }
    unsigned char* parent = At<unsigned char*>(node, 0x4);
    while (parent[0x15] == 0 && node == At<unsigned char*>(parent, 0x8)) {
        node = parent;
        parent = At<unsigned char*>(parent, 0x4);
    }
    return parent;
}

}  // namespace

void NFS_THISCALL Destroy_789550(void* self) {
    for (unsigned offset = 0; offset < 0x2a30u; offset += 4) {
        unsigned* const record =
            At<unsigned*>(::nfs::world::CollisionWorld().instancePackTable, offset);
        if (record == nullptr) {
            continue;
        }
        record[0] = 0;
        record[2] = 0;
        record[4] = 0;
        record[1] = 0;
        record[3] = 0;
        ::nfs::memory::FastMemFree(
            ::nfs::memory::kFastMem, record, 0x18, nullptr);
        At<unsigned*>(::nfs::world::CollisionWorld().instancePackTable, offset) = nullptr;
    }
    if (::nfs::world::CollisionWorld().instancePackTable != nullptr) {
        ::nfs::memory::runtime::Release(::nfs::world::CollisionWorld().instancePackTable);
        ::nfs::world::CollisionWorld().instancePackTable = nullptr;
    }
    void* const owned = At<void*>(self, 0x8);
    if (owned != nullptr) {
        CodeAt<PlainFn>(0x007853b0u)(owned);
        ::nfs::memory::runtime::Release(owned);
    }
    At<void*>(self, 0x8) = nullptr;
    unsigned char* node =
        At<unsigned char*>(At<unsigned char*>(At<void*>(self, 0x18), 0x4),
                           0x0);
    while (node != At<unsigned char*>(At<void*>(self, 0x18), 0x4)) {
        ::nfs::memory::runtime::Release(At<void*>(node, 0x10));
        node = TreeStep(node);
    }
    void* const tree = At<void*>(self, 0x18);
    if (tree != nullptr) {
        CodeAt<PlainFn>(0x007853f0u)(tree);
        ::nfs::memory::runtime::Release(tree);
    }
    At<void*>(self, 0x18) = nullptr;
}
// 0x007445C0 and 0x007446B0: two walks over the markers of the object's
// models. Both are thiscall and do nothing without a model set at +0x88.
// The models are every fifth word of the table at +0xB84 from the index at
// +0x1628, 0x17C words in all, with the low two bits cleared; each one's
// markers come in turn from 0x00501680 (eModel::GetPostionMarker in the
// reference map), given the previous marker. A match appends a node from
// the pool at 0x009B0950 to the list at `head`: the list's +0x04 is its
// tail, a node's first word the link, and the new node's link is the head.
// A failed allocation appends null, which the original then writes through.
using MarkerPoolFn = void*(void* pool);
namespace {

void* MarkerModel(void* self, int slot) {
    const unsigned base = At<unsigned>(self, 0x1628);
    const unsigned slot_offset = base + static_cast<unsigned>(slot);
    return reinterpret_cast<void*>(
        At<unsigned>(self, 0xb84u + slot_offset * 4u) & ~3u);
}

void AppendMarkerNode(void* head, void* node) {
    void* const tail = At<void*>(head, 0x4);
    At<void*>(head, 0x4) = node;
    At<void*>(tail, 0x0) = node;
    At<void*>(node, 0x0) = head;
}

}  // namespace

// 0x007445C0. `ret 0xC` (head, ids, count): keeps the markers whose first
// word is one of the `count` words at `ids`, once per id that matches, each
// node carrying the marker's +0x40..+0x48 at +0x04..+0x0C and the marker at
// +0x10. Answers the number appended, zero with no model.
int NFS_THISCALL CollectMarkers_7445c0(void* self, void* head,
                                       const unsigned* ids, int count) {
    if (At<void*>(self, 0x88) == nullptr) {
        return 0;
    }
    int appended = 0;
    for (int slot = 0; slot < 0x17c; slot += 5) {
        void* const model = MarkerModel(self, slot);
        if (model == nullptr) {
            continue;
        }
        for (void* marker = ::nfs::file::ChunkModelReference::NextRecord(model, nullptr);
             marker != nullptr;
             marker = ::nfs::file::ChunkModelReference::NextRecord(model, marker)) {
            for (int i = 0; i < count; ++i) {
                if (At<unsigned>(marker, 0x0) != ids[i]) {
                    continue;
                }
                ++appended;
                void* const node = reinterpret_cast<::nfs::memory::SlotPool*>(
                    NFS_OBJ(carEffectPositionPoolStorage, .pool))->Allocate();
                if (node != nullptr) {
                    At<void*>(node, 0x10) = marker;
                    At<unsigned>(node, 0x4) = At<unsigned>(marker, 0x40);
                    At<unsigned>(node, 0x8) = At<unsigned>(marker, 0x44);
                    At<unsigned>(node, 0xc) = At<unsigned>(marker, 0x48);
                }
                AppendMarkerNode(head, node);
            }
        }
    }
    return appended;
}

namespace {

void* InitializeSharedTrackStreamer() {
    return TrackStreamer_72bc50(Opaque(static_cast<void*>(&::nfs::world::TrackStreamer::Current())));
}

}  // namespace

}  // namespace nfs::world

NFS_BIND_CODE(0x0072bc50, nfs::world::TrackStreamer_72bc50);
NFS_DIAGNOSTIC_CODE(0x0072bc50, nfs::world::TrackStreamer_72bc50);
NFS_BIND_CODE(0x0074d320, nfs::world::World_RestoreProps_74d320);
NFS_DIAGNOSTIC_CODE(0x0074d320, nfs::world::World_RestoreProps_74d320);
NFS_BIND_CODE(0x00789550, nfs::world::Destroy_789550);
NFS_DIAGNOSTIC_CODE(0x00789550, nfs::world::Destroy_789550);
NFS_BIND_CODE(0x007445c0, nfs::world::CollectMarkers_7445c0);
NFS_DIAGNOSTIC_CODE(0x007445c0, nfs::world::CollectMarkers_7445c0);

NFS_BIND_CODE(0x00889dd0, nfs::world::InitializeSharedTrackStreamer);
NFS_DIAGNOSTIC_CODE(0x00889dd0, nfs::world::InitializeSharedTrackStreamer);

NFS_BIND_CODE(0x007897a0,
    nfs::memory::DeleteOwnedStorage<0x007897a0, &nfs::world::Destroy_789550>);
NFS_DIAGNOSTIC_CODE(0x007897a0,
    nfs::memory::DeleteOwnedStorage<0x007897a0, &nfs::world::Destroy_789550>);
