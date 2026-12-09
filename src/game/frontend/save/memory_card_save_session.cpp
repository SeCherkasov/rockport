#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/main_menu_transition.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/input/replay/session.h"
#include "game/frontend/save/memory_card.h"
#include "game/frontend/engine/fengine.h"
#include "game/save/storage_interface.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void ReportChange_660200(void*, void*, void*);
void* ResolveThenReport_660270(void*, void*, void*);


namespace {
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
template<class T> volatile T& At(void* subject, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(subject) + offset);
}
volatile MemoryCard* CurrentCard() {
    return Global<MemoryCard*>(NFS_AT(bss_0091CB20));
}
void* CurrentProfile() {
    return At<void*>(Global<void*>(NFS_AT(bss_0091CF90)), 0x10);
}
void* Word(unsigned value) {
    return reinterpret_cast<void*>(value);
}
unsigned TrackSaveResult(unsigned value, unsigned width) {
    return reinterpret_cast<unsigned>(ResolveThenReport_660270(Word(value), Word(width), Word(9)));
}
}  // namespace

void MemoryCard::FinishSaveSession() {
    volatile MemoryCard* const card = this;
    if (card->field_25 == 0) {
        card->field_40 = 0;
    }
    card->field_20 = 0;
    card->field_22 = 0;
    card->field_1e = 0;
    At<unsigned char>(Global<void*>(NFS_AT(bss_0091CAE0)), 0) = 0;
    // Native 526880 holds C8 before the BYTE1A publication.
    auto* const storage = static_cast<save::StorageInterface*>(card->field_c8);
    card->field_1a = 1;
    storage->UpdateFlags(0, 0xffffffffu);
    FinishAutoSaveIcon();
}

void MemoryCard::AnnounceSaveDeviceChange(volatile MemoryCard* card) {
    card->field_27 = 0;
    volatile MemoryCard* const fresh = CurrentCard();
    auto* const storage = static_cast<save::StorageInterface*>(fresh->field_c8);
    fresh->field_1a = 1;
    storage->UpdateFlags(0, 0xffffffffu);

    const unsigned char chooseDevice = CurrentCard()->field_23;
    // 527284 reads this DWORD even when the selected payload will be zero.
    const unsigned device = Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().package));
    void* const engine = Global<void*>(NFS_AT(publishedFrontendController));
    const unsigned payload = chooseDevice != 0 ? device : 0;
    ScreenEventQueue::QueueForName(
        reinterpret_cast<const ScreenPackageStack*>(engine), Word(0xc6c6b68fu),
        reinterpret_cast<const char*>(payload), -1, 0xff);
}

unsigned MemoryCard::SelectSaveSessionAnnouncement(unsigned mode, unsigned flag) {
    unsigned key = 0x461a18eeu;
    if (mode != 0 && flag != 1) {
        if (mode == 1 || mode == 3) {
            key = 0xb57fdb17u;
        }
        At<unsigned char>(CurrentProfile(), 0x38) = 0;
    }
    if (Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().previousMode)) == 0x20) {
        key = 0xa4bb7ae1u;
    }
    return key;
}

bool MemoryCard::BroadcastSaveSessionAnnouncement(unsigned key) {
    void** const wrapper = Global<void**>(NFS_AT(publishedFrontendController));
    const unsigned chain = reinterpret_cast<unsigned>(*wrapper) + 0xd8u;
    // Preserve the original wrapped-address test before the head read.
    if (chain == 0) {
        return false;
    }
    void* entry = At<void*>(Word(chain), 8);
    if (entry == nullptr) {
        return false;
    }
    do {
        // The wrapper is held; engine and next link are fresh around delivery.
        auto* const engine = At<FEngine*>(wrapper, 0);
        engine->QueueMessage(Word(key), nullptr, entry, Word(0xffffffffu), nullptr);
        entry = At<void*>(entry, 4);
    } while (entry != nullptr);
    return true;
}

void MemoryCard::FinishSaveSessionResult(unsigned flag, unsigned key,
                                        volatile unsigned& incomingFlag) {
    if (CurrentCard()->field_1e != 0) {
        if (flag != 1) {
            void* const profile = CurrentProfile();
            if (At<unsigned char>(profile, 0x38) != 0) {
                At<unsigned char>(profile, 0x38) = 0;
                CurrentCard()->field_24 = 1;
            }
        }
        const_cast<MemoryCard*>(CurrentCard())->FinishSaveSession();
        flag = incomingFlag;
    } else if (BroadcastSaveSessionAnnouncement(key)) {
        flag = incomingFlag;
    }
    if (flag == 1) {
        At<unsigned char>(CurrentProfile(), 0x38) = 1;
        CurrentCard()->field_24 = 0;
    }
}

void MemoryCard::CompleteAutoSaveBorrowed(
    const volatile unsigned& first, const volatile unsigned& second,
    volatile unsigned& third) {
    if (::nfs::replay::CaptureStateWord() != 0) {
        ReportChange_660200(Word(0x10), Word(8), Word(9));
    }
    TrackSaveResult(first, 8);
    const unsigned mode = TrackSaveResult(second, 0x10);
    const unsigned flag = TrackSaveResult(third, 0x20);

    CurrentCard()->field_40 = 0;
    CurrentCard()->field_16 = flag == 1 ? 1 : 0;
    CurrentCard()->field_17 = 0;
    CurrentCard()->field_1b = 0;
    volatile MemoryCard* const card = CurrentCard();
    const bool deviceChanged = card->field_27 != 0;
    // 52725B is the true third incoming word. Later callbacks may alter it.
    third = flag;
    if (deviceChanged) {
        AnnounceSaveDeviceChange(card);
        return;
    }
    const unsigned key = SelectSaveSessionAnnouncement(mode, flag);
    FinishSaveSessionResult(flag, key, third);
}

void MemoryCard::CompleteAutoSave(unsigned first, unsigned second, unsigned third) {
    CompleteAutoSaveBorrowed(first, second, third);
}
}  // namespace nfs::frontend
