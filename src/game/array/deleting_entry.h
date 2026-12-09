#pragma once

#include "game/array/destroy.h"
#include "game/memory/runtime_memory.h"
#include "game/memory/scalar_deleting_entry.h"

namespace nfs::array {

// Keep one physical deleting entry per native address, even if several
// arrays share their destructor. The caller's flag byte is read afterwards.
template <unsigned EntryAddress, class TableSet>
__attribute__((naked, noipa))
void* NFS_THISCALL DeleteArrayStorage(void*, unsigned) {
    NFS_DELETE_AFTER_OWNED_DESTRUCTION(&Destroy<TableSet>, &memory::runtime::Release);
}

}  // namespace nfs::array
