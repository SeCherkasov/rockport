#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/main_menu_transition.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/input/replay/session.h"
#include "game/frontend/save/memory_card.h"
#include "game/frontend/save/memory_card_imp.h"
#include "game/frontend/engine/fengine.h"
#include "game/save/storage_interface.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::memory {
void HeapFree(void* block);
}
namespace nfs::frontend {
void ReportChange_660200(void* subject, void* first, void* second);
void SyncNarrowString_660320(char* value, unsigned channel);
void* ResolveThenReport_660270(void* value, void* width, void* channel);


namespace {
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
template<class T> volatile T& At(void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(object) + offset);
}
volatile MemoryCard* CurrentCard() {
    return Global<MemoryCard*>(NFS_AT(bss_0091CB20));
}
void* Word(unsigned value) {
    return reinterpret_cast<void*>(value);
}
void ClearProfileCompletion() {
    void* const profile = At<void*>(Global<void*>(NFS_AT(bss_0091CF90)), 0x10);
    At<unsigned char>(profile, 0x38) = 0;
}
void TraceCompletion(unsigned selector) {
    if (::nfs::replay::CaptureStateWord() != 0) {
        ReportChange_660200(Word(selector), Word(8), Word(9));
    }
}

// The raw callbacks expose incidental terminal EAX. These captures do not
// change the accepted void providers' signatures or give those bits a meaning.
__attribute__((always_inline)) inline unsigned CaptureTerminalEax() {
    unsigned bits;
    asm volatile("" : "=a"(bits) :: "memory");
    return bits;
}
__attribute__((noipa)) unsigned FinishIconReply(MemoryCard* card) {
    card->FinishAutoSaveIcon();
    return CaptureTerminalEax();
}
__attribute__((noipa)) unsigned PublishLegacyReply(MemoryCard* card) {
    card->PublishLegacySaveStatus();
    return CaptureTerminalEax();
}
__attribute__((noipa)) unsigned QueueCompletionReply(FEngine* engine, unsigned key,
                                                    void* node) {
    engine->QueueMessage(Word(key), nullptr, node, Word(0xffffffffu), nullptr);
    return CaptureTerminalEax();
}
}  // namespace

unsigned MemoryCard::BroadcastCompletion(unsigned key) {
    // The wrapper is held; its engine and the current node's successor are
    // reloaded around each callback. The address addition wraps as a DWORD.
    void* const wrapper = Global<void*>(NFS_AT(publishedFrontendController));
    const unsigned registry = reinterpret_cast<unsigned>(At<void*>(wrapper, 0)) + 0xd8u;
    unsigned reply = registry;
    if (registry != 0) {
        void* node = At<void*>(Word(registry), 8);
        while (node != nullptr) {
            reply = QueueCompletionReply(
                static_cast<FEngine*>(At<void*>(wrapper, 0)), key, node);
            node = At<void*>(node, 4);
        }
    }
    return reply;
}

unsigned MemoryCard::PublishCompletion(unsigned key) {
    const char* const package = At<const char*>(CurrentCard()->field_cc, 0x10);
    return ScreenEventQueue::QueueForName(
        reinterpret_cast<const ScreenPackageStack*>(Global<void*>(NFS_AT(publishedFrontendController))), Word(key),
        package, -1, 0xff);
}

unsigned MemoryCard::FinishCompletionState(volatile MemoryCard* card, unsigned key) {
    card->field_20 = 0;
    card->field_22 = 0;
    card->field_1e = 0;
    At<unsigned char>(Global<void*>(NFS_AT(bss_0091CAE0)), 0) = 0;
    auto* const storage = static_cast<save::StorageInterface*>(card->field_c8);
    card->field_1a = 1;
    storage->UpdateFlags(0, -1);
    FinishIconReply(const_cast<MemoryCard*>(card));
    const unsigned mode = Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().flags)) & 0xf0u;
    unsigned reply = mode;
    if (mode == 0xb0) {
        reply = BroadcastCompletion(key);
    }
    ClearProfileCompletion();
    return reply;
}

void MemoryCard::CompleteSave(unsigned which) {
    CompleteSaveBorrowed(which);
}

unsigned MemoryCard::CompleteSaveBorrowed(volatile unsigned& which) {
    TraceCompletion(5);
    SyncNarrowString_660320(reinterpret_cast<char*>(which), 9);

    volatile MemoryCard* card = CurrentCard();
    if (card->field_bc == 0) {
        memory::HeapFree(card->field_44);
        card = CurrentCard();
    }
    static_cast<MemoryCardImp*>(card->field_d0)->ReleaseSaveInfo();
    CurrentCard()->field_44 = nullptr;
    CurrentCard()->field_40 = 0;
    At<unsigned char>(Global<void*>(NFS_AT(bss_0091CF90)), 3) = 1;
    At<unsigned char>(Global<void*>(NFS_AT(bss_0091CF90)), 4) = 0;
    CurrentCard()->field_24 = 0;

    volatile MemoryCard* const head = CurrentCard();
    const bool ready = head->field_1a != 0;
    const unsigned mode = Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().flags)) & 0xf0u;
    if (ready && mode != 0xb0) {
        void* const profile = At<void*>(Global<void*>(NFS_AT(bss_0091CF90)), 0x10);
        if (At<unsigned char>(profile, 0x38) != 0) {
            head->field_25 = 0;
            // Native 526B73 rewrites the original argument before tail-BeginRun.
            // BeginRun must keep borrowing that same BYTE through its callbacks.
            which = 1;
            const_cast<MemoryCard*>(CurrentCard())->BeginRunBorrowed(
                *reinterpret_cast<volatile unsigned char*>(&which));
            return CaptureTerminalEax();
        }
        return BroadcastCompletion(0x461a18eeu);
    }
    if (head->field_1e == 0 && mode != 0xb0) {
        return reinterpret_cast<unsigned>(head);
    }

    head->field_17 = 0;
    volatile MemoryCard* settled = CurrentCard();
    if (settled->field_25 != 0) {
        auto* const storage = static_cast<save::StorageInterface*>(settled->field_c8);
        settled->field_1a = 0;
        storage->UpdateFlags(1, -1);
        CurrentCard()->field_25 = 0;
        const_cast<MemoryCard*>(CurrentCard())->BeginRun(1);
        settled = CurrentCard();
        if (settled->field_25 == 0) {
            settled->field_40 = 0;
        }
    } else {
        settled->field_40 = 0;
    }

    settled->field_20 = 0;
    settled->field_22 = 0;
    settled->field_1e = 0;
    At<unsigned char>(Global<void*>(NFS_AT(bss_0091CAE0)), 0) = 0;
    auto* const storage = static_cast<save::StorageInterface*>(settled->field_c8);
    settled->field_1a = 1;
    storage->UpdateFlags(0, -1);
    const unsigned reply = FinishIconReply(const_cast<MemoryCard*>(settled));
    if ((Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().flags)) & 0xf0u) == 0xb0) {
        return BroadcastCompletion(0x461a18eeu);
    }
    return reply;
}

void MemoryCard::CompleteModeChange(void* first, void* second) {
    CompleteModeChangeBorrowed(first, second);
}

unsigned MemoryCard::CompleteModeChangeBorrowed(
    void* const volatile& first, void* const volatile& second) {
    TraceCompletion(0xd);
    const int secondKind = reinterpret_cast<int>(
        ResolveThenReport_660270(second, Word(0x10), Word(9)));
    const int firstKind = reinterpret_cast<int>(
        ResolveThenReport_660270(first, Word(8), Word(9)));
    unsigned key = 0x8867412du;

    volatile MemoryCard* card = CurrentCard();
    void* const block = card->field_44;
    if (block != nullptr) {
        memory::HeapFree(block);
        CurrentCard()->field_44 = nullptr;
        card = CurrentCard();
    }
    auto* const device = static_cast<MemoryCardImp*>(card->field_d0);
    if (reinterpret_cast<volatile MemoryCardImp*>(device)->saveInfo != nullptr) {
        device->ReleaseSaveInfo();
        card = CurrentCard();
    }
    if (card->field_1e != 0 || card->field_20 != 0) {
        card->field_40 = 0;
        volatile MemoryCard* const again = CurrentCard();
        if (again->field_25 == 0) {
            again->field_40 = 0;
        }
        return FinishCompletionState(again, key);
    }
    if (card->legacyScanPending != 0) {
        card->field_40 = 0;
        return PublishLegacyReply(const_cast<MemoryCard*>(CurrentCard()));
    }
    if (card->field_25 != 0) {
        const bool wanted = firstKind == 2 || secondKind == 4;
        card->field_25 = 0;
        ClearProfileCompletion();
        if (wanted) {
            key = 0xfe202e3bu;
        }
        card = CurrentCard();
    }

    const unsigned mode = Global<unsigned>(NFS_ADDR(::nfs::frontend::MainMenuTransition::RequestState().flags)) & 0xf0u;
    if (mode == 0x60 && card->field_40 == 7) {
        card->field_29 = 0;
        CurrentCard()->field_40 = 0;
        return PublishCompletion(0x5a051729u);
    }
    bool releaseBuffer = false;
    switch (card->field_40) {
        case 1:
            static_cast<MemoryCardImp*>(card->field_d0)->ReleaseSaveInfo();
            card = CurrentCard();
            break;
        case 3:
            if ((secondKind == 1 || (secondKind > 4 && secondKind <= 6)) && mode == 0x60) {
                ClearProfileCompletion();
                card = CurrentCard();
            }
            key = 0xdc12af2eu;
            releaseBuffer = true;
            break;
        case 5:
            releaseBuffer = true;
            break;
        case 7:
            if (secondKind == 4) {
                key = 0x5a051729u;
            }
            break;
        default:
            break;
    }
    if (releaseBuffer) {
        if (card->field_bc == 0) {
            memory::HeapFree(card->field_44);
            card = CurrentCard();
        }
        card->field_44 = nullptr;
        CurrentCard()->field_4a = static_cast<unsigned short>(secondKind);
        card = CurrentCard();
    }
    card->field_48 = static_cast<unsigned short>(secondKind);
    CurrentCard()->field_40 = 0;
    return PublishCompletion(key);
}
}  // namespace nfs::frontend
