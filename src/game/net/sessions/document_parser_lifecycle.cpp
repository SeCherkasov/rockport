#include "game/string/byte_string.h"
#include "game/net/legacy/documentparserprefix.h"
#include "game/net/sessions/document_parser_transitions.h"
#include "game/net/sessions/session_request_queue.h"
#include "game/memory/allocation/heap.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net {
int ReleaseSlot_840590(void* owner, int handle);

namespace {
constexpr int kPopElement = 0x1000;
constexpr int kLastDepth = 15;
constexpr int kEmptyDescription = 6;

// Only these two words of the callback description are inspected.
struct __attribute__((may_alias)) DescriptionView {
    unsigned char unk_00[0x0c];
    volatile unsigned state;
    const char* volatile name;
};
static_assert(offsetof(DescriptionView, state) == 0x0c);
static_assert(offsetof(DescriptionView, name) == 0x10);

struct __attribute__((may_alias)) TextStateView {
    volatile unsigned state;
    char name[0x200];
};
static_assert(offsetof(TextStateView, name) == 4);

TextStateView& TextState(DocumentParserRuntimePrefix* parser) {
    return *reinterpret_cast<TextStateView*>(reinterpret_cast<unsigned>(parser) + 0x18cu);
}
volatile unsigned char& Unknown8e9(DocumentParserRuntimePrefix* parser) {
    return *reinterpret_cast<volatile unsigned char*>(
        reinterpret_cast<unsigned>(parser) + 0x8e9u);
}
volatile std::int32_t& ElementAtDepth(DocumentParserRuntimePrefix* parser, int depth) {
    // Native indexing wraps at32 bits; no extra range/null policy is introduced.
    const unsigned address = reinterpret_cast<unsigned>(parser) + 0x18u +
                             static_cast<unsigned>(depth) * 4u;
    return *reinterpret_cast<volatile std::int32_t*>(address);
}
int CurrentElement(DocumentParserRuntimePrefix* parser) {
    const int depth = static_cast<volatile DocumentParserRuntimePrefix*>(parser)->field_58;
    return ElementAtDepth(parser, depth);
}

void PublishDescriptionState(DocumentParserRuntimePrefix* parser,
                             const DescriptionView* description) {
    volatile auto& fields = *parser;
    const unsigned state = description->state;
    TextState(parser).state = state;
    // This second read follows publication even if the two views overlap.
    if (description->state == 0) {
        const int depth = fields.field_58;
        if (depth < kLastDepth) {
            const int nextDepth = depth + 1;
            fields.field_58 = nextDepth;
            ElementAtDepth(parser, nextDepth) = kEmptyDescription;
        }
        fields.field_5c = 0;
        Unknown8e9(parser) = 0;
        return;
    }
    // Both native writes are witnessed; preserve them as distinct accesses.
    Unknown8e9(parser) = 0;
    Unknown8e9(parser) = 0;
    fields.field_5c = 2;
    fields.field_60 = -1;
}
} // namespace

void DocumentParserRuntimePrefix::Destroy(DocumentParserRuntimePrefix* parser) {
    volatile auto& fields = *parser;
    const int firstHandle = fields.field_64;
    void* const firstOwner = fields.field_00;
    ReleaseSlot_840590(firstOwner, firstHandle);
    const int secondHandle = fields.field_68;
    void* const secondOwner = fields.field_00;
    ReleaseSlot_840590(secondOwner, secondHandle);
    ::nfs::memory::HeapFree(parser);
}

int DocumentParserRuntimePrefix::CloseElement(DocumentParserRuntimePrefix* parser, int token) {
    const int top = CurrentElement(parser);
    if (token != top) return token;
    volatile auto& fields = *parser;
    if (fields.field_5c == 1) {
        if (top == 1) {
            auto* const owner = static_cast<SessionRequestQueue*>(fields.field_00);
            SessionRequestQueue::ResetReason(owner, 0);
        } else {
            const int request = fields.field_6c;
            auto* const owner = static_cast<SessionRequestQueue*>(fields.field_00);
            SessionRequestQueue::Cancel(owner, request);
        }
        fields.field_5c = 0;
    }
    return fields.field_5c;
}

void DocumentParserRuntimePrefix::AdjustStack(DocumentParserRuntimePrefix* parser,
                                              int code, int raise) {
    volatile auto& fields = *parser;
    if (code == kPopElement) {
        const int depth = fields.field_58;
        if (depth > 0) fields.field_58 = depth - 1;
        return;
    }
    if (code >= 7) return;
    if (code == 0) {
        while (CurrentElement(parser) != 0) AdjustStack(parser, kPopElement, 1);
        return;
    }
    const int depth = fields.field_58;
    if (depth >= kLastDepth) return;
    if (raise == 1) fields.field_58 = depth + 1;
    const int currentDepth = fields.field_58;
    ElementAtDepth(parser, currentDepth) = code;
}

void DocumentParserRuntimePrefix::LoadDescription(void*, const void* input,
                                                  DocumentParserRuntimePrefix* parser) {
    auto* const description = static_cast<const DescriptionView*>(input);
    const char* const name = description->name;
    if (name != nullptr) {
        ::nfs::str::bytes::CopyTerminated(TextState(parser).name, 0x200, name);
    } else {
        *reinterpret_cast<volatile char*>(TextState(parser).name) = 0;
    }
    PublishDescriptionState(parser, description);
}

void DocumentParserRuntimePrefix::Accept(DocumentParserRuntimePrefix* parser, int code, ...) {
    const int current = CurrentElement(parser);
    if (code != kPopElement) {
        const unsigned rowAddress = reinterpret_cast<unsigned>(DocumentParserTransitions()) +
                                    static_cast<unsigned>(current) * 3u;
        const auto* row = reinterpret_cast<const volatile signed char*>(rowAddress);
        int index = 0;
        while (index < 3 && row[index] != code) ++index;
        if (index == 3) return;
        if (current == 3) {
            AdjustStack(parser, code, 0);
            return;
        }
    }
    AdjustStack(parser, code, 1);
}
} // namespace nfs::net

NFS_BIND_CODE(0x00835a90, nfs::net::DocumentParserRuntimePrefix::Destroy);
NFS_DIAGNOSTIC_CODE(0x00835a90, nfs::net::DocumentParserRuntimePrefix::Destroy);
NFS_BIND_CODE(0x00835ca0, nfs::net::DocumentParserRuntimePrefix::CloseElement);
NFS_DIAGNOSTIC_CODE(0x00835ca0, nfs::net::DocumentParserRuntimePrefix::CloseElement);
NFS_BIND_CODE(0x00835d00, nfs::net::DocumentParserRuntimePrefix::AdjustStack);
NFS_DIAGNOSTIC_CODE(0x00835d00, nfs::net::DocumentParserRuntimePrefix::AdjustStack);
NFS_BIND_CODE(0x00835d80, nfs::net::DocumentParserRuntimePrefix::LoadDescription);
NFS_DIAGNOSTIC_CODE(0x00835d80, nfs::net::DocumentParserRuntimePrefix::LoadDescription);
NFS_BIND_CODE(0x00836650, nfs::net::DocumentParserRuntimePrefix::Accept);
NFS_DIAGNOSTIC_CODE(0x00836650, nfs::net::DocumentParserRuntimePrefix::Accept);
