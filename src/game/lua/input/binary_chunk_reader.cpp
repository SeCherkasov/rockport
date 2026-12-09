#include "game/lua/input/binary_chunk_reader.h"
#include "game/lua/input/binary_chunk_validation.h"
#include "game/lua/errors/runtime_error.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/lua/original_data/objects.h"
namespace nfs::lua {
namespace {
// Block/vector count is pending before the fresh stream-pointer read.
unsigned __attribute__((naked, noipa)) ReadWhole(BinaryChunkLoadState*, void*, unsigned) {
    asm volatile("mov 4(%%esp),%%eax\n\tpush 12(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "mov 4(%%eax),%%eax\n\tpush 12(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "add $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\tret"
        :: "i"(&ChunkInputStream::Read) : "memory");
}
// Scalar paths load the stream first, then construct the three-word packet.
unsigned __attribute__((naked, noipa)) ReadScalar(BinaryChunkLoadState*, volatile unsigned*) {
    asm volatile("mov 4(%%esp),%%eax\n\tmov 4(%%eax),%%eax\n\t"
        "push $4\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push 12(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "add $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\tret"
        :: "i"(&ChunkInputStream::Read) : "memory");
}
}
int BinaryChunkReader::ReadByte(BinaryChunkLoadState* load) {
    asm volatile("" : "+r"(load) : : "memory");
    ChunkInputStream* const initial = load->stream;
    const unsigned remaining = initial->remaining;
    initial->remaining = remaining - 1u;
    if (remaining != 0) {
        ChunkInputStream* const stream = load->stream;
        const unsigned char* const cursor = stream->cursor;
        const int byte = *static_cast<const volatile unsigned char*>(cursor);
        stream->cursor = reinterpret_cast<const unsigned char*>(
            reinterpret_cast<unsigned>(cursor) + 1u);
        return byte;
    }

    ChunkInputStream* const stream = load->stream;
    void* const context = stream->context;
    ChunkReader* const reader = stream->reader;
    unsigned size;
    const unsigned char* const block = reader(nullptr, context, &size);
    // Null blocks may leave size unspecified: test the pointer first.
    if (block == nullptr) UnexpectedEnd(load);
    const unsigned count = size;
    if (count == 0) UnexpectedEnd(load);
    stream->cursor = block;
    stream->remaining = count - 1u;
    const int byte = *static_cast<const volatile unsigned char*>(block);
    stream->cursor = reinterpret_cast<const unsigned char*>(
        reinterpret_cast<unsigned>(block) + 1u);
    return byte;
}
[[noreturn]] void BinaryChunkReader::UnexpectedEnd(BinaryChunkLoadState* load) {
    const char* const name = load->name;
    ValueStack* const state = load->state;
    RuntimeError::Format(state, reinterpret_cast<const char*>(NFS_AT(rdata_008A4498)), name);
}
void BinaryChunkReader::ReadExact(BinaryChunkLoadState* load, void* destination, unsigned bytes) {
    asm volatile("" : "+r"(load) : : "memory");
    ChunkInputStream* const stream = load->stream;
    if (ChunkInputStream::Read(stream, destination, bytes) != 0) {
        BinaryChunkValidation::UnexpectedEnd(load);
    }
}
unsigned BinaryChunkReader::ReadBlock(BinaryChunkLoadState* load, void* destination, unsigned bytes) {
    if (load->swap != 0) {
        unsigned cursor = reinterpret_cast<unsigned>(destination) + bytes - 1u;
        unsigned answer = 0;
        for (unsigned remaining = bytes; remaining != 0; --remaining, --cursor) {
            answer = static_cast<unsigned>(ReadByte(load));
            *reinterpret_cast<volatile unsigned char*>(cursor) = static_cast<unsigned char>(answer);
        }
        return answer;
    }
    const unsigned missing = ReadWhole(load, destination, bytes);
    if (missing != 0) UnexpectedEnd(load);
    return missing;
}
unsigned BinaryChunkReader::ReadVector(BinaryChunkLoadState* load, void* destination,
                                     unsigned count, unsigned itemSize) {
    if (load->swap != 0) {
        unsigned last = reinterpret_cast<unsigned>(destination) + itemSize - 1u;
        for (unsigned remaining = count; remaining != 0; --remaining, last += itemSize) {
            unsigned cursor = last;
            for (unsigned left = itemSize; left != 0; --left, --cursor) {
                const int byte = ReadByte(load);
                *reinterpret_cast<volatile unsigned char*>(cursor) = static_cast<unsigned char>(byte);
            }
        }
        return 0;
    }
    const unsigned missing = ReadWhole(load, destination, count * itemSize);
    if (missing != 0) UnexpectedEnd(load);
    return missing;
}
void BinaryChunkReader::ReadFourBytes(BinaryChunkLoadState* load, volatile unsigned* destination) {
    if (load->swap != 0) {
        unsigned cursor = reinterpret_cast<unsigned>(destination) + 3u;
        for (unsigned remaining = 4; remaining != 0; --remaining) {
            *reinterpret_cast<volatile unsigned char*>(cursor) = static_cast<unsigned char>(ReadByte(load));
            --cursor;
        }
    } else if (ReadScalar(load, destination) != 0) {
        UnexpectedEnd(load);
    }
}
int BinaryChunkReader::ReadInteger(BinaryChunkLoadState* load) {
    volatile unsigned word;
    ReadFourBytes(load, &word);
    const int answer = __builtin_bit_cast(int, static_cast<unsigned>(word));
    if (answer < 0) {
        const char* const name = load->name;
        ValueStack* const state = load->state;
        RuntimeError::Format(state, reinterpret_cast<const char*>(NFS_AT(rdata_008A44B8)), name);
    }
    return answer;
}
unsigned BinaryChunkReader::ReadSize(BinaryChunkLoadState* load) {
    volatile unsigned word;
    ReadFourBytes(load, &word);
    return word;
}
long double BinaryChunkReader::ReadNumber(BinaryChunkLoadState* load) {
    volatile unsigned word;
    ReadFourBytes(load, &word);
    long double number;
    asm volatile("flds %1" : "=t"(number) : "m"(word));
    return number;
}
}  // namespace nfs::lua
