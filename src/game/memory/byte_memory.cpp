#include "game/memory/byte_memory.h"
#include "core/fill.h"
#include "core/hook.h"
#include <cstdint>

namespace nfs::memory {
namespace {
// The game copy accepts unaligned words and permits source/destination aliasing.
struct __attribute__((packed, may_alias)) ForwardCopyWord { unsigned value; };
static_assert(sizeof(ForwardCopyWord) == 4);
static_assert(alignof(ForwardCopyWord) == 1);
static_assert(sizeof(std::uintptr_t) == 4);
}  // namespace

unsigned CopyForward(void* destination, const void* source, unsigned count) {
    std::uintptr_t out = reinterpret_cast<std::uintptr_t>(destination);
    std::uintptr_t in = reinterpret_cast<std::uintptr_t>(source);
    unsigned words = count >> 2;
    while (words != 0u) {
        const unsigned word =
            reinterpret_cast<const volatile ForwardCopyWord*>(in)->value;
        reinterpret_cast<volatile ForwardCopyWord*>(out)->value = word;
        in += 4u;
        out += 4u;
        --words;
    }
    unsigned tail = count & 3u;
    while (tail != 0u) {
        const unsigned char byte =
            *reinterpret_cast<const volatile unsigned char*>(in);
        *reinterpret_cast<volatile unsigned char*>(out) = byte;
        ++in;
        ++out;
        --tail;
    }
    return count;
}

void* Copy(void* dst, const void* src, unsigned count) {
    unsigned char* d = static_cast<unsigned char*>(dst);
    const unsigned char* s = static_cast<const unsigned char*>(src);
    const unsigned target = reinterpret_cast<unsigned>(d);
    const unsigned source = reinterpret_cast<unsigned>(s);
    if (target > source && target < source + count) {
        while (count != 0) {
            --count;
            d[count] = s[count];
        }
    } else {
        for (unsigned i = 0; i < count; ++i) {
            d[i] = s[i];
        }
    }
    return dst;
}

void* Fill(void* destination, int value, unsigned count) {
    if (count == 0u) {
        return destination;
    }
    unsigned char* out = static_cast<unsigned char*>(destination);
    const unsigned char byte = static_cast<unsigned char>(value);
    unsigned left = count;
    if (left >= 4u) {
        const unsigned head =
            (0u - reinterpret_cast<unsigned>(out)) & 3u;
        if (head != 0u) {
            left -= head;
            ::nfs::FillBytes(out, byte, head);
            out += head;
        }
        const unsigned word = static_cast<unsigned>(byte) * 0x01010101u;
        const unsigned words = left >> 2;
        left &= 3u;
        if (words != 0u) {
            ::nfs::FillWords(out, word, words);
            out += words * 4u;
        }
    }
    if (left != 0u) {
        ::nfs::FillBytes(out, byte, left);
    }
    return destination;
}

void MoveBytes(void* destination, const void* source,
               unsigned count) {
    unsigned char* const out = static_cast<unsigned char*>(destination);
    const unsigned char* const in = static_cast<const unsigned char*>(source);

    const int gap = static_cast<int>(reinterpret_cast<unsigned>(out) -
                                     reinterpret_cast<unsigned>(in));
    if (gap <= 0 || static_cast<int>(count) <= gap) {
        ::nfs::CopyBlock(out, in, count);
        return;
    }

    const unsigned span = static_cast<unsigned>(gap);
    unsigned char* cursor = out + count;
    int left = static_cast<int>(count);
    do {
        cursor -= span;
        ::nfs::CopyBlock(cursor, cursor - span, span);
        left -= gap;
    } while (left >= gap);

    ::nfs::CopyBlock(out, in, static_cast<unsigned>(left));
}

int AllBytesEqual(ByteEqualityArguments& arguments) {
    int equal = 1;
    for (;;) {
        const unsigned count = arguments.remaining;
        arguments.remaining = count - 1u;
        if (count == 0) return equal;
        const unsigned char wanted = static_cast<unsigned char>(arguments.value);
        const auto* data = reinterpret_cast<const volatile unsigned char*>(arguments.cursor);
        const unsigned char actual = *data;
        arguments.cursor = arguments.cursor + 1u;
        if (actual != wanted) equal = 0;
    }
}

}  // namespace nfs::memory
NFS_BIND_CODE(0x004694a0, nfs::memory::CopyForward);
NFS_DIAGNOSTIC_CODE(0x004694a0, nfs::memory::CopyForward);
NFS_BIND_CODE(0x005b0e60, nfs::memory::CopyForward);
NFS_DIAGNOSTIC_CODE(0x005b0e60, nfs::memory::CopyForward);
NFS_BIND_CODE(0x006673f0, nfs::memory::CopyForward);
NFS_DIAGNOSTIC_CODE(0x006673f0, nfs::memory::CopyForward);
NFS_BIND_CODE(0x0085bb60, nfs::memory::CopyForward);
NFS_DIAGNOSTIC_CODE(0x0085bb60, nfs::memory::CopyForward);
