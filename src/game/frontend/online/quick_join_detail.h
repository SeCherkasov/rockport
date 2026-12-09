#pragma once
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/online/quick_join_screen.h"
#include "core/original.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::net { void NFS_THISCALL TearDownPeerSession_79e610(void*, int); }
namespace nfs::frontend {
unsigned char ButtonByte_571e80(const char*);
void NFS_THISCALL SetIfZero_7412a0(void*);

unsigned FindOrFallback(unsigned);
void* PostWithFlag_598bb0(void*, void*, void*, void*, void*, void*, void*, void*, void*, void*, ...);
namespace quick_join_detail {
template<class T> volatile T& At(void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(object) + offset);
}
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
// Borrowed profile prefix: only the join permission and transition word are used.
struct __attribute__((may_alias)) ProfileJoinState {
    unsigned char unk_000[0x12c];
    unsigned permissions;
    unsigned char unk_130[0x50];
    unsigned transition;
};
static_assert(offsetof(ProfileJoinState, permissions) == 0x12c);
static_assert(offsetof(ProfileJoinState, transition) == 0x180);
inline volatile OnlineQuickJoinScreen* View(OnlineQuickJoinScreen* screen) { return screen; }
inline const char* Package(OnlineQuickJoinScreen* screen) { return View(screen)->menu.base.packageName; }
inline void* Engine() { return Global<void*>(NFS_AT(publishedFrontendController)); }
inline volatile ProfileJoinState* Profile() { return Global<ProfileJoinState*>(NFS_AT(bss_0091CF90)); }
inline void* Pointer(unsigned word) { return reinterpret_cast<void*>(word); }
inline unsigned char* Bytes(unsigned word) { return reinterpret_cast<unsigned char*>(word); }
}  // namespace quick_join_detail
}  // namespace nfs::frontend
