#include "game/frontend/screens/main_menu_transition.h"
#include "game/frontend/save/memory_card.h"
#include "game/frontend/save/memory_card_dialog_detail.h"
#include "game/frontend/manager/manager.h"
#include "game/memory/runtime_memory.h"
#include "game/save/storage_interface.h"

namespace nfs::frontend {

namespace {
// Only the fields used by completion and pane reset are established here.
// This prefix is borrowed from the current card controller, not owned here.
struct __attribute__((may_alias)) CardCompletionState {
    unsigned char unk_00[0x1a];
    unsigned char refreshStorage;
    unsigned char unk_1b[3];
    unsigned char status1E;
    unsigned char unk_1f;
    unsigned char status20;
    unsigned char unk_21;
    unsigned char status22;
    unsigned char unk_23[2];
    unsigned char preserveResult;
    unsigned char unk_26[0x12];
    unsigned paneMode;
    unsigned paneResult;
    unsigned completionResult;
    unsigned char unk_44[0x84];
    save::StorageInterface* storage;
};
static_assert(offsetof(CardCompletionState, refreshStorage) == 0x1a);
static_assert(offsetof(CardCompletionState, status1E) == 0x1e);
static_assert(offsetof(CardCompletionState, status20) == 0x20);
static_assert(offsetof(CardCompletionState, status22) == 0x22);
static_assert(offsetof(CardCompletionState, preserveResult) == 0x25);
static_assert(offsetof(CardCompletionState, paneMode) == 0x38);
static_assert(offsetof(CardCompletionState, paneResult) == 0x3c);
static_assert(offsetof(CardCompletionState, completionResult) == 0x40);
static_assert(offsetof(CardCompletionState, storage) == 0xc8);

volatile CardCompletionState* CurrentCard() {
    return static_cast<CardCompletionState*>(memory_card_dialog_detail::Pending());
}

}  // namespace

using namespace memory_card_dialog_detail;

// Native 544510 holds the first controller across both callbacks, then reads
// the current controller again between the mode and previous-band stores.
void MemoryCardDialogScreen::FinishCardOperation() {
    CopyCurrentProfileName();

    volatile CardCompletionState* const held = CurrentCard();
    if (held->preserveResult == 0) {
        held->completionResult = 0;
    }
    held->status20 = 0;
    held->status22 = 0;
    held->status1E = 0;
    FEManager::Current()->controllerPromptsBlocked = 0;
    save::StorageInterface* const storage = held->storage;
    held->refreshStorage = 1;
    storage->UpdateFlags(0, static_cast<unsigned>(-1));
    auto* const card = reinterpret_cast<MemoryCard*>(const_cast<CardCompletionState*>(held));
    card->FinishAutoSaveIcon();

    PublishCompletedCardMode();
    DispatchState(0xc);
}

void MemoryCardDialogScreen::PublishCompletedCardMode() {
    const unsigned previous = Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().flags));
    Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().flags)) = (previous & 0xffffff5fu) | 0x50u;
    volatile CardCompletionState* const current = CurrentCard();
    Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().previousMode)) = previous & 0xf0u;
    save::StorageInterface* const storage = current->storage;
    current->refreshStorage = 1;
    storage->UpdateFlags(0, static_cast<unsigned>(-1));
}

// Native 559D60 unlinks before Release and reloads the head afterwards.
void MemoryCardDialogScreen::ClearCardPane() {
    CardPaneRecord* const head = &paneRecords;
    CardPaneRecord* record = View(this)->paneRecords.next;
    while (record != head) {
        volatile CardPaneRecord* const node = record;
        CardPaneRecord* const next = node->next;
        CardPaneRecord* const previous = node->previous;
        static_cast<volatile CardPaneRecord*>(previous)->next = next;
        static_cast<volatile CardPaneRecord*>(next)->previous = previous;
        memory::runtime::Release(record);
        record = View(this)->paneRecords.next;
    }

    reinterpret_cast<MemoryCardDialogScreen*>(this)->ResetChoiceGroups();
    View(this)->dialogVisible = 0;
    volatile CardCompletionState* const current = CurrentCard();
    current->paneResult = 0;
    current->paneMode = 7;
}
}  // namespace nfs::frontend
