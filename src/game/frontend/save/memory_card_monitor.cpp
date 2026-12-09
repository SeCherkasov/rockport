#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/input/replay/session.h"
#include "game/frontend/save/memory_card.h"
#include "game/save/storage_interface.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::input {
unsigned GetData_660100(unsigned expected, unsigned unused);
}
namespace nfs::frontend {
void ReportChange_660200(void*, void*, void*);
void NFS_THISCALL ReadRecord_517dc0(void*, void*);

void IJoyHelper_EmulateMemoryCardLibrary(int selector);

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
void* Word(unsigned value) {
    return reinterpret_cast<void*>(value);
}
}  // namespace

void MemoryCard::PublishStorageMessageKind(void* message, volatile MemoryCard* card) {
    card->field_40 = 0;
    // The message WORD is held before the separate current-card lookup.
    const unsigned short kind = At<unsigned short>(message, 4);
    CurrentCard()->field_48 = kind;
}

void MemoryCard::HandleBusyStorageMessage(void* message, volatile MemoryCard* card) {
    PublishStorageMessageKind(message, card);
    switch (At<unsigned>(message, 4)) {
        case 0:
        case 2:
        case 4:
        case 5:
        case 6:
        case 7:
            const_cast<MemoryCard*>(CurrentCard())->StartSave();
            break;
        case 1:
            const_cast<MemoryCard*>(CurrentCard())->HandleAutoSaveFailure();
            break;
        default:
            break;
    }
}

void MemoryCard::PublishStorageMessage(void* message, volatile MemoryCard* card) {
    auto* const storage = static_cast<save::StorageInterface*>(card->field_c8);
    storage->UpdateFlags(0, 1);
    const unsigned event = At<unsigned>(message, 4) == 0
        ? 0x461a18eeu : 0x8867412du;
    PublishStorageMessageKind(message, CurrentCard());
    void* const screen = CurrentCard()->field_cc;
    if (screen != nullptr) {
        const char* const package = At<const char*>(screen, 0x10);
        ScreenEventQueue::QueueForName(
            reinterpret_cast<const ScreenPackageStack*>(Global<void*>(NFS_AT(publishedFrontendController))), Word(event),
            package, -1, 0xff);
    }
}

void MemoryCard::HandleStorageMessageBorrowed(void* source, void* const volatile& incoming) {
    if (::nfs::replay::CaptureStateWord() != 0) {
        ReportChange_660200(Word(0xe), Word(8), Word(9));
    }
    // 560BEB first holds the original message pointer after the trace.
    void* const message = incoming;
    ReadRecord_517dc0(static_cast<unsigned char*>(source) + 4, message);
    volatile MemoryCard* const card = CurrentCard();
    if (card->field_20 != 0) {
        HandleBusyStorageMessage(message, card);
    } else {
        PublishStorageMessage(message, card);
    }
}

void MemoryCard::HandleStorageMessage(void* source, void* message) {
    HandleStorageMessageBorrowed(source, message);
}

unsigned MemoryCard::ReplayStorageEvent() {
    const unsigned selector = input::GetData_660100(8, 9);
    IJoyHelper_EmulateMemoryCardLibrary(__builtin_bit_cast(int, selector));
    return selector;
}

void MemoryCard::ResetStorageMonitorBorrowed(const volatile unsigned char& incoming) {
    ResetOperation(10);
    const unsigned replaying = ::nfs::replay::PlaybackStateWord();
    // 562B3E holds the BYTE only after reset stores and replay detection.
    const unsigned char monitor = incoming;
    if (replaying == 0) {
        auto* const storage = static_cast<save::StorageInterface*>(
            static_cast<volatile MemoryCard*>(this)->field_c8);
        storage->SetMonitor(monitor != 0 ? 1u : 0u);
    }
    if (monitor == 0 && ::nfs::replay::PlaybackStateWord() != 0) {
        ReplayStorageEvent();
    }
}

void MemoryCard::ResetStorageMonitor(unsigned char monitor) {
    ResetStorageMonitorBorrowed(monitor);
}
}  // namespace nfs::frontend
