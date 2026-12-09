#pragma once
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/language/language_services.h"

#include "game/frontend/career/career_session_screen.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/original_data/objects.h"
#include "game/runtime/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::frontend {
unsigned char ButtonByte_571e80(const char*);
void* NFS_THISCALL LookupName(void*, const char*);
void* NFS_THISCALL FindByMatcher(void*, const void*);
void MarkSubtree(void*);
void NFS_THISCALL ShowRide_5a3b60(void*);
namespace career_session_detail {
template<class T> volatile T& At(void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(object) + offset);
}
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
inline void* Pointer(unsigned value) { return reinterpret_cast<void*>(value); }
inline const char* Text(unsigned value) { return reinterpret_cast<const char*>(value); }
inline void* World() { return Global<void*>(NFS_AT(bss_0091CF90)); }
inline void* Profile() { return At<void*>(World(), 0x10); }
inline void* Engine() { return Global<void*>(NFS_AT(publishedFrontendController)); }
inline const char* Package(CareerSessionScreen* screen) {
    return static_cast<volatile CareerSessionScreen*>(screen)->menu.base.packageName;
}
}
}  // namespace nfs::frontend
namespace nfs::str { unsigned HashUpperUnsigned(const char*); }
