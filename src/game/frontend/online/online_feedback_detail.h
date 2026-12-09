#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/owned_dialog_session.h"
#pragma once
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/online/online_feedback_screen.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"
namespace nfs::frontend {
unsigned FindOrFallback(unsigned);
void NFS_THISCALL SelectInEveryChild_586760(void*, const void*);
void SelectChildByKey_524920(const char*, const void*, const void*, char);
void* NFS_THISCALL LookupName(void*, const char*);
void* NFS_THISCALL FindByMatcher(void*, const void*);

void NFS_THISCALL StepListPointer_5a5540(void*);

void* ShowOneButton_598970(unsigned, unsigned, unsigned, unsigned, unsigned, unsigned, unsigned, ...);
bool PointInBounds_54e760(float, float, void*);
}
namespace nfs::sweep13 { void* GetSingleton_796d30(); }
namespace nfs::frontend::feedback_detail {
template<class T> volatile T& Global(unsigned address) { return *reinterpret_cast<volatile T*>(address); }
inline const void* Key(unsigned value) { return reinterpret_cast<const void*>(value); }
inline void* Engine() { return Global<void*>(NFS_AT(publishedFrontendController)); }
inline const char* Package(OnlineFeedbackScreen* screen) { return static_cast<volatile OnlineFeedbackScreen*>(screen)->base.packageName; }
inline const char* Text(unsigned key) { return reinterpret_cast<const char*>(FindOrFallback(key)); }
inline unsigned TitleKey(unsigned row) { return Global<unsigned>(NFS_AT(data_008F3320) + 4u * row); }
inline const char* Recipient() { return reinterpret_cast<const char*>(NFS_AT(bss_0091C39C)); }
inline const char* Empty() { return reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)); }
enum Message : unsigned {
    Submit = 0x0c407210u, SubmitAlternative = 0x406415e3u,
    ReportCompleted = 0x4b52b8a1u, ShowResult = 0x0226ec1fu,
    CloseResult = 0x34dc1becu, MouseSubmit = 0x911ab364u,
    PreviousChoice = 0x72619778u, NextChoice = 0x911c0a4bu,
    SelectionChanged = 0x9803f6e2u, ArmReturn = 0xe1fde1d1u,
    Return = 0xc98356bau, AllowWhileLocked = 0x35f8620bu
};
} // namespace nfs::frontend::feedback_detail
