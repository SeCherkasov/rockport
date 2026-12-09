#include "game/net/link/outgoing_message_stream.h"
#include "core/fill.h"
#include "core/hook.h"

#include <cstddef>
#include <cstdint>

namespace nfs::sweep49 {
int Reserve_85ac70(const void* stream, int length);
void Encrypt_85ad10(void* stream, unsigned char* data, int length);
}

namespace nfs::net {
void Pump_851c50(void* connection);
int ReserveStreamSpaceBody(void* connection, int wanted, int slack);
int Sign_85ac90(void** keys, unsigned char* packet, int length);

struct __attribute__((packed, may_alias)) OutgoingMessageStream::Arguments {
    OutgoingMessageStream* volatile connection;
    volatile unsigned firstTag;
    volatile unsigned secondTag;
    const void* volatile payload;
    volatile int length;
};

namespace {
struct __attribute__((packed, may_alias)) StreamFields {
    unsigned char reserved00[0x64];
    volatile unsigned cursor;
    unsigned char reserved68[8];
    unsigned char* volatile base;
    unsigned char reserved74[0x1a];
    volatile unsigned short flag8e;
};
static_assert(offsetof(StreamFields, cursor) == 0x64);
static_assert(offsetof(StreamFields, base) == 0x70);
static_assert(offsetof(StreamFields, flag8e) == 0x8e);

StreamFields& Fields(OutgoingMessageStream* connection) {
    return *reinterpret_cast<StreamFields*>(connection);
}

void** CipherState(OutgoingMessageStream* connection) {
    return reinterpret_cast<void**>(reinterpret_cast<std::uintptr_t>(connection) + 0xe4u);
}

}  // namespace

void OutgoingMessageStream::StoreHeader(volatile unsigned char* block, unsigned size,
                                        const Arguments* arguments) {
    // The original interleaves its tag reads with individual byte stores.
    block[8] = static_cast<unsigned char>(size >> 24);
    const unsigned first = arguments->firstTag;
    block[9] = static_cast<unsigned char>(size >> 16);
    block[10] = static_cast<unsigned char>(size >> 8);
    block[0] = static_cast<unsigned char>(first >> 24);
    block[1] = static_cast<unsigned char>(first >> 16);
    block[3] = static_cast<unsigned char>(first);
    const unsigned second = arguments->secondTag;
    block[2] = static_cast<unsigned char>(first >> 8);
    block[4] = static_cast<unsigned char>(second >> 24);
    block[11] = static_cast<unsigned char>(size);
    block[5] = static_cast<unsigned char>(second >> 16);
    block[6] = static_cast<unsigned char>(second >> 8);
    block[7] = static_cast<unsigned char>(second);
}

int OutgoingMessageStream::Append(OutgoingMessageStream*, unsigned, unsigned,
                                  const void*, int) {
    asm volatile(
        "lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: [body] "i" (&AppendBorrowed) : "eax", "ecx", "edx", "memory", "cc");
}

int OutgoingMessageStream::AppendBorrowed(const Arguments* arguments) {
    static_assert(sizeof(Arguments) == 20 && offsetof(Arguments, firstTag) == 4 &&
                  offsetof(Arguments, secondTag) == 8 && offsetof(Arguments, payload) == 12 &&
                  offsetof(Arguments, length) == 16);
    auto* connection = arguments->connection;
    Pump_851c50(connection);

    const int length = arguments->length;
    unsigned payloadLength = static_cast<unsigned>(length);
    if (length < 0) {
        payloadLength = ::nfs::TextLength(static_cast<const char*>(arguments->payload)) + 1u;
    }

    const int reserved = ::nfs::sweep49::Reserve_85ac70(
        CipherState(connection), __builtin_bit_cast(int, payloadLength + 12u));
    // 851850 is the EBX/two-stack-word entry to this existing ordinary body.
    if (ReserveStreamSpaceBody(connection, reserved, 0x8000) < reserved) {
        return -1;
    }

    const unsigned cursor = Fields(connection).cursor;
    auto* const base = Fields(connection).base;
    auto* const block = reinterpret_cast<unsigned char*>(
        reinterpret_cast<std::uintptr_t>(base) + cursor);
    if (__builtin_bit_cast(int, payloadLength) > 0) {
        ::nfs::CopyBlock(block + 12, arguments->payload, payloadLength);
        connection = arguments->connection;
    }

    auto& current = Fields(connection);
    current.cursor = current.cursor + static_cast<unsigned>(reserved);
    StoreHeader(block, static_cast<unsigned>(reserved), arguments);

    auto** const stream = CipherState(connection);
    (void)Sign_85ac90(stream, block, reserved);
    ::nfs::sweep49::Encrypt_85ad10(stream, block, reserved);
    if (arguments->firstTag == 0x40746963u) {
        current.flag8e = 0;
    }
    Pump_851c50(connection);
    return 0;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x008521b0, nfs::net::OutgoingMessageStream::Append);
NFS_DIAGNOSTIC_CODE(0x008521b0, nfs::net::OutgoingMessageStream::Append);
