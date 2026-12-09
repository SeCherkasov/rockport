#pragma once
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/language/language_services.h"

#include "game/frontend/career/rap_sheet_rankings.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/fill.h"
#include "game/attrib/instances/attrib.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/math/original_data/objects.h"
#include "core/original_data/unreferenced/objects.h"
#include <bit>

namespace nfs { unsigned HashString(const char*); }
namespace nfs::frontend {
void* NFS_THISCALL Construct_588100(void*, unsigned);
void NFS_THISCALL Construct_5881c0(void*, void*, void*);
void* NFS_THISCALL Link_5881f0(void*, void*);
void* NFS_THISCALL FindByName_5b5b70(void*, const char*);
void* NFS_THISCALL FindByName_5b7580(void*, const char*);
void* NFS_THISCALL FindByMatcher(void*, const void*);
unsigned GetFECarNameHashFromFEKey(void*);
}
namespace nfs::attrib {
int NFS_THISCALL PursuitLevelOfStat_5a3c30(void*, int, unsigned char);
unsigned NFS_THISCALL CareerPursuitScores_GetValue(void*, unsigned);
void NFS_THISCALL HandleRelease(CollectionHandle*);
void* DefaultValuePtr(unsigned);
void* NFS_THISCALL GetValuePtr(void*, unsigned, int);
}
namespace nfs::str { unsigned HashFormatted(const char*, ...); }
namespace nfs::stl { unsigned NFS_THISCALL RingPositionOf(const void*, const void*); }
namespace nfs::frontend::rankings_detail {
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
inline unsigned char LifetimeMode() { return Global<unsigned char>(NFS_AT(bss_0091CA35)); }
inline void ReleasePlacement(void* block) {
    // Existing native placement-delete boundary, not a new allocation policy.
    ::nfs::memory::runtime::Release(block);
}
}  // namespace nfs::frontend::rankings_detail
