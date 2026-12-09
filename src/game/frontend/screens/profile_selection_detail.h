#pragma once
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_stack.h"

#include "game/frontend/screens/profile_selection_screen.h"
#include "game/frontend/types/fe_color_channels.h"
#include "game/frontend/widgets/feobject.h"
#include "game/memory/runtime_memory.h"
#include "game/string/string.h"
#include "platform/runtime_cleanup.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
unsigned FindOrFallback(unsigned);
void* NFS_THISCALL LookupName(void*, const char*);
void* NFS_THISCALL FindByMatcher(void*, const void*);
void MarkSubtree(void*);
void ClearSubtree(void*);
unsigned char ButtonByte_571e80(const char*);
void NFS_THISCALL ShowRide_5a3b60(void*);

namespace profile_selection_detail {
template<class T> inline volatile T& At(const void* object, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(const_cast<unsigned char*>(
        static_cast<const unsigned char*>(object)) + offset);
}
inline void* Pointer(unsigned word) { return reinterpret_cast<void*>(word); }
inline void* Engine() { return At<void*>(Pointer(NFS_AT(publishedFrontendController))); }
inline void* ProfileManager() { return At<void*>(Pointer(NFS_AT(bss_0091CF90))); }
inline unsigned Table() { return NFS_AT(rdata_0089EA94); }
inline void* FindGroup(const char* package, unsigned hash) {
    if (package == nullptr) {
        return nullptr;
    }
    void* const owner = LookupName(Engine(), package);
    return owner == nullptr ? nullptr : FindByMatcher(owner, Pointer(hash));
}
}  // namespace profile_selection_detail
}  // namespace nfs::frontend
