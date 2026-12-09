#pragma once

#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/save/memory_card_dialog_screen.h"

#include "game/frontend/save/memory_card_keyboard_screen.h"
#include "game/frontend/save/memory_card_boot_screen.h"
#include "game/frontend/flow/boot_flow_manager.h"
#include "game/save/storage_interface.h"
#include "game/memory/runtime_memory.h"
#include "game/string/string.h"
#include "platform/runtime_cleanup.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void NFS_THISCALL Destroy_54f7d0(void*);


namespace memory_card_boot_detail {
template<class T> inline volatile T& At(const void* object, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(const_cast<unsigned char*>(
        static_cast<const unsigned char*>(object)) + offset);
}
inline void* Pointer(unsigned word) { return reinterpret_cast<void*>(word); }
inline void* ScreenList() { return At<void*>(Pointer(NFS_AT(bss_0091CB20))); }
inline void* Engine() { return At<void*>(Pointer(NFS_AT(publishedFrontendController))); }
inline unsigned Table() { return NFS_AT(rdata_0089ED8C, 0x14); }
inline save::StorageInterface* Storage(void* screens) {
    return At<save::StorageInterface*>(screens, 0xc8);
}
constexpr unsigned kResetStorage = 0x35f8620b;
constexpr unsigned kEnterStorage = 0x461a18ee;
constexpr unsigned kLeaveStorage = 0x8867412d;
constexpr unsigned kShowInitialized = 0xc0f2ae7c;
}  // namespace memory_card_boot_detail
}  // namespace nfs::frontend
