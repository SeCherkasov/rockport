#include "game/lua/bindings/registry_lifecycle.h"
#include "game/memory/runtime_memory.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/lua/original_data/objects.h"

namespace nfs::lua {
namespace {

void* volatile& BinderyBlock() {
    return *reinterpret_cast<void* volatile*>(NFS_AT(bss_0091E0D4));
}

}  // namespace

void* BinderyStorage::Initialize() {
    void* const block = memory::runtime::Allocate(1u);
    BinderyBlock() = block;
    return block;
}

// 0x0060A1D0, 29 bytes. Frees (0x00652B00) the block at 0x0091E0D4 when
// there is one and clears the pointer. Cdecl, no arguments, bare `ret`.
void BinderyStorage::Release() {
    void* const block = BinderyBlock();
    if (block != nullptr) {
        ::nfs::memory::runtime::Release(block);
    }
    BinderyBlock() = nullptr;
}

}  // namespace nfs::lua

NFS_BIND_CODE(0x0060a1d0, nfs::lua::BinderyStorage::Release);
NFS_DIAGNOSTIC_CODE(0x0060a1d0, nfs::lua::BinderyStorage::Release);
NFS_BIND_CODE(0x006040c0, nfs::lua::BinderyStorage::Initialize);
NFS_DIAGNOSTIC_CODE(0x006040c0, nfs::lua::BinderyStorage::Initialize);
