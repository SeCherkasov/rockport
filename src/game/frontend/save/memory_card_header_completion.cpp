#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/input/replay/session.h"
#include "game/frontend/save/memory_card_dialog_screen.h"
#include "game/frontend/save/memory_card.h"
#include "game/frontend/save/memory_card_imp.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void ReportChange_660200(void* subject, void* first, void* second);
void* ResolveThenReport_660270(void* value, void* width, void* channel);
void NFS_THISCALL CheckSaveFolder_6cbf00(void* device, unsigned value, unsigned char* result);


namespace {
template<class T> volatile T& At(void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(object) + offset);
}
volatile MemoryCard* CurrentCard() {
    return *reinterpret_cast<MemoryCard* volatile*>(NFS_AT(bss_0091CB20));
}
void* Word(unsigned value) {
    return reinterpret_cast<void*>(value);
}
__attribute__((noipa)) unsigned ResetHeaderRowsReply(void* screen) {
    return static_cast<MemoryCardDialogScreen*>(screen)->ResetChoiceGroupsOpaque();
}
}  // namespace

void MemoryCard::CompleteHeader(MemoryCardHeaderCompletion incoming) {
    CompleteHeaderBorrowed(incoming);
}

unsigned MemoryCard::CompleteHeaderBorrowed(volatile MemoryCardHeaderCompletion& incoming) {
    if (::nfs::replay::CaptureStateWord() != 0) {
        ReportChange_660200(Word(3), Word(8), Word(9));
    }
    const unsigned value = reinterpret_cast<unsigned>(
        ResolveThenReport_660270(incoming.stream, Word(0x10), Word(9)));
    auto* const flag = reinterpret_cast<volatile unsigned char*>(&incoming.flags);
    const bool present = ResolveThenReport_660270(Word(*flag), Word(1), Word(9)) != nullptr;
    volatile MemoryCard* const pending = CurrentCard();
    *flag = static_cast<unsigned char>(present);
    pending->field_40 = 0;
    static_cast<MemoryCardImp*>(CurrentCard()->field_d0)->ReleaseSaveInfo();
    CurrentCard()->field_48 = static_cast<unsigned short>(value);
    CurrentCard()->field_4a = static_cast<unsigned short>(value);

    volatile MemoryCard* const beforeCheck = CurrentCard();
    // Native 559B39 takes &original S+8. The provider's output at +4 is
    // therefore the low BYTE of original S+C, which must be reloaded below.
    auto* const result = reinterpret_cast<volatile unsigned char*>(&incoming.scratch);
    CheckSaveFolder_6cbf00(beforeCheck->field_d0, value,
                          const_cast<unsigned char*>(result));
    volatile MemoryCard* const afterCheck = CurrentCard();
    const unsigned char finalFlag = *flag;
    afterCheck->field_15 = finalFlag;

    volatile MemoryCard* const owner = CurrentCard();
    if (owner->field_19 != 0) {
        void* const screen = owner->field_cc;
        const unsigned reply = ResetHeaderRowsReply(screen);
        At<unsigned char>(screen, 0x68) = 0;
        return reply;
    }
    // This tail uses the held owner, unlike the fresh-owner mode-change tail.
    const char* const package = At<const char*>(owner->field_cc, 0x10);
    void* const host = *reinterpret_cast<void* volatile*>(NFS_AT(publishedFrontendController));
    return ScreenEventQueue::QueueForName(
        reinterpret_cast<const ScreenPackageStack*>(host), Word(0x461a18eeu), package, -1, 0xff);
}
}  // namespace nfs::frontend
