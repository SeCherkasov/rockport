#include "game/attrib/database/attribute_entries.h"
#include "game/memory/runtime_memory.h"
#include "game/world/scenery/visible_section_directory.h"
#include "game/world/streaming/track_streamer_readiness.h"
#include "game/world/legacy/visiblesectionmanager.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

#include "game/attrib/instances/attrib.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.


// Bodies of zTrack.obj that have no file of their own yet.

namespace nfs::world {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00724230, 89 bytes. Finds the record (stride 0xD0, count at +0x9C0)
// whose +0x80 equals key and calls visit (cdecl, one word) on each
// 12-byte item from +0x88 up to +0x8C, rereading the end every step. The
// only caller (0x006DEC45) ignores eax. thiscall, `ret 0x8`.
using ForEach724230VisitFn = void(void* item);

void NFS_THISCALL ForEach_724230(void* self, int key,
                                 ForEach724230VisitFn* visit) {
    const int count = At<int>(self, 0x9c0);
    unsigned char* record = static_cast<unsigned char*>(self);
    for (int i = 0; i < count; ++i, record += 0xd0) {
        if (At<int>(record, 0x80) != key) {
            continue;
        }
        for (unsigned char* item = At<unsigned char*>(record, 0x88);
             item < At<unsigned char*>(record, 0x8c); item += 0xc) {
            visit(item);
        }
        return;
    }
}

}  // namespace nfs::world

namespace nfs::world {
// 0x00732610, 44 bytes. Element of the attribute array at the start of the
// record [+0x8]: the twenty-byte entry at +0x8 + index * 0x14 when the index
// is below the count (Attrib::Private::GetLength 0x00452940, thiscall,
// unsigned `jae`), otherwise Attrib::DefaultDataArea 0x006269B0 (cdecl)
// with 0x14. The twin of 0x00732650. thiscall, `ret 0x4`.
using Element732610DefaultFn = void*(unsigned size);

void* NFS_THISCALL Element_732610(void* self, unsigned index) {
    unsigned char* const record = At<unsigned char*>(self, 0x8);
    if (index < ::nfs::attrib::ArrayGetCount(reinterpret_cast<const ::nfs::attrib::Array*>(record))) {
        return record + 0x8 + index * 0x14;
    }
    return ::nfs::Named<Element732610DefaultFn>(&::nfs::attrib::DefaultValuePtr)(0x14);
}

}  // namespace nfs::world

namespace nfs::world {
// 0x00732650, 45 bytes. Element of the attribute array at +0x44 of the
// record [+0x8]: the twenty-byte entry at +0x4C + index * 0x14 when the
// index is below the count (Attrib::Private::GetLength 0x00452940,
// thiscall, unsigned `jae`), otherwise Attrib::DefaultDataArea 0x006269B0
// (cdecl) with 0x14. The twin of 0x00732690. thiscall, `ret 0x4`.
using Element732650DefaultFn = void*(unsigned size);

void* NFS_THISCALL Element_732650(void* self, unsigned index) {
    unsigned char* const record = At<unsigned char*>(self, 0x8);
    if (index < ::nfs::attrib::ArrayGetCount(
        reinterpret_cast<const ::nfs::attrib::Array*>(record + 0x44))) {
        return record + 0x4c + index * 0x14;
    }
    return ::nfs::Named<Element732650DefaultFn>(&::nfs::attrib::DefaultValuePtr)(0x14);
}

}  // namespace nfs::world

namespace nfs::world {
// 0x00732690, 51 bytes. Element of the attribute array at +0x88 of the
// record [+0x8]: the twenty-byte entry at +0x90 + index * 0x14 when the
// index is below the count (Attrib::Private::GetLength 0x00452940,
// thiscall, unsigned `jae`), otherwise Attrib::DefaultDataArea 0x006269B0
// (cdecl) with 0x14. thiscall, `ret 0x4`.
using Element732690DefaultFn = void*(unsigned size);

void* NFS_THISCALL Element_732690(void* self, unsigned index) {
    unsigned char* const record = At<unsigned char*>(self, 0x8);
    if (index < ::nfs::attrib::ArrayGetCount(
        reinterpret_cast<const ::nfs::attrib::Array*>(record + 0x88))) {
        return record + 0x90 + index * 0x14;
    }
    return ::nfs::Named<Element732690DefaultFn>(&::nfs::attrib::DefaultValuePtr)(0x14);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00724230, nfs::world::ForEach_724230);
NFS_DIAGNOSTIC_CODE(0x00724230, nfs::world::ForEach_724230);
NFS_BIND_CODE(0x00732610, nfs::world::Element_732610);
NFS_DIAGNOSTIC_CODE(0x00732610, nfs::world::Element_732610);
NFS_BIND_CODE(0x00732650, nfs::world::Element_732650);
NFS_DIAGNOSTIC_CODE(0x00732650, nfs::world::Element_732650);
NFS_BIND_CODE(0x00732690, nfs::world::Element_732690);
NFS_DIAGNOSTIC_CODE(0x00732690, nfs::world::Element_732690);
