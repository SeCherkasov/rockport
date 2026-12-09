#pragma once
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_stack.h"

#include "game/frontend/online/online_connection_flow.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void* NFS_THISCALL FindByName_520260(void*, const char*);
void* NFS_THISCALL MemberFor_56e320(void*);
void* NFS_THISCALL MemberFor_56e360(void*);
}
namespace nfs::str { char* CopyN(char*, const char*, unsigned); }

namespace nfs::frontend::connection_flow_detail {
template<class T> T& Cell(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
inline void* Engine() { return Cell<void* volatile>(NFS_AT(publishedFrontendController)); }
inline void* Names() {
    return static_cast<unsigned char*>(Cell<void* volatile>(NFS_AT(bss_0091CF90))) + 0x134;
}
inline volatile OnlineConnectionFlow* View(OnlineConnectionFlow* flow) { return flow; }
inline OnlineConnectionStage* Anchor(OnlineConnectionFlow* flow) {
    return reinterpret_cast<OnlineConnectionStage*>(&flow->stages);
}
} // namespace nfs::frontend::connection_flow_detail
