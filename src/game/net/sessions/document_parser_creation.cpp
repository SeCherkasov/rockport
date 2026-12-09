#include "game/net/legacy/documentparserprefix.h"
#include "game/memory/allocation/network_heap.h"
#include "game/net/sessions/session_request_queue.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::net {

struct DocumentParserRuntimePrefix::CreationArguments {
    void* volatile owner;
    void* volatile context;
};

namespace {
constexpr unsigned kAllocationBytes = 0x8ec;
constexpr unsigned kAllocationWords = kAllocationBytes / sizeof(unsigned);

void ClearAllocation(void* storage) {
    unsigned words = kAllocationWords;
    asm volatile("rep stosl" : "+D"(storage), "+c"(words) : "a"(0u) : "memory", "cc");
}

void InitializeParser(DocumentParserRuntimePrefix* parser, void* owner, void* context) {
    volatile auto& fields = *parser;
    fields.field_00 = owner;
    fields.field_18[0] = 0;
    fields.field_58 = 0;
    fields.field_5c = 0;
    fields.context_04 = context;
}

void RegisterResponses(DocumentParserRuntimePrefix* parser, void* owner) {
    auto* const queue = static_cast<SessionRequestQueue*>(owner);
    const unsigned context = reinterpret_cast<unsigned>(parser);
    parser->field_64 = SessionRequestQueue::RegisterHandler(
        queue, 3u, CodeAddress(0x008360c0u), context);
    parser->field_68 = SessionRequestQueue::RegisterHandler(
        queue, 5u, CodeAddress(0x00835c30u), context);
}
} // namespace

DocumentParserRuntimePrefix* DocumentParserRuntimePrefix::CreateBorrowed(
    const CreationArguments* arguments) {
    auto* const parser = static_cast<DocumentParserRuntimePrefix*>(
        ::nfs::memory::AllocateNetworkBlock(kAllocationBytes));
    if (parser == nullptr) {
        return nullptr;
    }
    ClearAllocation(parser);
    // The original public words are consumed after allocation and clearing.
    void* const owner = arguments->owner;
    void* const context = arguments->context;
    InitializeParser(parser, owner, context);
    RegisterResponses(parser, owner);
    return parser;
}

DocumentParserRuntimePrefix* DocumentParserRuntimePrefix::Create(
    [[maybe_unused]] void* owner, [[maybe_unused]] void* context) {
    // Borrow only the two public cells; the ordinary worker owns its frame.
    asm volatile("lea 4(%%esp), %%eax\n\tjmp %P[worker]"
        :: [worker] "i" (&CreateBorrowed));
}
} // namespace nfs::net

NFS_BIND_CODE(0x008361f0, nfs::net::DocumentParserRuntimePrefix::Create);
NFS_DIAGNOSTIC_CODE(0x008361f0, nfs::net::DocumentParserRuntimePrefix::Create);
