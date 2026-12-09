#include "game/memory/runtime_memory.h"
#include "game/frontend/garage/customization_cart_detail.h"

namespace nfs::frontend {
using namespace customization_cart;

void CarCustomizeManager::ReleaseAttachedPreview() {
    void* const player = Global<void*>(NFS_AT(bss_0091CF90));
    At<unsigned>(player, 0x12C) = At<unsigned>(player, 0x12C) & ~0x20u;
    unsigned slot = NFS_AT(bss_009B9E3C);
    const unsigned end = slot + sizeof(copy::Bss_009B9E3C);
    do {
        ::nfs::memory::runtime::Release(Global<void*>(slot));
        Global<void*>(slot) = nullptr;
        slot += 4u;
    } while (static_cast<int>(slot) < static_cast<int>(end));
    void* const attached = View(this)->field_1c0;
    if (attached != nullptr) {
        DeleteCarrier(attached);
    }
    View(this)->field_1c0 = nullptr;
    Global<unsigned char>(NFS_AT(bss_009B9E8C)) = 0;
}
} // namespace nfs::frontend
