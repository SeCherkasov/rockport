#pragma once

#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/online/account_profile_screen.h"
#include "game/frontend/engine/fengine.h"
#include "game/frontend/settings/option_records.h"
#include "game/memory/runtime_memory.h"
#include "game/string/string.h"
#include "platform/runtime_cleanup.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::sweep52 { void* NFS_THISCALL Construct_5219b0(void*, const char*); }
namespace nfs::frontend {
unsigned NFS_THISCALL AttachSample(void*, void*);
void NFS_THISCALL CopyUpper_56e4a0(void*, const char*);
void* NFS_THISCALL LookupName(void*, const char*);
void* NFS_THISCALL FindByMatcher(void*, const void*);
void SelectAttachedByKey_515e90(const char*, const void*);
unsigned FindOrFallback(unsigned);
int ShowTwoButtons_598d90(unsigned, unsigned, unsigned, unsigned, unsigned,
                         unsigned, unsigned, unsigned, const char*, ...);
void NFS_THISCALL ChangeToNextScreen_533560(void*);
void NFS_THISCALL ChangeToPrevScreen_5335d0(void*);
void ElementCentre_524ee0(void*, float*, float*);
bool PointInBounds_54e760(float, float, void*);

namespace account_profile_detail {
template<class T> inline volatile T& At(const void* object, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(const_cast<unsigned char*>(
        static_cast<const unsigned char*>(object)) + offset);
}
inline void* Pointer(unsigned word) { return reinterpret_cast<void*>(word); }
inline void* World() { return At<void*>(Pointer(NFS_AT(bss_0091CF90))); }
struct __attribute__((may_alias)) EngineOwner { FEngine* engine; };
inline EngineOwner* Engine() { return At<EngineOwner*>(Pointer(NFS_AT(publishedFrontendController))); }
struct __attribute__((may_alias)) NameInputPrefix {
    unsigned char unk_00[0x18c];
    char text[1];
};
static_assert(offsetof(NameInputPrefix, text) == 0x18c);
inline const char* InputText(void* input) {
    return static_cast<NameInputPrefix*>(input)->text;
}
}  // namespace account_profile_detail
}  // namespace nfs::frontend
