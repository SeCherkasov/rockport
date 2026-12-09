#include "game/world/original_data/world_object_slots.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"
#include "core/original_data/location.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::memory {
}  // namespace nfs::memory



namespace nfs::shape4 {

// Every pointer in the range is handed to the function, which is also what the
// original leaves behind in eax -- on both paths.
inline void* ForEachDeref(void** begin, void** end, void (*apply)(void*)) {
    while (begin != end) {
        apply(*begin);
        ++begin;
    }
    return reinterpret_cast<void*>(apply);
}

// One global object is made once, under a name and two sizes
template <auto Slot, auto Name, unsigned Second, unsigned First>
void CreateGlobal() {
    *reinterpret_cast<void**>(Slot.Address()) =
        ::nfs::CodeAt<void*(unsigned, unsigned, unsigned, unsigned)>(0x004662e0u)(
            First, Second, Name.Address(), 0u);
}

}  // namespace nfs::shape4

namespace {

// InitWorldModels, World/WorldModel.cpp -- EA's name for this instantiation.
NFS_BIND_CODE(0x0073b9a0,
    nfs::shape4::CreateGlobal<
        NFS_COPY_LOCATION(worldModelPool), NFS_COPY_LOCATION(rdata_008B4A78), 0x80u, 0x90u>);
NFS_DIAGNOSTIC_CODE(0x0073b9a0,
    nfs::shape4::CreateGlobal<
        NFS_COPY_LOCATION(worldModelPool), NFS_COPY_LOCATION(rdata_008B4A78), 0x80u, 0x90u>);
NFS_BIND_CODE(0x00740000, nfs::shape4::ForEachDeref);
NFS_DIAGNOSTIC_CODE(0x00740000, nfs::shape4::ForEachDeref);

}  // namespace
