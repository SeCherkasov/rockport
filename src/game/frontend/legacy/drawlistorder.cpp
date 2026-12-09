#include "core/hook.h"
#include "core/field.h"
#include "core/original.h"
#include "game/frontend/legacy/fengine.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void NFS_THISCALL PlaceAndQueue_5b7690(void* self, void* item, const void* transform, int tag);
void NFS_THISCALL SortRecordsByKey_5b3850(void* self);
}  // namespace nfs::frontend



// 0x005BE800, 662 bytes, thiscall, bare `ret` -- `this` in ecx (`mov esi,ecx`
// at 0x005BE809) and no stack words. One caller, 0x00516F70.
//
// It sorts the node list at +0xE0 (head), +0xE4 (tail), +0xDC (count) by the
// signed word at +0x1C of each node, and then walks it once and draws.
//
// The sort is done the long way round, which is why the body is this size.
// Every node is first collected into a run of thirty-two pointers on the
// frame -- with no bound on the count, exactly as the original leaves it --
// then every one of them is unlinked in turn, and then every one is put back
// where its key belongs. Both unlink and insert are written out in full: MSVC
// inlined them, and the loops around them are the only thing separating the
// two passes.
//
// The unlink pass looks each node up in the list before touching it, and a
// node that is no longer there is skipped. The links of a node it does take
// out are filled with 0xABADCAFE, which is the compiler's own dead-pointer
// mark and not a value anything reads.
//
// The insert pass walks BACK from the tail while the key there is greater
// than the new node's, so equal keys keep the order they were collected in.
// Running off the front means the node goes at the head.
//
// The frame carries two matrices. The one at [esp+0x54] of the settled frame
// is filled by slot 0x3C of the object at +0x108 and handed to every draw;
// the one at [esp+0x14] is the identity, written out sixteen words at a time
// at 0x005BE819, and only the leaves of kind five are given it.
//
// The draw walk itself asks the object at +0x108 to open (slot 0x20) and
// close (slot 0x24) each node, sorts the collected records at +0x10C with
// 0x005B3850 in between, and hands the count that comes back to slot 0x30
// together with the buffer at +0x110.
//
// The `push 0x0` at 0x005BEA14 stands above the branch, so it is the last
// argument of whichever of the two draw calls runs.
//
// The word at +0xD4 is cleared before the walk, and the byte at +0x524D takes
// the byte at +0x0 on the way out of both exits.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x005BE92C: what MSVC leaves in the links of a node it has just taken out.
constexpr unsigned kDeadLink = 0xabadcafeu;
// One in the bits the original writes.
constexpr unsigned kOne = 0x3f800000u;

// 0x005BB9C0: thiscall, four stack words, `ret 0x10`. Still the original's.
using DrawLeafFn = void NFS_THISCALL(void* self, void* leaf,
                                     const void* identity,
                                     const void* screen, int tag);
// 0x005B7690: thiscall, three stack words, `ret 0xC`. Ours:
// nfs::frontend::PlaceAndQueue_5b7690.
using PlaceFn = void NFS_THISCALL(void* self, void* item,
                                  const void* transform, int tag);
// 0x005B3850: thiscall, no stack words, bare `ret`. Ours:
// nfs::frontend::SortRecordsByKey_5b3850.
using SortFn = void NFS_THISCALL(void* self);

// A real table: two dereferences, and the object goes in ecx.
inline void** VtableOf(void* object) {
    return *reinterpret_cast<void***>(object);
}

}  // namespace

void NFS_THISCALL FEngine_Render(void* self) {
    auto* const fengine = static_cast<FEngine*>(self);
    unsigned identity[16];
    unsigned screen[16];

    identity[0] = kOne;
    identity[1] = 0u;
    identity[2] = 0u;
    identity[3] = 0u;
    identity[4] = 0u;
    identity[5] = kOne;
    identity[6] = 0u;
    identity[7] = 0u;
    identity[8] = 0u;
    identity[9] = 0u;
    identity[10] = kOne;
    identity[11] = 0u;
    identity[12] = 0u;
    identity[13] = 0u;
    identity[14] = 0u;
    identity[15] = kOne;

    void* const painter = fengine->field_108;
    reinterpret_cast<void NFS_THISCALL (*)(void*, void*)>(
        VtableOf(painter)[0x3c / 4])(painter, screen);

    // 0x005BE89C: everything on the list, in the order it lies.
    void* collected[32];
    int count = 0;
    {
        void* node = fengine->field_e0;
        int index = 0;
        while (node != nullptr) {
            collected[index] = node;
            node = At<void*>(node, 0x4);
            ++index;
        }
        if (index != 0) {
            count = index;
        }
    }

    // 0x005BE8C9: every one of them out of the list.
    for (int index = 0; index < count; ++index) {
        void* const head = fengine->field_e0;
        void* const node = collected[index];

        void* scan = head;
        bool present = false;
        if (scan != nullptr) {
            for (;;) {
                if (scan == node) {
                    present = true;
                    break;
                }
                scan = At<void*>(scan, 0x4);
                if (scan == nullptr) {
                    break;
                }
            }
        }
        if (!present || node == nullptr) {
            continue;
        }

        if (node == head) {
            fengine->field_e0 = At<void*>(node, 0x4);
        }
        if (node == fengine->field_e4) {
            fengine->field_e4 = At<void*>(node, 0x8);
        }
        void* const before = At<void*>(node, 0x8);
        if (before != nullptr) {
            At<void*>(before, 0x4) = At<void*>(node, 0x4);
        }
        void* const after = At<void*>(node, 0x4);
        if (after != nullptr) {
            At<void*>(after, 0x8) = At<void*>(node, 0x8);
        }
        ::nfs::StoreWord(node, 0x4, kDeadLink);
        ::nfs::StoreWord(node, 0x8, kDeadLink);
        fengine->field_dc -= 1;
    }

    // 0x005BE943: and back in, by key.
    for (int index = 0; index < count; ++index) {
        void* place = fengine->field_e4;
        void* const node = collected[index];

        if (place != nullptr) {
            const int key = At<int>(node, 0x1c);
            while (At<int>(place, 0x1c) > key) {
                place = At<void*>(place, 0x8);
                if (place == nullptr) {
                    break;
                }
            }
        }
        if (node == nullptr) {
            continue;
        }

        if (place != nullptr) {
            void* const after = At<void*>(place, 0x4);
            At<void*>(node, 0x4) = after;
            if (after != nullptr) {
                At<void*>(after, 0x8) = node;
            }
            At<void*>(node, 0x8) = place;
            At<void*>(place, 0x4) = node;
        } else {
            void* const head = fengine->field_e0;
            At<void*>(node, 0x4) = head;
            if (head != nullptr) {
                At<void*>(head, 0x8) = node;
            }
            At<void*>(node, 0x8) = nullptr;
            fengine->field_e0 = node;
        }

        if (fengine->field_e4 == place) {
            fengine->field_e4 = node;
        }
        fengine->field_dc += 1;
    }

    // 0x005BE9CE.
    void* node = fengine->field_e0;
    fengine->field_d4 = 0u;
    if (node != nullptr) {
        void* const records = &At<unsigned char>(self, 0x10c);
        do {
            void* const opener = fengine->field_108;
            reinterpret_cast<void NFS_THISCALL (*)(void*, void*)>(
                VtableOf(opener)[0x20 / 4])(opener, node);
            At<unsigned>(records, 0x0) = 0u;

            void* leaf = At<void*>(node, 0x4c);
            while (leaf != nullptr) {
                if (At<int>(leaf, 0x18) == 5) {
                    ::nfs::CodeAt<DrawLeafFn>(0x005bb9c0u)(self, leaf,
                                                               identity,
                                                               screen, 0);
                } else {
                    ::nfs::Named<PlaceFn>(&::nfs::frontend::PlaceAndQueue_5b7690)(self, leaf, screen, 0);
                }
                leaf = At<void*>(leaf, 0x4);
            }

            ::nfs::Named<SortFn>(&::nfs::frontend::SortRecordsByKey_5b3850)(records);

            void* const publisher = fengine->field_108;
            reinterpret_cast<void NFS_THISCALL (*)(void*, void*, unsigned)>(
                VtableOf(publisher)[0x30 / 4])(publisher,
                                               &fengine->field_110,
                                               At<unsigned>(records, 0x0));

            void* const closer = fengine->field_108;
            reinterpret_cast<void NFS_THISCALL (*)(void*, void*)>(
                VtableOf(closer)[0x24 / 4])(closer, node);

            node = At<void*>(node, 0x4);
        } while (node != nullptr);
    }

    fengine->field_524d = fengine->field_0;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005be800, nfs::frontend::FEngine_Render);
NFS_DIAGNOSTIC_CODE(0x005be800, nfs::frontend::FEngine_Render);
