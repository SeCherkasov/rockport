#pragma once
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/language/language_services.h"

#include "game/frontend/customization/customization_mode_screen.h"
#include "game/frontend/widgets/icon_panel_item.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::frontend {
unsigned char ButtonByte_571e80(const char*);
void NFS_THISCALL ShowRide_5a3b60(void*);
}
namespace nfs::frontend::customization_mode_detail {
template<class T> inline volatile T& At(const void* object, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(const_cast<unsigned char*>(
        static_cast<const unsigned char*>(object)) + offset);
}
inline void* Pointer(unsigned word) { return reinterpret_cast<void*>(word); }
inline void* World() { return At<void*>(Pointer(NFS_AT(bss_0091CF90))); }
inline void* Engine() { return At<void*>(Pointer(NFS_AT(publishedFrontendController))); }
}  // namespace nfs::frontend::customization_mode_detail
