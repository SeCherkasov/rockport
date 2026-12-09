#include "game/frontend/save/memory_card_main_detail.h"

namespace nfs::frontend {
using namespace memory_card_main_detail;

void MemoryCardMainScreen::InitializePaneState() {
    phase = 1;
    dialogVisible = 0;
    unk_6c = 0;
    unk_70 = 0;
    initializationPublished = 0;
    unk_75 = 0;
    unk_76 = 0;
    fileList = nullptr;
    pendingGroups.next = &pendingGroups;
    pendingGroups.previous = &pendingGroups;
    unk_84 = 0;
    base.table = Table();
}
MemoryCardMainScreen* MemoryCardMainScreen::Initialize(void* setup) {
    reinterpret_cast<MemoryCardKeyboardScreen*>(this)->Initialize(setup);
    InitializePaneState();
    return this;
}
void MemoryCardMainScreen::Destroy() {
    base.table = Table();
    Destroy_54f7d0(this);
}
MemoryCardMainScreen* MemoryCardMainScreen::Delete(const volatile unsigned char* flags) {
    Destroy();
    if ((*flags & 1u) != 0) {
        memory::runtime::Release(this);
    }
    return this;
}
}  // namespace nfs::frontend
