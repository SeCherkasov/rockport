#pragma once
#include "game/frontend/garage/state_storage.h"
#include "game/frontend/language/language_services.h"

#include "game/frontend/garage/part_style_selection_screen.h"
#include "core/original.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::str {
unsigned Hash(const char*);
}
namespace nfs::frontend {
void SetTagged_515bb0(void*, unsigned);
void MarkSubtree(void*);
int NFS_THISCALL HasAttribute_747a50(void*, unsigned);
void* NFS_THISCALL FindNode_7aeca0(void*, void*);

namespace part_style_detail {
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
inline volatile PartStyleSelectionScreen* View(PartStyleSelectionScreen* screen) {
    return screen;
}
inline void* Menu() {
    return reinterpret_cast<void*>(NFS_AT(carCustomizationStorage));
}
inline void* Package(PartStyleSelectionScreen* screen) {
    return const_cast<char*>(View(screen)->parts.menu.base.packageName);
}
inline void RefreshSlot(PartStyleSelectionScreen* screen) {
    Slot<void NFS_THISCALL(void*)>(screen, 0xc)(screen);
}
inline volatile int& Position(PartStyleSelectionScreen* screen) {
    const unsigned index = static_cast<unsigned>(View(screen)->style);
    return At<int>(screen, 0x1c0u + index * 4u);
}
struct __attribute__((may_alias)) CandidateLink {
    CandidateLink* next;
    CandidateLink* previous;
};
} // namespace part_style_detail
} // namespace nfs::frontend
