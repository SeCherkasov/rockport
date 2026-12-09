#pragma once

#include "game/frontend/garage/state_storage.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/garage/rim_selection_screen.h"
#include "game/frontend/garage/carcustomizemanager.h"
#include "game/frontend/garage/car_render_record_index.h"
#include "core/original.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::frontend {
void SetTagged_515bb0(void*, unsigned);
void MarkSubtree(void*);
}

namespace nfs::memory {
int Format_4647e0(char*, int, const char*, ...);
}

namespace nfs::frontend::rim_selection_detail {

template<class T> volatile T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(
        const_cast<unsigned char*>(static_cast<const unsigned char*>(base)) + offset);
}

template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}

template<class Fn> Fn* Slot(void* object, unsigned offset) {
    void* const table = At<void*>(object, 0);
    return At<Fn*>(table, offset);
}

inline volatile RimSelectionScreen* View(RimSelectionScreen* screen) {
    return screen;
}

inline void* Package(RimSelectionScreen* screen) {
    return const_cast<char*>(View(screen)->parts.menu.base.packageName);
}

inline void* Menu() {
    return reinterpret_cast<void*>(NFS_AT(carCustomizationStorage));
}

inline void* Engine() {
    return Global<void*>(NFS_AT(publishedFrontendController));
}

inline void* Scroller(RimSelectionScreen* screen) {
    return reinterpret_cast<unsigned char*>(screen) + 0x2c;
}

inline int WrappedAdd(int value, unsigned increment) {
    return __builtin_bit_cast(int, static_cast<unsigned>(value) + increment);
}

inline int DiameterAttribute(void* record) {
    const unsigned value = CodeAt<unsigned NFS_THISCALL(void*, unsigned, int)>(
        0x00747ac0u)(record, 0xeb0101e2u, 0);
    return static_cast<signed char>(value);
}

inline void* InstalledRim() {
    return CarCustomizeManager::InstalledPart(0x42u);
}

inline int CarDiameterBound(unsigned offset) {
    void* const car = Global<void*>(NFS_AT(carCustomizationStorage, 4));
    const int rank = FindCarRenderRecordIndex(car);
    const unsigned address = static_cast<unsigned>(rank) * 0xd0u +
        Global<unsigned>(NFS_AT(bss_009B09D8));
    if (address == 0)
        return 0;
    return *reinterpret_cast<const volatile signed char*>(address + offset);
}

inline void RefreshSelection(RimSelectionScreen* screen) {
    Slot<void NFS_THISCALL(void*)>(screen, 0xc)(screen);
}

} // namespace nfs::frontend::rim_selection_detail
