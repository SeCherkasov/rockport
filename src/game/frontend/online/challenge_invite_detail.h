#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/net/parameters/parameter_lookup.h"
#include "game/frontend/screens/owned_dialog_session.h"
#pragma once

#include "game/frontend/online/session_status.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/online/challenge_invite_screen.h"
#include "core/original.h"
#include "game/memory/runtime_memory.h"
#include "game/string/string.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
bool NFS_THISCALL NameExists_516b50(void* self, const char* name);
void SelectAttachedByKey_515e90(const char* name, const void* key);
void SelectChildByKey_524920(const char* screen, const void* key, const void* childKey, char alsoClear);

void* PostLocalisedText_598a60(void* first, void* second, void* third, void* fourth, void* fifth, unsigned hash, ...);
void* PostWithFlag_598bb0(void* first, void* second, void* third, void* fourth, void* fifth, void* sixth, void* seventh, void* eighth, void* ninth, void* tenth, ...);
void* SingletonAt9b4c08();
}  // namespace nfs::frontend
namespace nfs::net {
void DropCallback_837090(void*);
void NFS_THISCALL ReleaseLocked_78c640(void* self);
void* NFS_THISCALL LockedElementAt_7908d0(void* self, int index);
}  // namespace nfs::net
namespace nfs::stl {
unsigned NFS_THISCALL RingPositionOf(const void* self, const void* node);
}  // namespace nfs::stl
namespace nfs::str {
int Compare(const char* left, const char* right);
int FormatIgnoringSize(char* destination, int , const char* format, ...);
}  // namespace nfs::str
namespace nfs::sweep04 {
void* GetSingleton_79a9e0();
}  // namespace nfs::sweep04
namespace nfs::sweep13 {
void* GetSingleton_79bac0();
}  // namespace nfs::sweep13
namespace nfs::sweep17 {
int SendMessage_838360(void* self, void* key, unsigned kind, void* done, void* context);
}  // namespace nfs::sweep17

namespace nfs::frontend {
void* NFS_THISCALL LookupName(void*,const char*);
void* NFS_THISCALL FindByMatcher(void*,const void*);
unsigned FindOrFallback(unsigned key);

bool HasString_56bc00(unsigned);
namespace challenge_invite_detail {
template<class T> volatile T& At(const void* p,unsigned offset) {
    return *reinterpret_cast<volatile T*>(const_cast<unsigned char*>(static_cast<const unsigned char*>(p))+offset);
}
template<class T> volatile T& Global(unsigned address) { return *reinterpret_cast<volatile T*>(address); }
inline const char* Text(unsigned key) { return reinterpret_cast<const char*>(FindOrFallback(key)); }
inline void* Engine() { return Global<void*>(NFS_AT(publishedFrontendController)); }
inline void* Session() { return Global<void*>(NFS_AT(bss_0091CACC)); }
inline const char* Empty() { return reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)); }
inline void Emit(unsigned key,const char* package,int position) {
    ScreenEventQueue::QueueForName(
        reinterpret_cast<const ScreenPackageStack*>(Engine()), reinterpret_cast<void*>(key), package,
        position, 0xff);
}
inline void Select(const char* package,unsigned key,unsigned child) {
    SelectChildByKey_524920(package,reinterpret_cast<const void*>(key),reinterpret_cast<const void*>(child),1);
}
inline void ToggleInvitations() { ::nfs::frontend::session_status::SetBit(1,0); }
inline void* Package(const volatile OnlineChallengeInviteScreen* screen) { return const_cast<char*>(screen->base.packageName); }
} // namespace challenge_invite_detail
} // namespace nfs::frontend
