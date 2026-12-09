#include "game/world/original_data/scenery_effect_slots.h"
#include "game/render/geometry/render_pools.h"
#include "game/world/legacy/visiblesectionmanager.h"

#include "core/hook.h"
#include "core/opaque.h"
#include "game/containers/linked_list.h"
#include "game/containers/ordered_tree_construction.h"
#include "game/runtime/exit_registry.h"
#include "game/stl/legacy/nodetraits.h"
#include "game/memory/pools/slotpool.h"
#include "game/world/scenery/visible_section_user_info.h"
#include "game/render/models/scene_model.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::world {
void BuildSceneryOverrideHashTable();

namespace {
// 0x007311F0: tagged archive payloads publish borrowed section/map tables.
template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// `lea r,[cursor+0x17]; and r,0xfffffff0`.
unsigned char* AlignedPayload(const unsigned char* cursor) {
    const unsigned value =
        (reinterpret_cast<unsigned>(cursor) + 0x17u) & 0xfffffff0u;
    return reinterpret_cast<unsigned char*>(value);
}

// 0x00723BF0 -- reached by a bare `call`: cdecl, no arguments. It rebuilds the
// index over the table 0x009A3A64/0x009A3A68 this body has just published.
using ResetFn = void();

// 0x0072E480 -- ours, nfs::stl::Find<nfs::stl::Node18>. thiscall, `ret 0x8`:
// the found node goes into the first argument, the key is read through the
// second. Its answer is compared against the sentinel at 0x009AA4C8, which is
// the map's own head pointer.
using MapFindFn = void NFS_THISCALL(void* map, void** found,
                                    const unsigned* key);

// 0x00730F40 -- ours, nfs::stl::MapIndex<nfs::stl::Node18>. thiscall,
// `ret 0x4`: operator[], answering the address of the mapped word.
using MapIndexFn = unsigned* NFS_THISCALL(void* map, const unsigned* key);

// 0x00728850 -- thiscall, `ret 0x4`. The object in ecx is the six-byte table
// record; the argument is this header. Its answer in eax is not read here.
using BindFn = unsigned NFS_THISCALL(void* record, void* header);

// Two hooks the game keeps in .data and calls only when they are set. The
// caller cleans up (`add esp,0xC` and `add esp,0x4`), so both are cdecl. They
// are the load-side counterparts of 0x009A3A3C and 0x009A3A44, which
// chunkrelease.cpp calls on the way out.
using ElementHookFn = void(void* header, int group, void* element);
using BlockHookFn = void(void* header);

containers::RingLinks* SceneryChunkHeaderRing() {
    return OpaqueAt<containers::RingLinks>(NFS_AT(bss_009AA478));
}

__attribute__((force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
containers::RingLinks* NFS_THISCALL ReleaseSceneryChunkHeaders(void* storage) {
    return static_cast<containers::RingLinks*>(storage)->ClearRuntimeNodes();
}

void ReleaseSceneryChunkHeaderRing() {
    ReleaseSceneryChunkHeaders(SceneryChunkHeaderRing());
}

int InitializeSceneryChunkHeaderRing() {
    containers::RingLinks::InitializeSentinel(SceneryChunkHeaderRing());
    return runtime::ExitRegistry::RegisterAtExit(&ReleaseSceneryChunkHeaderRing);
}

containers::OrderedTreeStorage* SceneryRecordMapStorage() {
    return OpaqueAt<containers::OrderedTreeStorage>(NFS_AT(bss_009AA4C4));
}

__attribute__((force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
containers::OrderedTreeStorage* NFS_THISCALL ConstructSceneryRecordMap(
    containers::OrderedTreeStorage* tree) {
    tree->ConstructEmpty({&containers::AllocateSentinel_72b5c0, 0x15});
    return tree;
}

__attribute__((force_align_arg_pointer, no_icf, optimize("no-optimize-sibling-calls")))
void ReleaseSceneryRecordMap() {
    stl::Tidy<stl::Node18>(
        reinterpret_cast<stl::TreeOf<stl::Node18>*>(SceneryRecordMapStorage()));
}

int InitializeSceneryRecordMap() {
    ConstructSceneryRecordMap(SceneryRecordMapStorage());
    return runtime::ExitRegistry::RegisterAtExit(&ReleaseSceneryRecordMap);
}

// Two keys the element loop refuses before it looks anything up. Neither is
// derived from anything else here; both are immediates in the original.
constexpr unsigned kSkipKeyFirst = 0xbe43edbbu;
constexpr unsigned kSkipKeySecond = 0x90f70174u;

// Four element slots per group: the keys at +0x18..+0x24 and the objects they
// resolve to at +0x28..+0x34, which is the pair chunkrelease.cpp releases.
constexpr int kSlotsPerGroup = 4;
constexpr unsigned kKeySlot = 0x18u;
constexpr unsigned kObjectSlot = 0x28u;
constexpr unsigned kGroupStride = 0x48u;

// Case 0x80034100: one sub-chunk of the container, applied to the header.
void ApplySubChunk(unsigned char* header, const unsigned char* cursor) {
    const unsigned id = At<unsigned>(cursor, 0);
    unsigned char* const payload =
        const_cast<unsigned char*>(cursor) + 8;

    if (id == 0x00034102u) {
        At<unsigned char*>(header, 0x18) = payload;
        At<int>(header, 0x1c) = static_cast<int>(At<unsigned>(cursor, 4) / 0x48u);

        // Each group names a record by the key at +0x40; the map turns that
        // into the word stored at +0x44. A group whose key is zero is left
        // alone, and a key the map does not hold answers zero -- the original
        // compares the found node against the map's sentinel before reading
        // the mapped word at +0x10 of it.
        int group = 0;
        unsigned offset = 0u;
        while (group < At<int>(header, 0x1c)) {
            unsigned char* const base =
                At<unsigned char*>(header, 0x18) + offset;
            const unsigned key = At<unsigned>(base, 0x40);
            if (key != 0u) {
                const unsigned wanted = key;
                void* found = nullptr;
                ::nfs::CodeAt<MapFindFn>(0x0072e480u)(
                    SceneryRecordMapStorage(), &found, &wanted);
                At<unsigned>(base, 0x44) =
                    found == SceneryRecordMapStorage()->head
                        ? 0u
                        : At<unsigned>(found, 0x10);
            }
            ++group;
            offset += kGroupStride;
        }
        return;
    }

    if (id == 0x00034103u) {
        unsigned char* const aligned = AlignedPayload(cursor);
        At<unsigned char*>(header, 0x20) = aligned;
        // The count is the distance from the aligned base to the end of the
        // payload, in units of sixty-four. The original spells the subtraction
        // the other way round -- `size - aligned`, then `+ cursor + 8` -- and
        // the two are the same value.
        At<unsigned>(header, 0x24) =
            (At<unsigned>(cursor, 4) - reinterpret_cast<unsigned>(aligned) +
             reinterpret_cast<unsigned>(payload)) >>
            6;
        return;
    }

    if (id == 0x00034105u) {
        At<unsigned char*>(header, 0x28) = payload;
        At<unsigned>(header, 0x2c) = At<unsigned>(cursor, 4) / 0x24u;
        return;
    }

    if (id == 0x00034106u) {
        // Pairs of sixteen-bit words. The first indexes the six-byte table
        // 0x009A3A64 published by case 0x00034108; the record is handed to
        // 0x00728850 only when its own two shorts match the second word of
        // the pair and this header's key.
        const int count = static_cast<int>(At<unsigned>(cursor, 4) >> 2);
        for (int index = 0; index < count; ++index) {
            const unsigned short slot =
                At<unsigned short>(payload, static_cast<unsigned>(index) * 4u);
            const unsigned short wanted = At<unsigned short>(
                payload, static_cast<unsigned>(index) * 4u + 2u);
            unsigned char* const record =
                reinterpret_cast<unsigned char*>(NFS_OBJ(sceneryRecordTable)) + slot * 6u;
            if (At<short>(record, 2) != static_cast<int>(wanted)) {
                continue;
            }
            if (At<short>(record, 0) != At<int>(header, 0x0c)) {
                continue;
            }
            ::nfs::CodeAt<BindFn>(0x00728850u)(record, header);
        }
        return;
    }

    if (id == 0x00034107u) {
        At<unsigned char*>(header, 0x30) = payload;
        At<unsigned>(header, 0x34) = At<unsigned>(cursor, 4) >> 7;
    }
}

// Native states 0/1 both free only the held raw pool allocation.
// The key is borrowed: 7314C2/731606 read it after Allocate returns.
struct ElementInitialization {
    void* element;
    const unsigned* keyCell;
    bool captureHook;
    ElementHookFn* hook = nullptr;
    volatile bool completed = false;

    static void Build(void* payload) {
        auto& operation = *static_cast<ElementInitialization*>(payload);
        if (operation.element != nullptr) {
            const unsigned key = *operation.keyCell;
            At<unsigned>(operation.element, 0x08) = 0u;
            At<unsigned>(operation.element, 0x0c) = 0u;
            reinterpret_cast<::nfs::render::SceneModel*>(operation.element)->Initialize(key);
        }
        if (operation.captureHook) {
            operation.hook = reinterpret_cast<ElementHookFn*>(
                Global<void*>(NFS_AT(bss_009A3A38)));
        }
        operation.completed = true;
    }

    static void Release(void* payload) {
        auto& operation = *static_cast<ElementInitialization*>(payload);
        if (!operation.completed) {
            // Accepted 405F30 policy: fresh pool, no model destructor.
            reinterpret_cast<::nfs::memory::SlotPool*>(Global<void*>(::nfs::render::kModelPool.Address()))
                ->objects.ReleaseObject(operation.element);
        }
    }
};

ElementHookFn* InitializeElement(void* element, const unsigned* keyCell,
                               bool captureHook) {
    ElementInitialization operation{element, keyCell, captureHook};
    ::nfs::platform::RunWithRuntimeCleanup(
        ElementInitialization::Build, ElementInitialization::Release, &operation);
    return operation.hook;
}

// Case 0x80034100: the element of one slot of one group, either an object an
// earlier slot of the same group already made or a fresh one.
void* ResolveElement(unsigned char* header, unsigned char* group, int slot,
                     int index) {
    const unsigned key = At<unsigned>(group, kKeySlot +
                                                 static_cast<unsigned>(slot) *
                                                     4u);

    // The earlier slots of this group are scanned for an object already
    // standing for the same key, and the object carries that key at +0x08 --
    // which is where 0x00506AF0 puts it.
    for (int earlier = 0; earlier < slot; ++earlier) {
        void* const made = At<void*>(
            group, kObjectSlot + static_cast<unsigned>(earlier) * 4u);
        if (made != nullptr && At<unsigned>(made, 0x08) == key) {
            return made;
        }
    }

    void* element =
        reinterpret_cast<::nfs::memory::SlotPool*>(Global<void*>(::nfs::render::kModelPool.Address()))->Allocate();
    ElementHookFn* const hook = InitializeElement(
        element, &At<unsigned>(group, kKeySlot + static_cast<unsigned>(slot) * 4u), true);
    if (hook != nullptr) {
        hook(header, index, element);
    }
    return element;
}

void LoadSectionContainer(void* block) {
    const unsigned char* cursor = static_cast<unsigned char*>(block) + 8;
    const unsigned char* const end = cursor + At<unsigned>(block, 4);

    // The header is only set by the 0x00034101 sub-chunk, and every later
    // case writes through it without checking that that case has run. A
    // container that opens with an attachment would fault inside the game;
    // that is reproduced rather than guarded, and the barrier is only here
    // so that GCC does not get to see a null it could fold the whole tail
    // away against.
    unsigned char* header = ::nfs::Opaque<unsigned char*>(nullptr);

    while (cursor != end) {
        if (At<unsigned>(cursor, 0) == 0x00034101u) {
            header = AlignedPayload(cursor);

            // The registry slot for this header's index, and the header
            // written into its second word.
            const int index = At<int>(header, 0x0c);
            auto* const claimed = AcquireVisibleSectionUserInfo(
                &::nfs::world::VisibleSectionManager::Shared(), index);
            reinterpret_cast<volatile VisibleSectionUserInfo*>(claimed)->sceneryHeader = header;

            // Which end of the ring the header joins is decided by the
            // hundreds digit of its index: `index / 100 + 0x40`, as a
            // byte, against 'Z'. The division is signed in the original --
            // `imul 0x51EB851F; sar edx,5` with the sign folded back in.
            const unsigned char letter =
                static_cast<unsigned char>(At<int>(header, 0x0c) / 100 + 0x40);
            auto* const ring = SceneryChunkHeaderRing();
            if (letter == 0x5au) {
                ring->LinkAtHead(header);
            } else {
                ring->LinkAtTail(header);
            }
        } else {
            ApplySubChunk(header, cursor);
        }
        cursor = cursor + At<unsigned>(cursor, 4) + 8u;
    }

    // Nothing below runs while 0x00925860 is set: that is the flag the
    // game raises while it is tearing the world down, and chunkrelease.cpp
    // reads the same word in the same place.
    if (Global<void*>(NFS_AT(bss_00925860)) == nullptr) {
        int index = 0;
        unsigned offset = 0u;
        while (index < At<int>(header, 0x1c)) {
            unsigned char* const group =
                At<unsigned char*>(header, 0x18) + offset;

            for (int slot = 0; slot < kSlotsPerGroup; ++slot) {
                const unsigned key = At<unsigned>(
                    group, kKeySlot + static_cast<unsigned>(slot) * 4u);
                if (key == 0u || key == kSkipKeyFirst ||
                    key == kSkipKeySecond) {
                    continue;
                }
                At<void*>(group,
                          kObjectSlot + static_cast<unsigned>(slot) * 4u) =
                    ResolveElement(header, group, slot, index);
            }

            // The last two slots fall back on the third when they are
            // empty, in that order: +0x30 first, then +0x28.
            if (At<void*>(group, 0x30) == nullptr &&
                At<void*>(group, 0x2c) != nullptr) {
                At<void*>(group, 0x30) = At<void*>(group, 0x2c);
            }
            if (At<void*>(group, 0x28) == nullptr &&
                At<void*>(group, 0x2c) != nullptr) {
                At<void*>(group, 0x28) = At<void*>(group, 0x2c);
            }

            ++index;
            offset += kGroupStride;
        }

        BlockHookFn* const done =
            reinterpret_cast<BlockHookFn*>(Global<void*>(NFS_AT(bss_009A3A40)));
        if (done != nullptr) {
            done(header);
        }
    }

    At<int>(header, 0x08) = 1;
}

void PublishMappedRecords(void* block) {
    unsigned char* cursor = static_cast<unsigned char*>(block) + 8;
    unsigned char* const end =
        static_cast<unsigned char*>(block) + 8 + At<unsigned>(block, 4);

    while (cursor < end) {
        unsigned char* const record = cursor + 8;

        // map[record->key] = record. The key is the first word of the
        // record and operator[] answers the address of the mapped word.
        *::nfs::CodeAt<MapIndexFn>(0x00730f40u)(
            SceneryRecordMapStorage(),
            reinterpret_cast<const unsigned*>(record)) =
            reinterpret_cast<unsigned>(record);

        const unsigned count = At<unsigned char>(record, 0x04);
        if (count != 0u) {
            // Sixteen bytes apart: the key at +0x0C of the record and the
            // element it resolves to at +0x10, which is the pair
            // chunkrelease.cpp walks the other way.
            unsigned char* entry = record + 0x0c;
            unsigned done = 0u;
            do {
                void* element = nullptr;
                if (At<unsigned>(entry, 0) != 0u) {
                    element = reinterpret_cast<::nfs::memory::SlotPool*>(
                        Global<void*>(::nfs::render::kModelPool.Address()))->Allocate();
                    InitializeElement(element, reinterpret_cast<const unsigned*>(entry), false);
                }
                At<void*>(entry, 0x04) = element;
                ++done;
                entry += 0x10;
            } while (done < At<unsigned char>(record, 0x04));
        }

        cursor = cursor + At<unsigned>(cursor, 4) + 8u;
    }
}

void PublishAdditionalTables(void* block) {
    unsigned char* cursor = static_cast<unsigned char*>(block) + 8;
    unsigned char* const end =
        static_cast<unsigned char*>(block) + 8 + At<unsigned>(block, 4);

    while (cursor < end) {
        const unsigned id = At<unsigned>(cursor, 0);
        if (id == 0x00034116u) {
            Global<unsigned char*>(NFS_AT(bss_009A3A58)) = cursor + 8;
        } else if (id == 0x00034117u) {
            // 0x009A3A60 holds a pointer to the table, not the table: the
            // 0x00034118 case below reads the word back and indexes
            // through it.
            Global<unsigned char*>(NFS_AT(bss_009A3A60)) = cursor + 8;
            Global<int>(NFS_AT(bss_009A3A5C)) = At<int>(cursor, 4) / 4;
        } else if (id == 0x00034118u) {
            unsigned char* const entry = AlignedPayload(cursor);
            At<unsigned char*>(entry, 0x28) = entry + 0x30;
            const int index = At<short>(entry, 0x26);
            // The word at 0x009A3A60 is a pointer to the table, read
            // back here with the same type it was written with.
            unsigned char* const table =
                Global<unsigned char*>(NFS_AT(bss_009A3A60));
            At<unsigned char*>(table, static_cast<unsigned>(index) * 4u) =
                entry;
        }
        cursor = cursor + At<unsigned>(cursor, 4) + 8u;
    }
}

}  // namespace

int VisibleSectionManager::LoadSceneryChunk(void* block) {
    const unsigned tag = At<unsigned>(block, 0);

    if (tag == 0x00034108u) {
        // The six-byte table every other case indexes, and how many entries
        // it holds. The divisor is the original's `mul 0xAAAAAAAB; shr edx,2`.
        NFS_OBJ(sceneryRecordTable) = reinterpret_cast<SceneryRecord*>(
            static_cast<unsigned char*>(block) + 8);
        NFS_OBJ(bss_009A3A68) = At<unsigned>(block, 4) / 6u;
        ::nfs::Named<ResetFn>(&::nfs::world::BuildSceneryOverrideHashTable)();
        return 1;
    }

    if (tag == 0x80034100u) {
        LoadSectionContainer(block);
        return 1;
    }

    if (tag == 0x8003410bu) {
        PublishMappedRecords(block);
        return 1;
    }

    if (tag == 0x80034115u) {
        PublishAdditionalTables(block);
        return 1;
    }

    return 0;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x007311f0, nfs::world::VisibleSectionManager::LoadSceneryChunk);
NFS_DIAGNOSTIC_CODE(0x007311f0, nfs::world::VisibleSectionManager::LoadSceneryChunk);
NFS_BIND_CODE(0x0072e4f0, nfs::world::ReleaseSceneryChunkHeaders);
NFS_DIAGNOSTIC_CODE(0x0072e4f0, nfs::world::ReleaseSceneryChunkHeaders);
NFS_BIND_CODE(0x007320d0, nfs::world::ConstructSceneryRecordMap);
NFS_DIAGNOSTIC_CODE(0x007320d0, nfs::world::ConstructSceneryRecordMap);
NFS_BIND_CODE(0x00889e60, nfs::world::InitializeSceneryChunkHeaderRing);
NFS_DIAGNOSTIC_CODE(0x00889e60, nfs::world::InitializeSceneryChunkHeaderRing);
NFS_BIND_CODE(0x00889e80, nfs::world::InitializeSceneryRecordMap);
NFS_DIAGNOSTIC_CODE(0x00889e80, nfs::world::InitializeSceneryRecordMap);
NFS_BIND_CODE(0x0088ecd0, nfs::world::ReleaseSceneryRecordMap);
NFS_DIAGNOSTIC_CODE(0x0088ecd0, nfs::world::ReleaseSceneryRecordMap);
