#pragma once
#include "game/frontend/language/language_services.h"
#include "game/frontend/map/world_map_screen.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"
namespace nfs::frontend {
void MarkSubtree(void*);
void ClearSubtree(void*);
void* NFS_THISCALL LookupName(void*,const char*);
void* NFS_THISCALL FindByMatcher(void*,const void*);
void NFS_THISCALL AddCops_531060(void*);
void NFS_THISCALL PublishRangeToTarget_531760(void*);
void NFS_THISCALL RefreshIcon_5316a0(void*);
void SelectChildByKey_524920(const char*,const void*,const void*,char);
int NFS_THISCALL GatherVisibleIcons_5e4940(void*,void**,void*);
void NFS_THISCALL AddPlayerCar_530f40(void*);
void NFS_THISCALL AddIcon_5315a0(void*, unsigned, unsigned, void*);
int NFS_THISCALL WorldMap_AddMapItemOption(void*, unsigned, unsigned);
void NFS_THISCALL ShowMatching_51fa50(void*, int, unsigned char);
void SetLastButton_571eb0(const char*, unsigned char);
namespace world_map_detail {
template<class T> volatile T& At(const void* object,unsigned offset) { return *reinterpret_cast<volatile T*>(const_cast<unsigned char*>(static_cast<const unsigned char*>(object))+offset); }
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
template<class Fn> Fn* Slot(void* object,unsigned offset) { return At<Fn*>(*static_cast<void**>(object),offset); }
inline volatile WorldMapScreen* View(WorldMapScreen* screen) { return screen; }
inline const char* Package(WorldMapScreen* screen) { return static_cast<const char*>(View(screen)->menu.package); }
void StartMapEvent();
}
using namespace world_map_detail;
} // namespace nfs::frontend
namespace nfs::str { unsigned HashFormatted(const char*,...); }
