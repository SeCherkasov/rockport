#pragma once

#include "game/frontend/garage/state_storage.h"
#include "game/frontend/garage/hud_colour_selection_screen.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/garage/car_render_record_index.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::str {
unsigned Hash(const char*);
unsigned HashFormatted(const char*, ...);
}
namespace nfs::sweep13 {
void* NFS_THISCALL FindOrInsert_7aec00(void*, unsigned);
}
namespace nfs::sweep51 {
void UnLoadCustomHUDPacksAndTextures();
void NFS_THISCALL Insert_7b7a50(void*, void*, void*, void*);
}
namespace nfs::frontend {
void ElementOrigin_514fd0(void*, float*, float*);
void PlaceElementOrigin_524cc0(void*, float, float);
void* NFS_THISCALL RecordAt_56f100(void*, unsigned char);
void* NFS_THISCALL ElementForIndex_56f250(void*, unsigned, unsigned);
void* NFS_THISCALL FindNode_7aeca0(void*, void*);
unsigned char NFS_THISCALL RowMatches_7a4df0(void*, void*);
void NFS_THISCALL RefreshTachByRedline_7b2460(void*);
void* SelectNodeOfKind1_5251a0(const char*, const void*);

namespace hud_colour_detail {
template<class T> volatile T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(
        const_cast<unsigned char*>(static_cast<const unsigned char*>(base)) + offset);
}
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
template<class Fn> Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(At<void*>(object, 0), offset);
}
inline volatile HudColourSelectionScreen* View(HudColourSelectionScreen* screen) {
    return screen;
}
inline void* Package(HudColourSelectionScreen* screen) {
    return const_cast<char*>(View(screen)->parts.menu.base.packageName);
}
inline void* Menu() {
    return reinterpret_cast<void*>(NFS_AT(carCustomizationStorage));
}
inline void* CurrentHud() {
    return Global<void*>(NFS_AT(carCustomizationStorage, 0x1c0));
}
inline void RefreshSlot(HudColourSelectionScreen* screen) {
    Slot<void NFS_THISCALL(void*)>(screen, 0xc)(screen);
}
inline void* Owner(void* link) {
    return link != nullptr ? static_cast<unsigned char*>(link) - 4 : nullptr;
}
inline void SelectWidget(void* widget, unsigned key) {
    ::nfs::frontend::FEObject::SelectScriptByHash(reinterpret_cast<::nfs::frontend::FEObject*>(widget), key, 1);
}
inline void* ResolveCar(unsigned index) {
    void* const collection = Global<void*>(NFS_AT(carCustomizationStorage, 4));
    void* const session = At<void*>(Global<void*>(NFS_AT(bss_0091CF90)), 0x10);
    const unsigned char kind = At<unsigned char>(collection, 0x10);
    void* const record = RecordAt_56f100(
        static_cast<unsigned char*>(session) + 0x414, kind);
    const unsigned recordIndex = FindCarRenderRecordIndex(Global<void*>(NFS_AT(carCustomizationStorage, 4)));
    return ElementForIndex_56f250(record, recordIndex, index);
}
inline unsigned char ColourComponent(void* record, unsigned name) {
    const unsigned key = str::Hash(reinterpret_cast<const char*>(name));
    return CodeAt<unsigned char NFS_THISCALL(void*, unsigned, unsigned)>(
        0x00747ac0u)(record, key, 0);
}
inline unsigned PackColour(void* record) {
    const unsigned red = ColourComponent(record, NFS_AT(rdata_008A15D0));
    const unsigned green = ColourComponent(record, NFS_AT(rdata_008A15C8));
    const unsigned blue = ColourComponent(record, NFS_AT(rdata_008A15C0));
    return ((((0xffffff00u | red) << 8) | green) << 8) | blue;
}
} // namespace hud_colour_detail
} // namespace nfs::frontend
