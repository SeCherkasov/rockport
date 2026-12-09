#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/net/link/network_link_runtime.h"
#include "game/frontend/screens/owned_dialog_session.h"
#pragma once
#include "game/frontend/language/language_services.h"

#include "game/frontend/online/ea_login_screen.h"
#include "core/original.h"
#include "game/memory/runtime_memory.h"
#include "game/string/string.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"

#include "game/net/legacy/onlinemanager.h"
namespace nfs::net {
void* OnceObject_794790();
unsigned NFS_THISCALL SelectionOrNone_78b380(void*);
}
namespace nfs::stl { bool NFS_THISCALL FirstWordSet(const unsigned*); }
namespace nfs::sweep04 { void NFS_THISCALL ReleaseLocked_78fdd0(void*); }
namespace nfs::frontend {

void NFS_THISCALL ChangeToNextScreen_533560(void*);
void GoToMainMenu_533460(const char*);
void NFS_THISCALL StepListPointer_5a5540(void*);
void NFS_THISCALL Push_56e300(void*, void*);
template<unsigned Set, unsigned Clear> void NFS_THISCALL CopyName(void*, const char*);
void* NFS_THISCALL LookupName(void*, const char*);
void* NFS_THISCALL FindByMatcher(void*, const void*);

unsigned FindOrFallback(unsigned);
void MarkSubtree(void*);
int ShowTwoButtons_598d90(unsigned, unsigned, unsigned, unsigned, unsigned, unsigned, unsigned, unsigned, const char*, ...);

namespace ea_login_detail {
template<class T> volatile T& At(const void* pointer, unsigned offset) {
    return *reinterpret_cast<volatile T*>(const_cast<unsigned char*>(static_cast<const unsigned char*>(pointer)) + offset);
}
template<class T> volatile T& Global(unsigned address) { return *reinterpret_cast<volatile T*>(address); }
inline volatile OnlineEALoginScreen* View(OnlineEALoginScreen* screen) { return screen; }
inline void* Engine() { return Global<void*>(NFS_AT(publishedFrontendController)); }
inline void* LoginState() { return Global<void*>(NFS_AT(bss_0091CA68)); }
inline void* Settings() { return Global<void*>(NFS_AT(bss_0091CF90)); }
inline const char* Empty() { return reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)); }
inline void* ProfileNames() { return static_cast<unsigned char*>(Settings()) + 0x134; }
inline const char* Package(OnlineEALoginScreen* screen) { return View(screen)->base.packageName; }
// Only the login manager prefix touched by this screen is named.
struct __attribute__((may_alias)) LoginFlowState {
    unsigned unk_00;
    unsigned selectedAction;
    unsigned char flags_08_11[10];
};
struct __attribute__((may_alias)) ChoiceDatum {
    unsigned char unk_00[0x18];
    unsigned action;
};
static_assert(offsetof(LoginFlowState, selectedAction) == 4);
static_assert(offsetof(LoginFlowState, flags_08_11) == 8);
static_assert(offsetof(ChoiceDatum, action) == 0x18);
} // namespace ea_login_detail
} // namespace nfs::frontend
