#include "game/car/legacy/tirestate.h"

#include "core/hook.h"
#include "game/memory/legacy/memory.h"

namespace nfs::car {
// 0x00745970: native4; flags remain by value across destruction.
// The deleting entry proves the 0xf0 allocation, not the view extent.
__attribute__((force_align_arg_pointer))
void* NFS_THISCALL TireState::Delete(void* storage, unsigned flags) {
    TireState::Destroy(storage);
    if ((flags & 1) != 0 && storage != nullptr) {
        memory::FastMemFree(memory::kFastMem, storage, 0xf0, nullptr);
    }
    return storage;
}
} // namespace nfs::car

NFS_BIND_CODE(0x00745970, nfs::car::TireState::Delete);
NFS_DIAGNOSTIC_CODE(0x00745970, nfs::car::TireState::Delete);
