#include "game/world/initialization.h"
#include "game/attrib/original_data/objects.h"
#include "game/memory/runtime_memory.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::memory {
void* OpenNamedPool_4662e0(unsigned size, unsigned count, const char* name,
                         unsigned flags);
}  // namespace nfs::memory

namespace nfs::world {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
}  // namespace

void* NFS_THISCALL Construct_75f010(void* self);

void InitSpaceNodes() {
    NFS_OBJ(bss_009B09B8) = memory::OpenNamedPool_4662e0(
        0x100u, 0x50u, reinterpret_cast<const char*>(NFS_AT(rdata_008B4924, 0x4)), 0u);
}

void* InitializeDebugVehicleSelection() {
    void*& kept = NFS_OBJ(debugVehicleSelection);
    if (kept == nullptr) {
        void* const block = memory::runtime::Allocate(0x34u);
        kept = block == nullptr ? nullptr : Construct_75f010(block);
    }
    return kept;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00739600, nfs::world::InitSpaceNodes);
NFS_DIAGNOSTIC_CODE(0x00739600, nfs::world::InitSpaceNodes);
NFS_BIND_CODE(0x0075f560, nfs::world::InitializeDebugVehicleSelection);
NFS_DIAGNOSTIC_CODE(0x0075f560, nfs::world::InitializeDebugVehicleSelection);
