#include "game/render/geometry/render_pools.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"
#include "core/original_data/location.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::memory {
}  // namespace nfs::memory



namespace nfs::shape4 {

// One global object is made once, under a name and two sizes
template <auto Slot, auto Name, unsigned Second, unsigned First>
void CreateGlobal() {
    *reinterpret_cast<void**>(Slot.Address()) =
        ::nfs::CodeAt<void*(unsigned, unsigned, unsigned, unsigned)>(0x004662e0u)(
            First, Second, Name.Address(), 0u);
}

}  // namespace nfs::shape4

namespace {

NFS_BIND_CODE(0x004fcd00,
    nfs::shape4::CreateGlobal<
        ::nfs::render::kTexturePackPool, NFS_COPY_LOCATION(rdata_00899D6C, 0x4), 0x80u, 0x20u>);
NFS_DIAGNOSTIC_CODE(0x004fcd00,
    nfs::shape4::CreateGlobal<
        ::nfs::render::kTexturePackPool, NFS_COPY_LOCATION(rdata_00899D6C, 0x4), 0x80u, 0x20u>);

}  // namespace
