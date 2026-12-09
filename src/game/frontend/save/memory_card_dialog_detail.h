#pragma once
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/widgets/festring.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/save/memory_card_dialog_screen.h"
#include "core/original.h"
#include "game/string/string.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
namespace nfs::frontend {
void NFS_THISCALL SetTitle_5277f0(void*, unsigned);
void SelectAttachedByKey_515e90(const char*, const void*);

void NFS_THISCALL Flush_518410(void*, int);
char* NFS_THISCALL GetEditedString_586550(void*);
void* NFS_THISCALL Name_56da30(void*, const char*, int);
}

namespace nfs::shape21 {
    template<unsigned Offset> void NFS_THISCALL HeapFreeFieldThenClear(void*);
}

namespace nfs::frontend::memory_card_dialog_detail {
template<class T> volatile T& At(void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(object) + offset);
}

template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}

inline volatile MemoryCardDialogScreen* View(MemoryCardDialogScreen* screen) {
    return screen;
}

inline const char* Package(MemoryCardDialogScreen* screen) {
    return View(screen)->keyboard.base.packageName;
}

inline void* Pending() {
    return Global<void*>(NFS_AT(bss_0091CB20));
}

inline void* Engine() {
    return Global<void*>(NFS_AT(publishedFrontendController));
}

inline void* Profile() {
    return Global<void*>(NFS_AT(bss_0091CF90));
}

inline void Emit(void* engine, unsigned message, const char* package, int target, int control) {
    ScreenEventQueue::QueueForName(
        reinterpret_cast<const ScreenPackageStack*>(engine), reinterpret_cast<void*>(message), package,
        target, control);
}
}  // namespace nfs::frontend::memory_card_dialog_detail
