#pragma once
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_stack.h"

#include "game/frontend/online/player_search_screen.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/text/fewidestring.h"
#include "game/memory/runtime_memory.h"
#include "game/string/string.h"
#include "platform/runtime_cleanup.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void* NFS_THISCALL LookupName(void*, const char*);
void* NFS_THISCALL FindByMatcher(void*, const void*);
void* NFS_THISCALL Emit_516be0(void*, void*, const char*, int, int);
unsigned FindOrFallback(unsigned);

namespace player_search_detail {
template<class T> inline volatile T& At(const void* object, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(const_cast<unsigned char*>(
        static_cast<const unsigned char*>(object)) + offset);
}
inline void* Pointer(unsigned word) { return reinterpret_cast<void*>(word); }
inline void* Engine() { return At<void*>(Pointer(NFS_AT(publishedFrontendController))); }
inline char* SearchName() { return reinterpret_cast<char*>(NFS_AT(bss_0091CA9C)); }
inline const char* Empty() { return reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)); }
}  // namespace player_search_detail
}  // namespace nfs::frontend
