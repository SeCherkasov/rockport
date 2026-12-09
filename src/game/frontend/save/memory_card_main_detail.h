#pragma once

#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/main_menu_transition.h"
#include "game/frontend/save/memory_card.h"

#include "game/frontend/save/memory_card_dialog_screen.h"

#include "game/frontend/save/memory_card_keyboard_screen.h"
#include "game/frontend/save/memory_card_main_screen.h"
#include "game/frontend/save/memcard_list_screen.h"
#include "game/frontend/engine/fengine.h"
#include "game/save/storage_interface.h"
#include "game/memory/runtime_memory.h"
#include "game/string/string.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void NFS_THISCALL Destroy_54f7d0(void*);
unsigned NFS_THISCALL NameLength_518350(void*);

void RecordExit_519730(void*);
}
namespace nfs::shape21 {
template<unsigned Field> void NFS_THISCALL HeapFreeFieldThenClear(void*);
}
namespace nfs::stl {
unsigned NFS_THISCALL RingPositionOf(const void*, const void*);
}

namespace nfs::frontend::memory_card_main_detail {
template<class T> inline volatile T& At(const void* object, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(const_cast<unsigned char*>(
        static_cast<const unsigned char*>(object)) + offset);
}
inline void* Pointer(unsigned word) { return reinterpret_cast<void*>(word); }
inline void* ScreenList() { return At<void*>(Pointer(NFS_AT(bss_0091CB20))); }
inline void* EngineWrapper() { return At<void*>(Pointer(NFS_AT(publishedFrontendController))); }
inline void* ProfileManager() { return At<void*>(Pointer(NFS_AT(bss_0091CF90))); }
inline unsigned Mode() { return At<unsigned>(Pointer(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().flags))); }
inline unsigned Table() { return NFS_AT(rdata_0089EDD0); }
inline save::StorageInterface* Storage(void* screens) {
    return At<save::StorageInterface*>(screens, 0xc8);
}
constexpr unsigned kEnter = 0x461a18ee;
constexpr unsigned kLeave = 0x8867412d;
constexpr unsigned kCancel = 0x15457de1;
constexpr unsigned kChoose = 0x5a051729;
constexpr unsigned kBroadcastEnter = 0xa4bb7ae1;
constexpr unsigned kFinish = 0xdc12af2e;
constexpr unsigned kChooseDevice = 0xc6c6b68f;
constexpr unsigned kShowPrompt = 0xb57fdb17;
constexpr unsigned kChooseProfile = 0xfe202e3b;
}  // namespace nfs::frontend::memory_card_main_detail
