#include "game/net/sessions/pending_request.h"
#include "game/net/chat/pans_channel_answers.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/memory/runtime_memory.h"
#include "game/net/rooms/lobbycore.h"

#include <cstddef>
#include <cstdint>

namespace nfs::sweep49 {
void* Take_844a50(void* session, int index, void* function, void* context);
}  // namespace nfs::sweep49

namespace nfs::net {

int Field18_83e390(const void* record);

namespace {
constexpr unsigned kPansTag = 0x736e6170u;
using Completion = void(void* notice, void* context);

template <class T>
volatile T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(
        reinterpret_cast<std::uintptr_t>(base) + offset);
}
}  // namespace

struct PansChannelAnswers::Incoming {
    void* session;
    unsigned* volatile notice;
    void* volatile channelOwner;
};

void* PansChannelAnswers::Attach(void* session, int index, void* channelOwner) {
    // The shared descriptor builder stores its callback as an erased code pointer.
    return ::nfs::sweep49::Take_844a50(
        session, index, reinterpret_cast<void*>(&Deliver), channelOwner);
}

void PansChannelAnswers::Deliver(void*, unsigned*, void*) {
    // Preserve the dispatcher's original three words on the listener path.
    // This call borrows them only to decide which completion route to take.
    asm volatile(
        "lea 4(%%esp),%%eax\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P[complete]\n\t"
        "add $4,%%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "test %%eax,%%eax\n\t"
        "jz 1f\n\t"
        "mov %%eax,%%ecx\n\t"
        "mov (%%ecx),%%eax\n\t"
        "jmp *(%%eax)\n\t"
        "1: ret"
        :: [complete] "i" (&Complete) : "eax", "ecx", "edx", "memory", "cc");
}

void* PansChannelAnswers::Complete(const Incoming* incoming) {
    static_assert(sizeof(Incoming) == 12 && offsetof(Incoming, notice) == 4 &&
                  offsetof(Incoming, channelOwner) == 8);
    auto* const notice = incoming->notice;
    const unsigned index = At<unsigned>(notice, 0x08);
    void* const owner = incoming->channelOwner;
    const unsigned group = index - 5u;
    const int count = Field18_83e390(At<void*>(owner, index * 4u - 0x10u));
    if (At<int>(owner, group * 4u + 0xacu) != count) {
        return nullptr;
    }
    At<unsigned char>(owner, group + 0x88u) = 1u;

    auto* const lobby = static_cast<volatile LobbyCore*>(LobbyCore::Global());
    void* const request = lobby->field_40;
    if (request == nullptr || At<unsigned>(request, 0x08) != kPansTag) {
        return At<void*>(owner, 0x00);
    }

    auto* const done = At<Completion*>(request, 0x18);
    if (done != nullptr) {
        done(notice, At<void*>(request, 0x1c));
    }
    // The callback may replace the cached request. Release the fresh value.
    void* const node = lobby->field_40;
    if (node != nullptr) {
        ::nfs::net::PendingRequest::ReleasePayload(node);
        ::nfs::memory::runtime::Release(node);
    }
    lobby->field_40 = nullptr;
    return nullptr;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x007950f0, nfs::net::PansChannelAnswers::Deliver);
NFS_DIAGNOSTIC_CODE(0x007950f0, nfs::net::PansChannelAnswers::Deliver);
