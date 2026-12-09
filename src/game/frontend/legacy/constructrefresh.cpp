#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/legacy/class_008b7df8.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend



namespace nfs::frontend {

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

// 0x0056DBE0 -- record of the database, thiscall `ret 0x4`.
using Record7a3ec0Fn = unsigned char* NFS_THISCALL(void* self, int index);

// 0x007A3EC0, 73 bytes. Copies +0x8 of the object at +0x34 (re-read each
// time, before the lookup) into +0x10 of records 1, 0 and 2 of
// [0x0091CF90]. Thiscall, `ret`.
void NFS_THISCALL Publish_7a3ec0(void* self) {
    auto* const obj = static_cast<Class_008B7DF8*>(self);
    static const int kOrder[3] = {1, 0, 2};
    for (int step = 0; step < 3; ++step) {
        const unsigned value = At<unsigned>(obj->field_34, 0x8);
        unsigned char* const record = ::nfs::CodeAt<Record7a3ec0Fn>(0x0056dbe0u)(NFS_OBJ(bss_0091CF90, .field_00), kOrder[step]);
        At<unsigned>(record, 0x10) = value;
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007a3ec0, nfs::frontend::Publish_7a3ec0);
NFS_DIAGNOSTIC_CODE(0x007a3ec0, nfs::frontend::Publish_7a3ec0);
