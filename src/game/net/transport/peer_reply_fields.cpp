#include "game/net/transport/peer_reply_fields.h"
#include "game/string/byte_string.h"

namespace nfs::net {
namespace {
struct __attribute__((may_alias)) FieldArguments {
    char* volatile output;
    volatile int indexed;
};
static_assert(sizeof(FieldArguments) == 8);
const char* Add(const char* text, unsigned count) {
    return reinterpret_cast<const char*>(reinterpret_cast<unsigned>(text) + count);
}
int ReadIndex(const char* found, int indexed) {
    if (indexed != 1) return 1;
    const char* const dash = ::nfs::str::bytes::Find(found, '-');
    if (dash == nullptr) return -1;
    const int digit = *reinterpret_cast<const volatile signed char*>(Add(dash, 1));
    const int index = digit - '0';
    return index >= 0 && index <= 9 ? index : -1;
}
void CopyValue(char* output, const char* equals, int room) {
    const char* source = Add(equals, 1);
    unsigned taken = 0;
    if (room > 0) {
        do {
            const unsigned char byte = *reinterpret_cast<const volatile unsigned char*>(source);
            if (byte == '\r' || byte == '\n') break;
            auto* destination = reinterpret_cast<volatile unsigned char*>(
                reinterpret_cast<unsigned>(output) + taken);
            *destination = byte;
            ++taken;
            source = Add(source, 1);
        } while (static_cast<int>(taken) < room);
    }
    *reinterpret_cast<volatile unsigned char*>(
        reinterpret_cast<unsigned>(output) + taken) = 0;
}
}  // namespace

int PeerReplyFields::ReadIncoming(const char* key, int capacity, const char* text,
                                  const void* originalArguments) {
    const auto& arguments = *static_cast<const FieldArguments*>(originalArguments);
    // Native holds the first stack word before FindSubstring, but reads the
    // second only after it found a key. Keep the original cells distinct.
    char* output = arguments.output;
    asm volatile("" : "+r"(output), "+r"(key), "+r"(text) :: "memory");
    const int room = static_cast<int>(static_cast<unsigned>(capacity) - 1u);
    const char* const found = ::nfs::str::bytes::FindSubstring(text, key);
    if (found == nullptr) return -1;
    const int indexed = arguments.indexed;
    const int answer = ReadIndex(found, indexed);
    if (const char* equals = ::nfs::str::bytes::Find(found, '=')) {
        CopyValue(output, equals, room);
    }
    return answer;
}
int PeerReplyFields::Read(const char* key, int capacity, const char* text,
                          char* output, int indexed) {
    FieldArguments arguments{output, indexed};
    return ReadIncoming(key, capacity, text, &arguments);
}
}  // namespace nfs::net
