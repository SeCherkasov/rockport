#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/time/published_clock_ticks.h"
#include "game/net/link/network_link_runtime.h"
#include "game/frontend/screens/owned_dialog_session.h"
#pragma once
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/online/lan_server_selection_screen.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/original.h"
#include "core/opaque.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"
namespace nfs::frontend {
void NFS_THISCALL BuildOptionRows_558b20(void*);

void NFS_THISCALL CopyToGlobal_56e480(void*, const char*);
void NFS_THISCALL StepListPointer_5a5540(void*);
void NFS_THISCALL DispatchEdgeCode_5a8cb0(void*);
unsigned char NFS_THISCALL ScrollNext_5a8c50(void*);
int NFS_THISCALL HasValue_466bf0(const void*);
bool NFS_THISCALL NameExists_516b50(void*, const char*);
}
namespace nfs::sweep48 { void NFS_THISCALL AddEntry_54e490(void*, void*); }
namespace nfs::str { unsigned HashUpperUnsigned(const char*); }
namespace nfs::frontend::lan_server_detail {
template<class T> volatile T& At(void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(object) + offset);
}
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
inline void* Settings() { return Global<void*>(NFS_AT(bss_0091CF90)); }
inline void* Engine() { return Global<void*>(NFS_AT(publishedFrontendController)); }
inline const char* Text(unsigned address) { return reinterpret_cast<const char*>(address); }
inline long double WideTicks() {
    return static_cast<long double>(Global<int>(NFS_AT(publishedWallClockTicks))) *
        Global<float>(NFS_AT(sharedQuarterMillisecond));
}
inline int ToDeadline(long double seconds) {
    return math::IntegerConversion::ToInt32(seconds *
        Global<float>(NFS_AT(sharedFloat4000)) + Global<float>(NFS_AT(sharedGeneralHalf)));
}
inline const char* SelectedName(SliderRowList* rows) {
    return CodeAt<const char* NFS_THISCALL(void*)>(0x00586d90u)(rows);
}
inline void SetMode(int mode) {
    CodeAt<void NFS_THISCALL(void*, int)>(0x0056e300u)(
        static_cast<unsigned char*>(Settings()) + 0x134, mode);
}
} // namespace nfs::frontend::lan_server_detail
