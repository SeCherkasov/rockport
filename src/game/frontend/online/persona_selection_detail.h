#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/screens/owned_dialog_session.h"
#pragma once
#include "game/frontend/language/language_services.h"

#include "game/frontend/online/persona_selection_screen.h"
#include "game/memory/runtime_memory.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/runtime/original_data/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::frontend {

void NFS_THISCALL ChangeToNextScreen_533560(void* state);
void NFS_THISCALL ChangeToPrevScreen_5335d0(void* state);

void* NFS_THISCALL LookupName(void*, const char*);
void* NFS_THISCALL FindByMatcher(void*, const void*);
void* PostWithFlag_598bb0(void*, void*, void*, void*, void*, void*, void*, void*, void*, void*, ...);
void* ShowOneButton_598970(unsigned, unsigned, unsigned, unsigned, unsigned, unsigned, unsigned, ...);
unsigned FindOrFallback(unsigned key);
unsigned NFS_THISCALL AttachSample(void* menu, void* option);
void* NFS_THISCALL ItemAt_588280(void* menu, unsigned index);
template<unsigned Offset, unsigned Count> void NFS_THISCALL CopyName(void*, const char*);
namespace persona_detail {
template<class T> volatile T& At(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(base) + offset);
}
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
// Borrowed row prefix; its label, active byte and table are owned by the row provider.
struct __attribute__((may_alias)) PersonaRow {
    unsigned table;
    unsigned char unk_04[0x48];
    char name[0x9b];
    unsigned char unk_e7[0xa5];
    unsigned char existing;
};
struct __attribute__((may_alias)) PersonaDirectory {
    char names[4][0x20];
    int count;

    static PersonaDirectory* Borrow(void* session) {
        return reinterpret_cast<PersonaDirectory*>(static_cast<unsigned char*>(session) + 4);
    }
};
static_assert(offsetof(PersonaRow, name) == 0x4c);
static_assert(offsetof(PersonaRow, existing) == 0x18c);
static_assert(offsetof(PersonaDirectory, count) == 0x80);
inline volatile PersonaSelectionScreen* View(PersonaSelectionScreen* screen) { return screen; }
inline PersonaRow* Selected(PersonaSelectionScreen* screen) {
    return static_cast<PersonaRow*>(View(screen)->menu.selectedItem);
}
inline const char* Package(PersonaSelectionScreen* screen) {
    return static_cast<const char*>(View(screen)->menu.package);
}
inline void* Settings() { return static_cast<unsigned char*>(Global<void*>(NFS_AT(bss_0091CF90))) + 0x134; }
inline void* LoginState() { return Global<void*>(NFS_AT(bss_0091CA68)); }
inline void* Engine() { return Global<void*>(NFS_AT(publishedFrontendController)); }
inline void* Pointer(unsigned word) { return reinterpret_cast<void*>(word); }
inline const char* Text(unsigned word) { return reinterpret_cast<const char*>(word); }
inline const char* Empty() { return Text(NFS_AT(sharedZeroSentinel)); }
inline void Emit(unsigned key, const char* package, int argument) {
    ScreenEventQueue::QueueForName(
        reinterpret_cast<const ScreenPackageStack*>(Engine()), Pointer(key), package, argument, 0xff);
}
void ResetName(PersonaRow* persona);
void ClearCurrentChild(void* entry, unsigned key);
void PostFailure(const char* heldPackage, unsigned key);
}  // namespace persona_detail
}  // namespace nfs::frontend
namespace nfs::net {
void* OnceObject_7939a0();
void* OnceObject_794790();
void* NFS_THISCALL Load_78b3f0(void* session);
int NFS_THISCALL QueuePersona_798f10(char*, const char*, int, int);
}
namespace nfs::sweep07 {
void SelectAndClear(const char*, const void*);
void SelectAndMark(const char*, const void*);
}
namespace nfs::sweep52 {
void NFS_THISCALL Apply_534210(void*, const char*);
void* NFS_THISCALL Construct_520430(void*, char, void*, const char*, unsigned);
}
namespace nfs::shape18 {
template<unsigned Offset, unsigned Count> void NFS_THISCALL CopyNameInto(void*, const char*);
}
namespace nfs::str {
int Format(char*, const char*, ...);
unsigned HashUpperUnsigned(const char*);
unsigned Length(const char*);
char* CopyN(char*, const char*, unsigned);
}
