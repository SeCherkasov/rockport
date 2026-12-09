#include "game/runtime/diagnostics/diagnostic_report.h"
#include "game/file/streams/stream.h"
#include "game/file/streams/buffers.h"
#include "core/original.h"
#include "game/runtime/original_data/objects.h"
#include <cstddef>

namespace nfs::file {
struct __attribute__((may_alias)) StreamPushbackArguments {
    int value;
    Stream* stream;
};
static_assert(sizeof(StreamPushbackArguments) == 8);
static_assert(offsetof(StreamPushbackArguments, stream) == 4);
namespace {
// These words may also overlap the original incoming packet or byte buffer.
struct __attribute__((may_alias)) PushbackState {
    unsigned cursor;
    unsigned count;
    unsigned base;
    unsigned flags;
};
static_assert(sizeof(PushbackState) == 0x10);
static_assert(offsetof(PushbackState, cursor) == offsetof(Stream, ptr));
static_assert(offsetof(PushbackState, count) == offsetof(Stream, count));
static_assert(offsetof(PushbackState, base) == offsetof(Stream, base));
static_assert(offsetof(PushbackState, flags) == offsetof(Stream, flag));
}

__attribute__((noipa)) int StreamService::PushBackIncoming(
    const volatile StreamPushbackArguments& input) {
    if (input.stream == nullptr) {
        const int reply = ::nfs::runtime::DiagnosticReport::Report(2,
            reinterpret_cast<const char*>(NFS_AT(rdata_008B8C8C)), 0x63, nullptr,
            reinterpret_cast<const char*>(NFS_AT(rdata_008B8AD0)));
        if (reply == 1) asm volatile("int3" : : : "memory");
    }
    Stream* const stream = input.stream;
    auto& state = *reinterpret_cast<volatile PushbackState*>(stream);
    if (input.value == -1) return -1;
    if ((state.flags & 1u) == 0) {
        if ((state.flags & 0x80u) == 0) return -1;
        if ((state.flags & 2u) != 0) return -1;
    }
    if (state.base == 0) StreamBuffers::Allocate(stream);
    const unsigned cursor = state.cursor;
    if (cursor == state.base) {
        if (state.count != 0) return -1;
        state.cursor = state.cursor + 1u;
    }
    if ((state.flags & 0x40u) != 0) {
        state.cursor = state.cursor - 1u;
        const signed char stored = *reinterpret_cast<volatile signed char*>(state.cursor);
        const signed char wanted = *reinterpret_cast<const volatile signed char*>(&input.value);
        if (stored != wanted) {
            state.cursor = state.cursor + 1u;
            return -1;
        }
    } else {
        state.cursor = state.cursor - 1u;
        const unsigned destination = state.cursor;
        const unsigned char value = *reinterpret_cast<const volatile unsigned char*>(&input.value);
        *reinterpret_cast<volatile unsigned char*>(destination) = value;
    }
    state.count = state.count + 1u;
    state.flags = state.flags & ~0x10u;
    state.flags = state.flags | 1u;
    return input.value & 0xff;
}
} // namespace nfs::file
