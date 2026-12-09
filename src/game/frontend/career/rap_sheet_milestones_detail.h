#pragma once
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/widgets/array_scroller.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/legacy/uitrackmapstreamer.h"
#include "game/frontend/language/language_services.h"

#include "game/frontend/career/rap_sheet_milestones.h"
#include "core/hook.h"
#include "core/fill.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/math/original_data/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::frontend {
void* NFS_THISCALL Construct_588120(void*, void*);
void* NFS_THISCALL Link_5881f0(void*, void*);
void* NFS_THISCALL FindByName_5b5b70(void*, const char*);
void* NFS_THISCALL FindByName_5b7580(void*, const char*);
void* NFS_THISCALL LookupName(void*, const char*);
void* NFS_THISCALL FindByMatcher(void*, const void*);
void NFS_THISCALL AddItem_51f3c0(void*, unsigned);
unsigned FindOrFallback(unsigned);
void SetKind1Field24_527ee0(const char*, const void*, unsigned);
unsigned NFS_STDCALL TokenFor_56e090(unsigned);
bool NFS_THISCALL Matches_56dff0(void*, unsigned);
void MarkSubtree(void*);
void ClearSubtree(void*);
void PublishTurn_514e20(void*, float);
void SelectChildByKey_524920(const char*, const void*, const void*, char);
void PublishNames_57e5b0(const char*, const char*);
void* NFS_THISCALL Dispatch_4ae8f0(void*, int);
int IndexOfBit_572ff0(unsigned);
void Dispatch_56c5b0();

void* PostLocalisedRecord_598c00(void*, void*, void*, void*, void*, void*, void*, void*, void*, unsigned, ...);
}
namespace nfs::str {
unsigned HashFormatted(const char*, ...);
int FormatIgnoringSize(char*, int, const char*, ...);
}
namespace nfs::stl { unsigned NFS_THISCALL RingPositionOf(const void*, const void*); }


namespace nfs::sweep07 {
void SelectAndClear(const char*, const void*);
void SelectAndMark(const char*, const void*);
}
namespace nfs::sweep52 { void SetPrompt_525d50(const char*, const char*); }
namespace nfs::sweep08 { void* NFS_THISCALL HashGatedFetch_573c00(void*, unsigned, void*); }
namespace nfs::memory { void* BumpAllocate(unsigned); }
namespace nfs::race {
unsigned NFS_THISCALL ReadWord_5e5640(void*);
unsigned NFS_THISCALL ReadWord_5e5810(void*);
bool NFS_THISCALL ReadViewPlaceAndHeading_5e44d0(void*, unsigned, float*, float*);
}
namespace nfs::frontend::milestones_detail {
template<class T> inline volatile T& At(void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(object) + offset);
}
template<class T> inline volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
inline void* Field(void* object, unsigned offset) { return static_cast<unsigned char*>(object) + offset; }
inline const char* Text(unsigned address) { return reinterpret_cast<const char*>(address); }
inline void* Pointer(unsigned word) { return reinterpret_cast<void*>(word); }
template<class Fn> inline Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(At<void*>(object, 0), offset);
}
inline void* Engine() { return Global<void*>(NFS_AT(publishedFrontendController)); }
inline void* World() { return ::nfs::attrib::GameplayManager::Current(); }
inline void* Profile() { return At<void*>(Global<void*>(NFS_AT(bss_0091CF90)), 0x10); }
inline const char* Localized(unsigned key) { return Text(FindOrFallback(key)); }
inline const char* PromptName() { return Global<const char*>(NFS_AT(data_008F3224)); }
using AskFn = unsigned NFS_THISCALL(void*);
using DropFn = void NFS_THISCALL(void*, unsigned);
using FinishFn = void NFS_THISCALL(void*);
// Existing immediate row accessor: list view and unsigned index, RET4.
inline MilestoneRow* ReadRow(void* list, unsigned index) {
    return static_cast<MilestoneRow*>(static_cast<ArrayScroller*>(list)->DatumAt(std::bit_cast<int>(index)));
}
inline unsigned Count(void* ring, const void* node = nullptr) { return stl::RingPositionOf(ring, node); }
inline void SelectChild(const char* package, unsigned child) {
    SelectChildByKey_524920(package, Pointer(0x99344537u), Pointer(child), 1);
}
}  // namespace nfs::frontend::milestones_detail
