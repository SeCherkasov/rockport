#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/owned_dialog_session.h"
#pragma once
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/online/personal_rankings_screen.h"
#include "game/frontend/online/personal_rankings_request.h"
#include "game/frontend/manager/manager.h"
#include "game/memory/runtime_memory.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::net {
void* NFS_THISCALL Construct_51a2f0(void*);
}
namespace nfs::sweep13 { void* GetSingleton_796d30(); }
namespace nfs::frontend {
unsigned FindOrFallback(unsigned);

void* ShowOneButton_598970(unsigned package, unsigned name, unsigned kind,
                          unsigned first, unsigned second, unsigned third,
                          unsigned text, ...);
namespace personal_rankings_detail {
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
inline bool IsOverlay() {
    if (Global<unsigned char>(NFS_AT(bss_0091CA87)) != 0) return true;
    return Global<unsigned char>(NFS_AT(bss_0091CA88)) != 0;
}
inline void* Engine() { return Global<void*>(NFS_AT(publishedFrontendController)); }
} // namespace personal_rankings_detail
} // namespace nfs::frontend
