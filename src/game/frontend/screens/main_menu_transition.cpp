#include "game/runtime/flow/manager.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/screens/main_menu_transition.h"
#include "game/frontend/save/memory_card.h"
#include "game/save/storage_interface.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
namespace {
MemoryCard* CurrentCard() {
    return *reinterpret_cast<MemoryCard* volatile*>(NFS_AT(bss_0091CB20));
}
}

constinit MainMenuRequestStorage MainMenuTransition::storage_{};

volatile MainMenuTransition* MainMenuTransition::Current() {
    return &RequestState();
}

MainMenuTransition::PublishedRequest
MainMenuTransition::PublishRequest(volatile unsigned* incoming) {
    volatile MainMenuTransition* const request = Current();
    const unsigned first = incoming[0];
    const unsigned second = incoming[1];
    const unsigned fourth = incoming[3];
    request->firstWord = first;
    const unsigned fifth = incoming[4];
    const unsigned heldFlags = incoming[2];
    request->secondWord = second;
    const unsigned sixth = incoming[5];
    request->unk_10 = fourth;
    const unsigned seventh = incoming[6];
    request->unk_14 = fifth;
    MemoryCard* const card = CurrentCard();
    request->flags = heldFlags;
    request->package = nullptr;
    request->unk_24 = sixth;
    request->unk_28 = seventh;
    return {card, heldFlags};
}

void MainMenuTransition::PrepareStorage(PublishedRequest request) {
    auto* const card = static_cast<volatile MemoryCard*>(request.card);
    // Native holds the backend before publishing the marker, then reloads the
    // card after the provider. The flags bit comes from the held incoming word.
    auto* const storage = static_cast<save::StorageInterface*>(card->field_c8);
    card->field_1a = 1;
    storage->UpdateFlags(0, ~0u);
    static_cast<volatile MemoryCard*>(CurrentCard())->field_50 =
        (request.heldFlags >> 17) & 1u;
}

const char* MainMenuTransition::SelectPackage() {
    const unsigned mode = *reinterpret_cast<volatile unsigned*>(
        NFS_AT(publishedGameFlow, 0x20));
    return reinterpret_cast<const char*>(mode == 3
        ? NFS_AT(rdata_0089AFBC) : NFS_AT(rdata_00897380));
}

unsigned MainMenuTransition::OpenPackage(unsigned route, const char* name) {
    // Both existing openers have the witnessed thiscall/RET16 boundary. Their
    // terminal EAX is opaque: route 2 forwards all bits, as native 527A01 does.
    using OpenReply = unsigned NFS_THISCALL(void*, const char*, void*, void*, unsigned);
    if (route == 1 || route == 3) {
        void* const engine = *reinterpret_cast<void* volatile*>(NFS_AT(publishedFrontendController));
        ::nfs::frontend::ScreenPackageStack::PushAs<OpenReply>(engine, name, nullptr, nullptr, 0);
    } else if (route == 2) {
        void* const engine = *reinterpret_cast<void* volatile*>(NFS_AT(publishedFrontendController));
        return ::nfs::frontend::ScreenPackageStack::SwitchAs<OpenReply>(engine, name, nullptr, nullptr, 0);
    }
    return route - 3u;
}

unsigned MainMenuTransition::PublishPending(unsigned route, unsigned reply) {
    MemoryCard* const card = CurrentCard();
    static_cast<volatile MemoryCard*>(card)->field_23 = 1;
    // Native reloads EAX with the late card only after routes 1 and 3. Other
    // routes retain either the opener reply or the low-nibble subtraction.
    return route == 1 || route == 3 ? reinterpret_cast<unsigned>(card) : reply;
}

unsigned MainMenuTransition::RequestBorrowed(volatile unsigned* incoming) {
    PrepareStorage(PublishRequest(incoming));
    const char* const name = SelectPackage();
    volatile MainMenuTransition* const request = Current();
    const unsigned route = request->flags & 0xfu;
    request->package = name;
    return PublishPending(route, OpenPackage(route, name));
}

unsigned MainMenuTransition::RequestWords(unsigned first, unsigned second,
        unsigned flags, unsigned fourth, unsigned fifth, unsigned sixth, unsigned seventh) {
    volatile unsigned incoming[7] = {first, second, flags, fourth, fifth, sixth, seventh};
    return RequestBorrowed(incoming);
}

unsigned MainMenuTransition::Request(void* first, void* second, unsigned flags,
        void* fourth, void* fifth, void* sixth, void* seventh) {
    return RequestWords(reinterpret_cast<unsigned>(first), reinterpret_cast<unsigned>(second),
        flags, reinterpret_cast<unsigned>(fourth), reinterpret_cast<unsigned>(fifth),
        reinterpret_cast<unsigned>(sixth), reinterpret_cast<unsigned>(seventh));
}
}  // namespace nfs::frontend
