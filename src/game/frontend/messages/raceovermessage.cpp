#include "core/hook.h"
#include "game/render/scene/scene_view.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/messages/raceovermessage.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
unsigned NFS_REGPARM3 FindByHash(unsigned unused_eax, unsigned key);
}  // namespace nfs::frontend
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl



// The "race over" sentence posted once to the race board, slot 14 of
// vtable_008A2070 (zFe2.obj). The board is found and posted to the way
// frontend/racetimerannounce.cpp does it.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

inline void* Slot(void* object, unsigned offset) {
    unsigned char* const table = *reinterpret_cast<unsigned char**>(object);
    return *reinterpret_cast<void**>(table + offset);
}

}  // namespace

// Slots 0x2C and 0x20 of the screen's table, 0x4 of the board's: real
// tables, object in ecx.
using Index_57a4b0Fn = int NFS_THISCALL(void* self);
using Source_57a4b0Fn = void* NFS_THISCALL(void* self);
using Post_57a4b0Fn = void NFS_THISCALL(void* self, unsigned sentence,
                                        unsigned first, unsigned key,
                                        unsigned icon, unsigned where,
                                        unsigned kind);
// 0x005D59F0: the value a key stands for. thiscall, `ret 0x4`.
using FindValue_57a4b0Fn = void* NFS_THISCALL(void* self, unsigned key);
// 0x0056BB80: a wording by its hash, the key in edx, nothing in eax.
using FindByHash_57a4b0Fn = unsigned NFS_REGPARM3(unsigned unused_eax,
                                                  unsigned key);

// 0x0057A4B0, 139 bytes. Only while the byte at +0x39 is set: the screen's
// index (slot 0x2C) picks a 0x70-byte record of the array at 0x009195E0;
// the record address itself is tested against zero (0x0057A4CE). The list
// head at +0x44 of the record: when its first link is neither the head
// itself nor zero, and the node four bytes before it is not zero either and
// holds 1 at +0xC, the byte at +0x39 is dropped and the wording 0x4BA0D22F
// (0x9BB9CCC3 when missing) is posted to the board behind the screen's
// source with key 0x8AB83EDB, kind 5. thiscall, one stack word, `ret 0x4`.
void NFS_THISCALL Update_57a4b0(void* self, void* screen) {
    auto* const raceovermessage = static_cast<RaceOverMessage*>(self);
    if (raceovermessage->field_39 == 0) {
        return;
    }
    const int index =
        reinterpret_cast<Index_57a4b0Fn*>(Slot(screen, 0x2c))(screen);
    const render::SceneView* const record =
        render::SceneViewRegistry::Get(static_cast<unsigned>(index));
    if (record == nullptr) {
        return;
    }
    void* const first = record->firstCameraMover;
    if (first == &record->firstCameraMover || first == nullptr) {
        return;
    }
    const unsigned node = reinterpret_cast<unsigned>(first) - 4u;
    if (node == 0u) {
        return;
    }
    if (*reinterpret_cast<int*>(node + 0xcu) != 1) {
        return;
    }

    raceovermessage->field_39 = 0;
    void* const source =
        reinterpret_cast<Source_57a4b0Fn*>(Slot(screen, 0x20))(screen);
    void* const board = ::nfs::Named<FindValue_57a4b0Fn>(&::nfs::stl::SortedFindValue8)(
        At<void*>(source, 0x4), CodeAddress(0x005650b0u));
    if (board == nullptr) {
        return;
    }
    unsigned wording =
        ::nfs::Named<FindByHash_57a4b0Fn>(&::nfs::frontend::FindByHash)(0, 0x4ba0d22fu);
    if (wording == 0u) {
        wording =
            ::nfs::Named<FindByHash_57a4b0Fn>(&::nfs::frontend::FindByHash)(0, 0x9bb9ccc3u);
    }
    reinterpret_cast<Post_57a4b0Fn*>(Slot(board, 0x4))(
        board, wording, 0u, 0x8ab83edbu, 0u, 0u, 5u);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0057a4b0, nfs::frontend::Update_57a4b0);
NFS_DIAGNOSTIC_CODE(0x0057a4b0, nfs::frontend::Update_57a4b0);
