#include "core/field.h"
#include "game/file/filesystem/data_location.h"
#include "game/memory/allocation/memory_allocator.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::file {
bool AdoptSettings(void* settings);
bool StoreSettings(void* settings);
}  // namespace nfs::file



// PublishSettings, zSim.obj.

namespace nfs::world {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x006CB9D0, 86 bytes. Reads the platform settings block (0x50 bytes,
// 0x007ECDDF, cdecl) into a frame copy, sets +0x4 from [0x00910EF4] and
// +0x8 to 0x40, points +0x34 at the text 0x0093DC08 when it is not empty
// (length walked inline) and hands the block back (0x007ECE0C, cdecl).
// cdecl, `ret`.
using Publish6cb9d0SettingsFn = bool(void* settings);

void PublishSettings_6cb9d0() {
    unsigned settings[0x14];
    static_assert(sizeof(settings) == 0x50);
    settings[0] = 0x50;
    ::nfs::Named<Publish6cb9d0SettingsFn>(&::nfs::file::AdoptSettings)(settings);
    settings[2] = 0x40;
    settings[1] = reinterpret_cast<unsigned>(::nfs::memory::SharedAllocatorPublication());
    if (::nfs::TextLength(::nfs::file::GameDataLocation::Root()) != 0) {
        settings[0xd] = reinterpret_cast<unsigned>(::nfs::file::GameDataLocation::Root());
    }
    ::nfs::Named<Publish6cb9d0SettingsFn>(&::nfs::file::StoreSettings)(settings);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x006cb9d0, nfs::world::PublishSettings_6cb9d0);
NFS_DIAGNOSTIC_CODE(0x006cb9d0, nfs::world::PublishSettings_6cb9d0);
