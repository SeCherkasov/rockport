#include "game/frontend/storage/shape_memory_allocator.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/memory/runtime_memory.h"
#include "game/runtime/exit_registry.h"
#include "game/frontend/original_data/objects.h"
#include "game/video/original_data/objects.h"

namespace nfs::frontend {

ShapeMemoryAllocator& ShapeMemoryAllocator::Shared() {
    return *reinterpret_cast<ShapeMemoryAllocator*>(NFS_AT(bss_0091CBA4));
}

void ShapeMemoryAllocator::Initialize() {
    table = reinterpret_cast<const void*>(NFS_AT(rdata_0089B5E4, 0x4));
    references = 1;
}

void ShapeMemoryAllocator::RestoreBaseTable() {
    table = reinterpret_cast<const void*>(NFS_AT(rdata_00894238));
}

ShapeMemoryAllocator* NFS_THISCALL ConstructShapeMemoryAllocator(ShapeMemoryAllocator* allocator) {
    allocator->Initialize();
    return allocator;
}

void NFS_THISCALL DestroyShapeMemoryAllocator(ShapeMemoryAllocator* allocator) {
    allocator->RestoreBaseTable();
}

ShapeMemoryAllocator* NFS_THISCALL DeleteShapeMemoryAllocator(ShapeMemoryAllocator* allocator,
                                                            unsigned flags) {
    allocator->RestoreBaseTable();
    if ((flags & 1u) != 0) memory::runtime::Release(allocator);
    return allocator;
}

void ReleaseSharedShapeMemoryAllocator() {
    ShapeMemoryAllocator::Shared().RestoreBaseTable();
}

// Startup slot 0x008EA5F8 initializes the fixed allocator before registering cleanup.
int InitializeSharedShapeMemoryAllocator() {
    ShapeMemoryAllocator::Shared().Initialize();
    return runtime::ExitRegistry::RegisterAtExit(ReleaseSharedShapeMemoryAllocator);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005172f0, nfs::frontend::ConstructShapeMemoryAllocator);
NFS_DIAGNOSTIC_CODE(0x005172f0, nfs::frontend::ConstructShapeMemoryAllocator);
NFS_BIND_CODE(0x00517300, nfs::frontend::DestroyShapeMemoryAllocator);
NFS_DIAGNOSTIC_CODE(0x00517300, nfs::frontend::DestroyShapeMemoryAllocator);
NFS_BIND_CODE(0x00517310, nfs::frontend::DeleteShapeMemoryAllocator);
NFS_DIAGNOSTIC_CODE(0x00517310, nfs::frontend::DeleteShapeMemoryAllocator);
NFS_BIND_CODE(0x00886430, nfs::frontend::InitializeSharedShapeMemoryAllocator);
NFS_DIAGNOSTIC_CODE(0x00886430, nfs::frontend::InitializeSharedShapeMemoryAllocator);
NFS_BIND_CODE(0x0088e4a0, nfs::frontend::ReleaseSharedShapeMemoryAllocator);
NFS_DIAGNOSTIC_CODE(0x0088e4a0, nfs::frontend::ReleaseSharedShapeMemoryAllocator);
