#include "core/original_data/shared/text_tokens.h"
#include "game/string/byte_string.h"
#include "game/runtime/security_cookie_storage.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "game/net/transport/peer_reply_status.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <cstddef>

namespace nfs::net {
namespace {
struct __attribute__((may_alias)) TextArgument {
    const char* volatile text;
};
struct __attribute__((may_alias)) ReplyFrame {
    volatile char value[0x20];
    volatile unsigned cookie;
};
static_assert(sizeof(void*) == 4);
static_assert(offsetof(ReplyFrame, cookie) == 0x20);
static_assert(sizeof(ReplyFrame) == 0x24);


const char* Add(const char* text, unsigned count) {
    return reinterpret_cast<const char*>(reinterpret_cast<unsigned>(text) + count);
}
char Byte(const char* text) {
    return *reinterpret_cast<const volatile char*>(text);
}
const char* Find(const char* text, unsigned literal) {
    return ::nfs::str::bytes::FindSubstring(
        text, reinterpret_cast<const char*>(literal));
}
void ReadValue(const char* text, ReplyFrame& frame) {
    const char* const found = Find(text, NFS_AT(rdata_008C8360));
    if (found == nullptr) return;
    const char* const equals = ::nfs::str::bytes::Find(found, '=');
    if (equals == nullptr) return;
    const char* source = Add(equals, 1);
    unsigned count = 0;
    do {
        const char byte = Byte(source);
        if (byte == '\r' || byte == '\n') break;
        frame.value[count] = byte;
        ++count;
        source = Add(source, 1);
    } while (count < 0x1f);
    frame.value[count] = 0;
}
unsigned NameLength(const char* name) {
    unsigned count = 0;
    while (Byte(Add(name, count)) != 0) ++count;
    return count;
}
void PublishStatus(volatile int* status, ReplyFrame& frame) {
    for (unsigned index = 0; index != 3; ++index) {
        // Each name pointer is read only when that comparison is reached.
        const char* const name = *reinterpret_cast<const char* const volatile*>(
            NFS_AT(data_0090D4E4) + index * 4u);
        const unsigned length = NameLength(name);
        if (::nfs::str::bytes::ComparePrefix(
                const_cast<const char*>(frame.value), name, length) == 0) {
            *status = static_cast<int>(index);
            break;
        }
    }
}
const char* AfterFirstLine(const char* text) {
    const char* line = Find(text, NFS_AT(lineFeedToken));
    if (line != nullptr && Byte(line) == '\n') {
        char next;
        do {
            next = Byte(Add(line, 1));
            line = Add(line, 1);
        } while (next == '\n');
    }
    return line;
}
// Native863D79 loads the fresh cookie into ECX, preserving the line in EAX.
// The checker owns the resulting full EAX: no saved pointer is restored after it.
const char* __attribute__((naked, noipa)) Finish(unsigned, const char*) {
    asm volatile("movl 4(%%esp),%%ecx\n\t"
                 "movl 8(%%esp),%%eax\n\t"
                 "jmp %P[check]"
                 :: [check] "i"(&::nfs::runtime::StackCookie::CheckNative) : "memory");
}
}  // namespace

const char* __attribute__((noipa)) PeerReplyStatus::ReadIncoming(
        volatile int* status, const void* originalText, void* scratch) {
    auto& argument = *static_cast<const TextArgument*>(originalText);
    auto& frame = *static_cast<ReplyFrame*>(scratch);
    // Native863CC3/CC9 hold the cookie and text before publishing -1.
    const unsigned cookie = ::nfs::runtime::ReadSecurityCookie();
    const char* const text = argument.text;
    frame.cookie = cookie;
    *status = -1;
    // Failed searches intentionally leave the 32 value bytes uninitialized.
    ReadValue(text, frame);
    PublishStatus(status, frame);
    const char* const line = AfterFirstLine(text);
    return Finish(frame.cookie, line);
}
const char* __attribute__((noipa)) PeerReplyStatus::Read(
        const char* text, volatile int* status) {
    ReplyFrame frame;
    return ReadIncoming(status, &text, &frame);
}
}  // namespace nfs::net
