#pragma once
#include "game/frontend/garage/state_storage.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/garage/car_render_record_index.h"
#include "game/frontend/garage/paint_selection_screen.h"
#include "core/original.h"
#include "game/memory/runtime_memory.h"
#include "game/string/string.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::frontend {
void SetTagged_515bb0(void*,unsigned);
namespace paint_selection_detail {
template<class T> volatile T& At(const void* base,unsigned offset) {
    return *reinterpret_cast<volatile T*>(const_cast<unsigned char*>(static_cast<const unsigned char*>(base))+offset);
}
template<class T> volatile T& Global(unsigned address) { return *reinterpret_cast<volatile T*>(address); }
template<class Fn> Fn* Slot(void* object,unsigned offset) {
    void* const table=At<void*>(object,0);
    return At<Fn*>(table,offset);
}
inline volatile PaintSelectionScreen* View(PaintSelectionScreen* screen) { return screen; }
inline void* Package(PaintSelectionScreen* screen) { return const_cast<char*>(View(screen)->parts.menu.base.packageName); }
inline void* Menu() { return reinterpret_cast<void*>(NFS_AT(carCustomizationStorage)); }
inline void* Car() { return Global<void*>(NFS_AT(carCustomizationStorage,4)); }
inline void* Profile() { return Global<void*>(NFS_AT(bss_0091CF90)); }
inline unsigned ReadAttribute(void* part,unsigned key) {
    return CodeAt<unsigned NFS_THISCALL(void*,unsigned,unsigned)>(0x00747ae0u)(part,key,0);
}
inline void* SelectedRow(PaintSelectionScreen* screen) {
    return Slot<void* NFS_THISCALL(void*)>(screen,0x14)(screen);
}
inline void RefreshSlot(PaintSelectionScreen* screen) {
    Slot<void NFS_THISCALL(void*)>(screen,0xc)(screen);
}
inline PaintOption* Option(PaintRingLink* link) {
    return link!=nullptr ? reinterpret_cast<PaintOption*>(reinterpret_cast<unsigned char*>(link)-4) : nullptr;
}
inline PaintOption* UnlinkFirst(PaintRingLink& head) {
    auto* const link=At<PaintRingLink*>(&head,0);
    auto* const next=At<PaintRingLink*>(link,0);
    auto* const previous=At<PaintRingLink*>(link,4);
    At<PaintRingLink*>(previous,0)=next;
    At<PaintRingLink*>(next,4)=previous;
    return reinterpret_cast<PaintOption*>(reinterpret_cast<unsigned char*>(link)-4);
}
inline void DeleteOption(PaintOption* option) {
    if (option!=nullptr) Slot<void NFS_THISCALL(void*,unsigned)>(option,0)(option,1);
}
inline void AppendOption(PaintSelectionScreen* screen,PaintOption* option,unsigned name,void* swatch,unsigned extra) {
    AddItem_7b1740(screen,reinterpret_cast<unsigned>(option),0x697b4ad4u,
                  reinterpret_cast<void*>(name),nullptr,reinterpret_cast<unsigned>(swatch),extra);
}
}
using namespace paint_selection_detail;
} // namespace nfs::frontend
namespace nfs::sweep51 { unsigned NFS_THISCALL Slot_7a7030(void*); }
