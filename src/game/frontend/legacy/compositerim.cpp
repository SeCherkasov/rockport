#include "game/car/parts/car_part_texture_names.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/file/legacy/file.h"
#include "game/memory/legacy/memory.h"
#include "game/memory/pools/objpool.h"
#include "game/string/string.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend



// CompositeRim, zWorld.obj.

namespace nfs::world {
void* NFS_THISCALL Lookup10c98090_74d0d0(const void* self);
}  // namespace nfs::world

namespace nfs::sweep19 {
namespace {


// The original pushes the address of its own string in .rdata; a literal of
// ours would put a second copy in the module, and a string edited in the image
// would then never reach us.
const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

}  // namespace

// 0x007535E0. Announces a wheel part: the "_WHEEL" name hash seeded from the
// part at +0x150, and -- when there is such a part -- the "_WHEEL_INNER_MASK"
// hash beside it. Both go to 0x00749A00 with the kind 0x4E.
void CompositeRim(void* record) {
    void* part = At<void*>(record, 0x150);
    void* const owner = At<void*>(record, 0x40);
    unsigned wheel = 0u;
    if (part != nullptr) {
        wheel = ::nfs::str::HashSeeded(
            Text(NFS_AT(wheelTextureSuffix)), reinterpret_cast<unsigned>(  // "_WHEEL"
                          ::nfs::world::Lookup10c98090_74d0d0(part)));
    }
    part = At<void*>(record, 0x150);
    if (part == nullptr) {
        ::nfs::CodeAt<void(void*, void*, unsigned, unsigned, int)>(0x00749a00u)(
            record, owner, wheel, 0u, 0x4e);
        return;
    }
    const unsigned mask = ::nfs::str::HashSeeded(
        Text(NFS_AT(wheelInnerMaskTextureSuffix)),  // "_WHEEL_INNER_MASK"
        reinterpret_cast<unsigned>(
            ::nfs::world::Lookup10c98090_74d0d0(part)));
    ::nfs::CodeAt<void(void*, void*, unsigned, unsigned, int)>(0x00749a00u)(
        record, owner, wheel, mask, 0x4e);
}

}  // namespace nfs::sweep19

NFS_BIND_CODE(0x007535e0, nfs::sweep19::CompositeRim);
NFS_DIAGNOSTIC_CODE(0x007535e0, nfs::sweep19::CompositeRim);
