#pragma once
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/language/language_services.h"

#include "game/frontend/garage/garage_car_selection_screen.h"
#include "core/original.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"
#include <bit>

namespace nfs::str {
unsigned HashFormatted(const char*, ...);
}
namespace nfs::stl {
unsigned NFS_THISCALL RingPositionOf(const void*, const void*);
}
namespace nfs::sweep08 {
void* NFS_THISCALL HashGatedFetch_573c00(void*, unsigned, void*);
}
namespace nfs::frontend {
void* NFS_THISCALL Construct_588120(void*, void*);
void NFS_THISCALL Construct_5881c0(void*, void*, void*);
void* NFS_THISCALL Link_5881f0(void*, void*);
void* FieldOfNamed_591e90(const char*);
void* NFS_THISCALL RecordAt_56dbe0(void*, int);
void* NFS_THISCALL RecordAt_56ecf0(void*, int);
unsigned NFS_THISCALL BothHalves_56f180(void*, unsigned);
bool NFS_THISCALL AnyFree_56ed30(void*);
bool NFS_THISCALL AnyFree_56ed10(void*);
unsigned NFS_THISCALL NameHash_591160(void*);
unsigned NFS_THISCALL MakerLogo_591330(void*);
unsigned NFS_THISCALL SecondaryLogo_591240(void*);
void SetField24_515b90(void*, unsigned);
void NFS_THISCALL Release_590d00(void*, unsigned);

namespace garage_car_detail {
template<class T> volatile T& At(const void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(
        const_cast<unsigned char*>(static_cast<const unsigned char*>(object)) + offset);
}
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
template<class Fn> Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(At<void*>(object, 0), offset);
}
inline volatile GarageCarSelectionScreen* View(GarageCarSelectionScreen* screen) {
    return screen;
}
inline void* Package(GarageCarSelectionScreen* screen) {
    return const_cast<char*>(View(screen)->base.packageName);
}
inline void* Profile() {
    return Global<void*>(NFS_AT(bss_0091CF90));
}
inline void* CarTable() {
    return static_cast<unsigned char*>(At<void*>(Profile(), 0x10)) + 0x414;
}
inline void* Engine() {
    return Global<void*>(NFS_AT(publishedFrontendController));
}
inline unsigned Highlighted(GarageCarSelectionScreen* screen) {
    return At<unsigned>(View(screen)->cars.selected, 0x18);
}
inline void Queue(void* engine, unsigned message, void* package) {
    ScreenEventQueue::QueueWithDefaultCommand(
        reinterpret_cast<const ScreenPackageStack*>(engine), message,
        static_cast<const char*>(static_cast<const void*>(package)), 0);
}
inline void FinishRows(GarageCarSelectionScreen* screen) {
    Slot<void NFS_THISCALL(void*)>(&screen->cars, 8)(&screen->cars);
}
inline int WrappedProduct(int first, int second) {
    return std::bit_cast<int>(static_cast<unsigned>(first) * static_cast<unsigned>(second));
}
} // namespace garage_car_detail
} // namespace nfs::frontend
