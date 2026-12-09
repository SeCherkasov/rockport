#include "game/audio/banks/message_bank_node_lists.h"
#include "game/audio/banks/message_bank_directory_lookup.h"
#include <cstddef>

namespace nfs::audio {
int WaitRegistryMutex();
int ReleaseRegistryMutex();
namespace {
using Handler = void(unsigned value, unsigned context);
struct Node;
struct __attribute__((may_alias)) Node {
    Node* volatile next;
    unsigned unk_04;
    Handler* volatile handler;
    volatile unsigned context;
};
struct __attribute__((may_alias)) OwnerPrefix {
    unsigned char unk_00[8];
    Node* volatile first;
};
static_assert(offsetof(OwnerPrefix, first) == 8);
static_assert(offsetof(Node, next) == 0 && offsetof(Node, handler) == 8 && offsetof(Node, context) == 12);
} // namespace

__attribute__((noipa)) void MessageBankNodeLists::SendIncoming(void* owner, volatile Word* input) {
    Node* node = static_cast<volatile OwnerPrefix*>(owner)->first;
    while (node != nullptr) {
        const unsigned context = node->context;
        const unsigned value = input[0];
        Handler* const handler = node->handler;
        handler(value, context);
        node = node->next;
    }
}
__attribute__((noipa)) int MessageBankNodeLists::ForwardIncoming(volatile Word* input) {
    WaitRegistryMutex();
    // The secondary checked operation owns its original borrowed-word front.
    void* const item = reinterpret_cast<void*>(input[1]);
    void* const handle = reinterpret_cast<void*>(input[0]);
    const int reply = PushSecondaryHandle(handle, item);
    ReleaseRegistryMutex();
    return reply;
}
__attribute__((noipa)) int MessageBankDirectoryLookup::FunctionLockedIncoming(void* output, volatile LockedWord* input) {
    WaitRegistryMutex();
    const int reply = FindFunction(output, reinterpret_cast<const void*>(input[0]));
    ReleaseRegistryMutex();
    return reply;
}
} // namespace nfs::audio
