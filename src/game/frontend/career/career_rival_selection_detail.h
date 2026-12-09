#pragma once
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/career/rival_career_flow.h"
#include "game/frontend/map/marker_record_bank.h"
#include "game/frontend/language/language_services.h"

#include "game/frontend/career/career_rival_selection_screen.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "core/original.h"
#include "core/opaque.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void* NFS_THISCALL ConstructBaseScreen_586290(void*, void*);
void NFS_THISCALL PublishPromptBar_7a77f0(void*);
unsigned char AnySet_576470(unsigned);
void NFS_THISCALL Check_7b3c00(void*, unsigned, unsigned);
void* SelectNodeOfKind1_5251a0(const char*, const void*);
void* NFS_THISCALL LookupName(void*, const char*);
void SelectEntryByKey(void*, const void*, char);
void SelectAttachedByKey_515e90(const char*, const void*);
int NFS_THISCALL IndexOfWidget_7a7580(void*, unsigned);
int NFS_THISCALL SelectedIndex_7a75e0(void*);
unsigned NFS_THISCALL Reserve_576c50(void*, void*, void*);
void* NFS_THISCALL AwardRivalCar_5a41e0(void*, unsigned);

}
namespace nfs::straight { void NFS_THISCALL ClearRun_576bd0(void*); }
namespace nfs::math { unsigned RandomBelow(unsigned); }

namespace nfs::frontend::rival_selection_detail {
template<class T> inline volatile T& At(const void* object, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(const_cast<unsigned char*>(
        static_cast<const unsigned char*>(object)) + offset);
}
inline void* Pointer(unsigned value) { return reinterpret_cast<void*>(value); }
inline void* Engine() { return At<void*>(Pointer(NFS_AT(publishedFrontendController))); }
inline void* Database() { return At<void*>(Pointer(NFS_AT(bss_0091CF90))); }
inline void* RewardRegistry() { return Pointer(::nfs::frontend::CareerMarkerRecordAddress()); }
inline unsigned char* Field(void* object, unsigned offset) {
    return static_cast<unsigned char*>(object) + offset;
}
}  // namespace nfs::frontend::rival_selection_detail
