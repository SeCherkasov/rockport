#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/world/roads/roadspline.h"
#include "core/original_data/shared/objects.h"

#include "game/memory/legacy/memory.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::world {
bool FindEntryOfKey(const void* table, unsigned key, void** found);
}  // namespace nfs::world



// Construct, Destroy, Find, Flags and others, zWorld2.obj.

// zWorld2.obj: a road segment's end offset measure.

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

}  // namespace nfs::world

namespace nfs::world {

void NFS_THISCALL Scale_7666e0(void* self, const float* source) {
    At<int>(self, 0x0) = ::nfs::math::IntegerConversion::ToInt32(
        static_cast<long double>(source[0]) * NFS_OBJ(sharedFloat0p2));
    At<int>(self, 0x4) = ::nfs::math::IntegerConversion::ToInt32(
        static_cast<long double>(source[1]) * NFS_OBJ(sharedFloat0p2));
    At<int>(self, 0x8) = ::nfs::math::IntegerConversion::ToInt32(
        static_cast<long double>(source[2]) * NFS_OBJ(sharedFloat0p2));
}

// 0x00770120, 64 bytes. The same scaling as 0x007666E0 -- a float triple
// times the constant at 0x00895074, each wide product through _ftol
// (0x007C4B80) into an int -- answering this. Thiscall, `ret 0x4`.
void* NFS_THISCALL Scale_770120(void* self, const float* source) {
    At<int>(self, 0x0) = ::nfs::math::IntegerConversion::ToInt32(
        static_cast<long double>(source[0]) * NFS_OBJ(sharedFloat0p2));
    At<int>(self, 0x4) = ::nfs::math::IntegerConversion::ToInt32(
        static_cast<long double>(source[1]) * NFS_OBJ(sharedFloat0p2));
    At<int>(self, 0x8) = ::nfs::math::IntegerConversion::ToInt32(
        static_cast<long double>(source[2]) * NFS_OBJ(sharedFloat0p2));
    return self;
}

}  // namespace nfs::world

namespace nfs::world {
// 0x00766930, 34 bytes. Without a table at +0x18 the answer is false;
// otherwise the answer of 0x00627380 (cdecl: the table, then both stack
// words in order; answers in al) comes back. The caller 0x004FA26C tests
// al. thiscall, `ret 0x8`.
using Find766930Fn = bool(const void* table, unsigned key, void** found);

bool NFS_THISCALL Find_766930(void* self, unsigned key, void** found) {
    const void* const table = At<void*>(self, 0x18);
    if (table == nullptr) {
        return false;
    }
    return ::nfs::Named<Find766930Fn>(&::nfs::world::FindEntryOfKey)(table, key, found);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x007666e0, nfs::world::Scale_7666e0);
NFS_DIAGNOSTIC_CODE(0x007666e0, nfs::world::Scale_7666e0);
NFS_BIND_CODE(0x00770120, nfs::world::Scale_770120);
NFS_DIAGNOSTIC_CODE(0x00770120, nfs::world::Scale_770120);
NFS_BIND_CODE(0x00766930, nfs::world::Find_766930);
NFS_DIAGNOSTIC_CODE(0x00766930, nfs::world::Find_766930);
