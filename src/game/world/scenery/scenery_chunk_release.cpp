#include "game/world/original_data/scenery_effect_slots.h"
#include "game/render/geometry/render_pools.h"
#include "game/render/models/scene_model.h"
#include "game/world/legacy/visiblesectionmanager.h"

#include "core/hook.h"
#include "core/opaque.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::world {
void BuildSceneryOverrideHashTable();

namespace {

// 0x007307E0: tagged archive payloads borrow section and map records.
template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

void*& Slot(unsigned address) { return *reinterpret_cast<void**>(address); }

// The registry indexed by the block's [+0x0C]: `[eax*4+0x9A3BB0]`. The base
// sits behind a barrier: left bare, GCC folds it into the start of the data
// run plus a shifted index, an address the original never names.
void**& Registry(unsigned index) {
    return ::nfs::OpaqueAt<void**>(::nfs::world::VisibleSectionManager::Shared().SectionSlotAddress())[index];
}

// 0x00723BF0, reached by a bare `call` -- cdecl, no arguments.
using ResetFn = void();

// Two hooks the game keeps in .data and calls only when they are set. The
// caller cleans up (`add esp,0xC` and `add esp,0x4`), so both are cdecl.
using ElementHookFn = void(void* header, int index, void* element);
using BlockHookFn = void(void* header);

// 0x00463CA0 -- Pool_Free, cdecl of two.
using PoolFreeFn = void(void* pool, void* block);

// The map at 0x009AA4C4. 0x0072E480 puts what it finds into its first
// argument and reads its second as a pointer to the key; 0x0072FF30 takes the
// found entry and puts its own answer into its first argument. Both end on
// `ret 0x8` with the object in ecx.
using MapFindFn = void NFS_THISCALL(void* map, void** found, const void* key);
using MapEraseFn = void NFS_THISCALL(void* map, void** answer, void* entry);

void ReleaseElement(void* element) {
    static_cast<::nfs::render::SceneModel*>(element)->Release();
    ::nfs::CodeAt<PoolFreeFn>(0x00463ca0u)(Slot(::nfs::render::kModelPool.Address()), element);
}

void ReleaseSectionHeader(void* header) {
    const unsigned index = At<unsigned>(header, 0x0c);
    Registry(index)[1] = nullptr;

    void** const entry = Registry(index);
    if (entry != nullptr) {
        int* const uses = reinterpret_cast<int*>(entry);
        --*uses;
        if (*uses == 0) {
            auto& sections = VisibleSectionManager::Shared();
            --sections.field_2c20;
            void* const head = sections.field_6428;
            *reinterpret_cast<void**>(head) = entry;
            sections.field_6428 = entry;
            entry[1] = head;
            entry[0] = &sections.field_6424;
            Registry(index) = nullptr;
        }
    }

    // Unlink the header from the list it is on: next at +0x0, previous
    // at +0x4.
    void* const next = At<void*>(header, 0x00);
    void* const previous = At<void*>(header, 0x04);
    At<void*>(previous, 0x00) = next;
    At<void*>(next, 0x04) = previous;

    if (Slot(NFS_AT(bss_00925860)) == nullptr) {
        const int groups = At<int>(header, 0x1c);
        int group = 0;
        unsigned offset = 0u;
        if (groups > 0) {
            do {
                void* const base = reinterpret_cast<unsigned char*>(
                                       At<void*>(header, 0x18)) +
                                   offset;
                // Four element slots, at +0x28, +0x2C, +0x30 and +0x34.
                for (int slot = 1; slot <= 4; ++slot) {
                    if (Slot(NFS_AT(bss_00925860)) != nullptr) {
                        break;
                    }
                    void** const here = &At<void*>(
                        base, 0x28u + static_cast<unsigned>(slot - 1) * 4u);
                    if (*here == nullptr) {
                        continue;
                    }
                    // Clear every later slot of the four that repeats
                    // this element, so it is released once.
                    if (slot < 4) {
                        void** scan = here + 1;
                        for (int left = 4 - slot; left != 0; --left) {
                            if (*scan == *here) {
                                *scan = nullptr;
                            }
                            ++scan;
                        }
                    }
                    ElementHookFn* const hook =
                        reinterpret_cast<ElementHookFn*>(Slot(NFS_AT(bss_009A3A3C)));
                    if (hook != nullptr) {
                        hook(header, group, *here);
                    }
                    void* const element = *here;
                    if (element != nullptr) {
                        ReleaseElement(element);
                    }
                    *here = nullptr;
                }
                ++group;
                offset += 0x48u;
            } while (group < At<int>(header, 0x1c));
        }

        BlockHookFn* const done =
            reinterpret_cast<BlockHookFn*>(Slot(NFS_AT(bss_009A3A44)));
        if (done != nullptr) {
            done(header);
        }
    }
}

void ReleaseMappedRecords(void* block) {
    unsigned char* cursor = static_cast<unsigned char*>(block);
    unsigned char* const end = cursor + At<unsigned>(block, 0x04) + 8u;
    cursor += 8;
    while (cursor < end) {
        unsigned char* const record = cursor + 8;
        const unsigned count = At<unsigned char>(cursor, 0x0c);
        if (count != 0u) {
            void** here = &At<void*>(record, 0x10);
            unsigned done = 0u;
            do {
                void* const element = *here;
                if (element != nullptr) {
                    ReleaseElement(element);
                    *here = nullptr;
                }
                ++done;
                here += 4;  // the records are sixteen bytes apart
            } while (done < At<unsigned char>(record, 0x04));
        }

        void* found = nullptr;
        ::nfs::CodeAt<MapFindFn>(0x0072e480u)(
            reinterpret_cast<void*>(NFS_AT(bss_009AA4C4)), &found, record);
        void* answer = nullptr;
        ::nfs::CodeAt<MapEraseFn>(0x0072ff30u)(
            reinterpret_cast<void*>(NFS_AT(bss_009AA4C4)), &answer, found);

        cursor += At<unsigned>(cursor, 0x04) + 8u;
    }
}

}  // namespace

int VisibleSectionManager::UnloadSceneryChunk(void* block) {
    const unsigned id = At<unsigned>(block, 0);

    if (id == 0x00034108u) {
        *reinterpret_cast<SceneryRecord**>(NFS_AT(sceneryRecordTable)) = nullptr;
        Slot(NFS_AT(bss_009A3A68)) = nullptr;
        ::nfs::Named<ResetFn>(&::nfs::world::BuildSceneryOverrideHashTable)();
        return 1;
    }

    if (id == 0x80034100u) {
        // The header sits at the next sixteen-byte boundary at or after
        // `block + 0x1F`.
        void* const header = reinterpret_cast<void*>(
            (reinterpret_cast<unsigned>(block) + 0x1fu) & 0xfffffff0u);

        ReleaseSectionHeader(header);
        return 1;
    }

    if (id == 0x8003410bu) {
        ReleaseMappedRecords(block);
        return 1;
    }

    if (id == 0x80034115u) {
        Slot(NFS_AT(bss_009A3A58)) = nullptr;
        Slot(NFS_AT(bss_009A3A60)) = nullptr;
        Slot(NFS_AT(bss_009A3A5C)) = nullptr;
        return 1;
    }

    return 0;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x007307e0, nfs::world::VisibleSectionManager::UnloadSceneryChunk);
NFS_DIAGNOSTIC_CODE(0x007307e0, nfs::world::VisibleSectionManager::UnloadSceneryChunk);
