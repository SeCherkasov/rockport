#pragma once
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/career/rival_career_flow.h"
#include "game/frontend/screens/screen_stack.h"

#include "game/frontend/career/rap_sheet_rival_bio.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::frontend {
void* NFS_THISCALL LookupName(void*, const char*);
void* NFS_THISCALL FindByMatcher(void*, const void*);

void* QueueGarage_7a2920();
namespace rival_bio_detail {
template<class T> volatile T& At(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(base) + offset);
}
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
inline void* World() { return Global<void*>(NFS_AT(bss_0091CF90)); }
inline void* Engine() { return Global<void*>(NFS_AT(publishedFrontendController)); }
inline unsigned CurrentBin() { return At<unsigned char>(At<void*>(World(), 0x10), 0xb0); }
inline volatile unsigned& RivalIndex() { return Global<unsigned>(NFS_AT(bss_0091CA3C)); }
inline bool CareerFlowActive() { return (At<unsigned>(World(), 0x12c) & 0x20000u) != 0; }
inline volatile RapSheetRivalBioScreen& Fields(RapSheetRivalBioScreen* screen) { return *screen; }
inline const char* Text(unsigned address) { return reinterpret_cast<const char*>(address); }
}
}  // namespace nfs::frontend
namespace nfs::memory { void* BumpAllocate(unsigned); }
namespace nfs::sweep26 { void NFS_THISCALL Register_52fa50(void*); }
namespace nfs::str { int FormatIgnoringSize(char*, int, const char*, ...); }

namespace nfs::message { void* NFS_THISCALL Construct_62c2d0(void*, unsigned); }
