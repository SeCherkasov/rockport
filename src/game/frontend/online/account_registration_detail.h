#pragma once

#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/online/account_registration_screen.h"
#include "game/frontend/engine/fengine.h"
#include "game/frontend/widgets/fe_toggle_widget.h"
#include "game/memory/runtime_memory.h"
#include "game/string/string.h"
#include "platform/runtime_cleanup.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
// Exact accepted source targets for this screen's lookup and dialog stages.
unsigned char NFS_THISCALL NameMatches_516b90(void*, const char*);
void* NFS_THISCALL LookupName(void*, const char*);
void* NFS_THISCALL FindByMatcher(void*, const void*);
void SelectAttachedByKey_515e90(const char*, const void*);
unsigned FindOrFallback(unsigned);
int IsAsciiDigit_5afad0(char);
void* ShowOneButton_598a30(unsigned, unsigned, unsigned, unsigned,
                         unsigned, unsigned, ...);
void* ShowOneButton_598970(unsigned, unsigned, unsigned, unsigned,
                         unsigned, unsigned, unsigned, ...);
void* PostText_598700(unsigned, unsigned, unsigned, unsigned, ...);
unsigned NFS_THISCALL ClearWithHandle(void*);
void* NFS_THISCALL ConstructHudPanel_589600(void*, void*, const char*, void*, unsigned char);
unsigned NFS_THISCALL AttachSample(void*, void*);
void* NFS_THISCALL Construct_5214c0(void*, unsigned);
int NFS_THISCALL Validate_512a90(void*);
bool CheckAtAndDot_512ae0(const char*);
void* NFS_THISCALL ItemAt_588280(void*, unsigned);
void ShowTerms_796520();
void NFS_THISCALL ChangeToNextScreen_533560(void*);
void NFS_THISCALL ChangeToPrevScreen_5335d0(void*);
void ElementCentre_524ee0(void*, float*, float*);
bool PointInBounds_54e760(float, float, void*);

namespace account_registration_detail {
template<class T> inline volatile T& At(const void* object, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(const_cast<unsigned char*>(
        static_cast<const unsigned char*>(object)) + offset);
}
inline void* Pointer(unsigned word) { return reinterpret_cast<void*>(word); }
inline const char* Text(unsigned word) { return reinterpret_cast<const char*>(word); }
struct __attribute__((may_alias)) EnteredFields {
    char userName[0x40];
    char password[0x20];
    char repeatedPassword[0x20];
    char email[0x40];
};
struct __attribute__((may_alias)) AccountSettings {
    unsigned char unk_00[0x3c];
    EnteredFields entered;
};
static_assert(offsetof(EnteredFields, password) == 0x40);
static_assert(offsetof(EnteredFields, repeatedPassword) == 0x60);
static_assert(offsetof(EnteredFields, email) == 0x80);
static_assert(offsetof(AccountSettings, entered) == 0x3c);
inline AccountSettings* Settings() {
    return At<AccountSettings*>(Pointer(NFS_AT(bss_0091CA68)));
}
inline EnteredFields* Fields() { return &Settings()->entered; }
inline void* World() { return At<void*>(Pointer(NFS_AT(bss_0091CF90))); }
struct __attribute__((may_alias)) EngineOwner { FEngine* engine; };
inline EngineOwner* Engine() { return At<EngineOwner*>(Pointer(NFS_AT(publishedFrontendController))); }
void BroadcastChanged(EngineOwner* heldOwner);
}  // namespace account_registration_detail
}  // namespace nfs::frontend
