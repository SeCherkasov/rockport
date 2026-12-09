#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/attrib/profiles/user_profile.h"
#include "game/input/replay/session.h"
#include "game/frontend/database/frontend_database.h"
#include "game/frontend/screens/main_menu_transition.h"
#include "game/frontend/save/memory_card.h"
#include "game/frontend/save/memory_card_imp.h"
#include "game/frontend/save/memory_card_dialog_screen.h"
#include "game/string/string.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void ReportChange_660200(void*, void*, void*);
void SyncNarrowString_660320(char*, unsigned);
void* ResolveThenReport_660270(void*, void*, void*);
void NFS_THISCALL UIMemcardBase_HandleAutoSaveError(void*);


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
void TraceListCompletion(unsigned kind) {
    if (::nfs::replay::CaptureStateWord() != 0) {
        ReportChange_660200(Word(kind), Word(8), Word(9));
    }
}
// Raw table entries expose the terminal register without defining its meaning.
// Keep each accepted void provider and capture immediately after its call.
__attribute__((always_inline)) inline unsigned TerminalEax() {
    unsigned bits;
    asm volatile("" : "=a"(bits) :: "memory");
    return bits;
}
__attribute__((noipa)) unsigned FinishDialogReply(void* pending) {
    static_cast<MemoryCardDialogScreen*>(pending)->FinishCardOperation();
    return TerminalEax();
}
__attribute__((noipa)) unsigned AutoSaveErrorReply(void* pending) {
    UIMemcardBase_HandleAutoSaveError(pending);
    return TerminalEax();
}
__attribute__((noipa)) unsigned RequestCardPromptReply(unsigned prompt) {
    return ::nfs::frontend::MainMenuTransition::Request(nullptr, nullptr, prompt, nullptr, nullptr, nullptr, nullptr);
}
__attribute__((noipa)) unsigned PublishLegacyListReply(MemoryCard* card) {
    card->PublishLegacySaveStatus();
    return TerminalEax();
}
__attribute__((noipa)) unsigned StartListedSaveReply(MemoryCard* card) {
    card->StartSave();
    return TerminalEax();
}
unsigned PublishListResult(const char* package, unsigned key) {
    return ScreenEventQueue::QueueForName(
        reinterpret_cast<const ScreenPackageStack*>(Global<void*>(NFS_AT(publishedFrontendController))), Word(key),
        package, -1, 0xff);
}
}  // namespace

// The mode word is sampled before the held pending screen, as at 54F5D0.
// Neither branch adds a null policy: band B0 still forwards a null receiver.
unsigned MemoryCard::ContinueCardOperation(bool autoSave) {
    const unsigned mode = Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().flags));
    void* const pending = static_cast<volatile MemoryCard*>(this)->field_cc;
    if ((mode & 0xf0u) == 0xb0u || pending != nullptr) {
        return autoSave ? AutoSaveErrorReply(pending) : FinishDialogReply(pending);
    }
    return RequestCardPromptReply(autoSave ? 0x91u : 0xd1u);
}

unsigned MemoryCard::ContinueAfterRecordListReply() {
    return ContinueCardOperation(false);
}
unsigned MemoryCard::HandleAutoSaveFailureReply() {
    return ContinueCardOperation(true);
}
void MemoryCard::ContinueAfterRecordList() {
    ContinueAfterRecordListReply();
}
void MemoryCard::HandleAutoSaveFailure() {
    HandleAutoSaveFailureReply();
}

void MemoryCard::ResetDeletedProfile(char* name) {
    // The prefix receiver load is observable even though Prefix ignores it.
    auto* const device = static_cast<MemoryCardImp*>(CurrentCard()->field_d0);
    const unsigned prefixLength = str::Length(MemoryCardImp::Prefix(device));
    void* const database = Global<void*>(NFS_AT(bss_0091CF90));
    const char* const currentName = attrib::UserProfile::Name(
        reinterpret_cast<const attrib::UserProfile*>(At<void*>(database, 0x10)));
    const char* const deletedName = reinterpret_cast<const char*>(
        reinterpret_cast<unsigned>(name) + prefixLength);
    if (str::Compare(deletedName, currentName) == 0) {
        cFrontendDatabase::EndSession(
            static_cast<cFrontendDatabase*>(Global<void*>(NFS_AT(bss_0091CF90))));
        At<unsigned char>(Global<void*>(NFS_AT(bss_0091CF90)), 3) = 0;
    }
}

unsigned MemoryCard::CompleteDeletedSaveBorrowed(char* const volatile& incoming) {
    TraceListCompletion(8);
    // 519068 holds the actual name only after the optional trace callback.
    char* const name = incoming;
    SyncNarrowString_660320(name, 9);
    ResetDeletedProfile(name);
    CurrentCard()->field_40 = 0;
    const char* const package = At<const char*>(CurrentCard()->field_cc, 0x10);
    return PublishListResult(package, 0x461a18eeu);
}
void MemoryCard::CompleteDeletedSave(char* name) {
    CompleteDeletedSaveBorrowed(name);
}

unsigned MemoryCard::CompleteRecordListBorrowed(void* const volatile& incoming) {
    TraceListCompletion(0xb);
    ResolveThenReport_660270(incoming, Word(0x10), Word(9));
    CurrentCard()->field_40 = 0;
    CurrentCard()->field_29 = 0;
    volatile MemoryCard* card = CurrentCard();
    if (card->legacyScanPending != 0) {
        return PublishLegacyListReply(const_cast<MemoryCard*>(card));
    }
    if (card->field_22 != 0) {
        card->field_22 = 0;
        card = CurrentCard();
        if (card->field_21 != 0) {
            return const_cast<MemoryCard*>(card)->ContinueAfterRecordListReply();
        }
        return StartListedSaveReply(const_cast<MemoryCard*>(card));
    }
    const char* const package = At<const char*>(card->field_cc, 0x10);
    return PublishListResult(package, 0x5a051729u);
}
void MemoryCard::CompleteRecordList(void* stream) {
    CompleteRecordListBorrowed(stream);
}
}  // namespace nfs::frontend
