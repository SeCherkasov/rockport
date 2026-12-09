#include "game/memory/allocation/heap.h"
#include "game/memory/allocation/network_heap.h"
#include "game/net/sessions/challenge_replies.h"
#include "game/net/sessions/session_request_queue.h"
#include "game/string/byte_string.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::net {
int ReleaseSlot_840590(void* sender, int key);

struct __attribute__((packed, may_alias)) ChallengeCreationArguments {
    SessionRequestQueue* volatile sender;
    const char* volatile name;
    unsigned volatile handler;
    void* volatile context;
    unsigned volatile patience;
};

namespace {
// Creation proves CC bytes and the name at3C. The borrowed prefix remains a
// separate view; other bytes beyond it do not acquire guessed field meanings.
struct __attribute__((may_alias)) OwnedChallengeSession {
    ChallengeReplySessionPrefix prefix;
    unsigned char unk_30[0xc];
    char localName[0x10];
    unsigned char unk_4c[0x80];
};
static_assert(offsetof(OwnedChallengeSession, localName) == 0x3c);
static_assert(sizeof(OwnedChallengeSession) == 0xcc);

void AttachSessionHandlers(ChallengeReplySessionPrefix* self, SessionRequestQueue* sender) {
    auto& session = *static_cast<volatile ChallengeReplySessionPrefix*>(self);
    session.handlerKeys[0] = SessionRequestQueue::RegisterHandler(sender, 1u,
        reinterpret_cast<unsigned>(&ChallengeReplies::HandleMessage), reinterpret_cast<unsigned>(self));
    session.handlerKeys[1] = SessionRequestQueue::RegisterHandler(sender, 4u,
        reinterpret_cast<unsigned>(&ChallengeReplies::HandlePlay), reinterpret_cast<unsigned>(self));
    session.handlerKeys[2] = SessionRequestQueue::RegisterHandler(sender, 5u,
        reinterpret_cast<unsigned>(&ChallengeReplies::HandleTimer), reinterpret_cast<unsigned>(self));
    session.pending = -1;
}

void DetachSessionHandlers(volatile ChallengeReplySessionPrefix& session) {
    // Release callbacks may change the next key or sender. Re-read both for
    // every slot, with the key captured before its corresponding sender.
    for (int index = 2; index >= 0; --index) {
        const int key = session.handlerKeys[index];
        void* const sender = session.sender;
        (void)ReleaseSlot_840590(sender, key);
    }
}
}  // namespace

ChallengeReplySessionPrefix* ChallengeReplies::CreateBorrowed(
    const ChallengeCreationArguments* arguments) {
    auto* const storage = static_cast<OwnedChallengeSession*>(::nfs::memory::AllocateNetworkBlock(sizeof(OwnedChallengeSession)));
    if (storage == nullptr) return nullptr;

    // Patience is the only public word retained across the complete zero.
    const unsigned patience = arguments->patience;
    ::nfs::ZeroWordsBlock(storage, sizeof(OwnedChallengeSession) / sizeof(unsigned));

    auto* const self = &storage->prefix;
    auto& session = *static_cast<volatile ChallengeReplySessionPrefix*>(self);
    const unsigned handler = arguments->handler;
    void* const context = arguments->context;
    SessionRequestQueue* const sender = arguments->sender;
    session.handler = handler;
    // This late name read follows handler20 publication even if public words
    // alias the new allocation. Sender/context were already captured above.
    const char* const name = arguments->name;
    session.sender = sender;
    session.handlerContext = context;
    session.challengePatience = patience;
    session.replyState = 0;
    ::nfs::str::bytes::CopyPadded(storage->localName, name, 0xf);
    *static_cast<volatile char*>(storage->localName + 0xf) = 0;

    // Registration failures are stored too; native construction has no new
    // null gate, rollback, or partial-registration cleanup policy here.
    AttachSessionHandlers(self, sender);
    return self;
}

ChallengeReplySessionPrefix* ChallengeReplies::Create(
    SessionRequestQueue*, const char*, unsigned, void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: [body] "i" (&ChallengeReplies::CreateBorrowed) : "memory", "cc");
}

void ChallengeReplies::Destroy(ChallengeReplySessionPrefix* self) {
    DetachSessionHandlers(*static_cast<volatile ChallengeReplySessionPrefix*>(self));
    ::nfs::memory::HeapFree(self);
}

int ChallengeReplies::QueryState(const ChallengeReplySessionPrefix* self) {
    const unsigned state = static_cast<const volatile ChallengeReplySessionPrefix*>(self)->replyState;
    if (state == 0u) return 0;
    return state == 4u ? 2 : 1;
}
}  // namespace nfs::net

NFS_BIND_CODE(0x0083dac0, nfs::net::ChallengeReplies::Create);
NFS_DIAGNOSTIC_CODE(0x0083dac0, nfs::net::ChallengeReplies::Create);
NFS_BIND_CODE(0x0083d7e0, nfs::net::ChallengeReplies::Destroy);
NFS_DIAGNOSTIC_CODE(0x0083d7e0, nfs::net::ChallengeReplies::Destroy);
NFS_BIND_CODE(0x0083da10, nfs::net::ChallengeReplies::QueryState);
NFS_DIAGNOSTIC_CODE(0x0083da10, nfs::net::ChallengeReplies::QueryState);
