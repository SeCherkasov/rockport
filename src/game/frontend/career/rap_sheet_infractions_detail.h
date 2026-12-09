#pragma once
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/language/language_services.h"

#include "game/frontend/career/rap_sheet_infractions.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/fill.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"
#include <bit>

namespace nfs::frontend {
void* NFS_THISCALL Construct_588100(void*, unsigned);
void NFS_THISCALL Construct_5881c0(void*, void*, void*);
void* NFS_THISCALL Link_5881f0(void*, void*);
void* NFS_THISCALL FindByName_5b5b70(void*, const char*);
void* NFS_THISCALL FindByName_5b7580(void*, const char*);
void* NFS_THISCALL FindByMatcher(void*, const void*);
int NFS_THISCALL TotalForMask_5903b0(void*, unsigned, unsigned char);
}
namespace nfs::str { unsigned HashFormatted(const char*, ...); }
namespace nfs::frontend::infractions_detail {
template<class T> inline volatile T& At(void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(object) + offset);
}
template<class T> inline volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
inline void* Field(void* object, unsigned offset) { return static_cast<unsigned char*>(object) + offset; }
inline void* Pointer(unsigned word) { return reinterpret_cast<void*>(word); }
inline const char* Text(unsigned address) { return reinterpret_cast<const char*>(address); }
inline void* Engine() { return Global<void*>(NFS_AT(publishedFrontendController)); }
}  // namespace nfs::frontend::infractions_detail
