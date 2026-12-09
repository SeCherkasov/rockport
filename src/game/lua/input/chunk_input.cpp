#include "game/lua/input/chunk_input.h"

#include "core/fill.h"
#include "game/file/streams/stream.h"

namespace nfs::lua {
struct __attribute__((may_alias)) ChunkInitArguments {
    ChunkInputStream* volatile stream;
    ChunkReader* volatile reader;
    void* volatile context;
    unsigned volatile unk_10;
};
struct __attribute__((may_alias)) ChunkReadArguments {
    ChunkInputStream* volatile stream;
    unsigned char* volatile output;
    unsigned volatile count;
};
struct __attribute__((may_alias)) FileReadArguments {
    ValueStack* volatile unusedState;
    FileChunkReader* volatile holder;
    unsigned* volatile count;
};
static_assert(sizeof(ChunkInitArguments) == 16);
static_assert(offsetof(ChunkInitArguments, unk_10) == 12);
static_assert(sizeof(ChunkReadArguments) == 12);
static_assert(offsetof(ChunkReadArguments, output) == 4);
static_assert(offsetof(ChunkReadArguments, count) == 8);
static_assert(sizeof(FileReadArguments) == 12);
static_assert(offsetof(FileReadArguments, count) == 8);

namespace {
template <class T>
T* Offset(T* pointer, unsigned bytes) {
    return reinterpret_cast<T*>(reinterpret_cast<unsigned>(pointer) + bytes);
}

// Refill publishes the chunk before dereferencing its first byte. Those stores
// and that read also occur in Read's native peek path, even though it restores
// the consumed byte immediately afterwards.
unsigned PublishFirst(ChunkInputStream* stream, const unsigned char* block,
                      unsigned size) {
    stream->cursor = block;
    stream->remaining = size - 1;
    const unsigned first = *reinterpret_cast<const unsigned char volatile*>(block);
    stream->cursor = Offset(block, 1);
    return first;
}
}  // namespace

ChunkInputStream* ChunkInputStream::InitializeArguments(ChunkInitArguments& incoming) {
    ChunkInputStream* const stream = incoming.stream;
    ChunkReader* const reader = incoming.reader;
    void* const context = incoming.context;
    stream->reader = reader;
    const unsigned extra = incoming.unk_10;
    stream->context = context;
    stream->unk_10 = extra;
    stream->remaining = 0;
    stream->cursor = nullptr;
    return stream;
}

int ChunkInputStream::RefillArguments(unsigned volatile* streamCell) {
    ChunkInputStream* const stream = reinterpret_cast<ChunkInputStream*>(*streamCell);
    void* const context = stream->context;
    ChunkReader* const reader = stream->reader;
    const unsigned char* const block = reader(nullptr, context, const_cast<unsigned*>(streamCell));
    if (block == nullptr) {
        return -1;
    }
    const unsigned size = *streamCell;
    if (size == 0) {
        return -1;
    }
    return static_cast<int>(PublishFirst(stream, block, size));
}

int ChunkInputStream::LookaheadArguments(unsigned volatile* streamCell) {
    ChunkInputStream* const stream = reinterpret_cast<ChunkInputStream*>(*streamCell);
    if (stream->remaining == 0) {
        void* const context = stream->context;
        // As in Refill, the reader borrows the original stream argument word.
        const unsigned char* const block = stream->reader(
            nullptr, context, const_cast<unsigned*>(streamCell));
        if (block == nullptr) return -1;
        const unsigned size = *streamCell;
        if (size == 0) return -1;
        PublishFirst(stream, block, size);
        stream->remaining = size;
        stream->cursor = block;
    }
    return *static_cast<const unsigned char volatile*>(stream->cursor);
}

unsigned ChunkInputStream::ReadArguments(ChunkReadArguments& incoming) {
    unsigned wanted = incoming.count;
    if (wanted == 0) {
        return 0;
    }
    ChunkInputStream* const stream = incoming.stream;
    do {
        if (stream->remaining == 0) {
            void* const context = stream->context;
            ChunkReader* const reader = stream->reader;
            const unsigned char* const block = reader(
                nullptr, context, const_cast<unsigned*>(&incoming.count));
            if (block == nullptr) {
                return wanted;
            }
            const unsigned size = incoming.count;
            if (size == 0) {
                return wanted;
            }
            PublishFirst(stream, block, size);
            stream->remaining = size;
            stream->cursor = block;
        }
        const unsigned available = stream->remaining;
        const unsigned step = wanted <= available ? wanted : available;
        const unsigned char* const source = stream->cursor;
        unsigned char* const destination = incoming.output;
        const unsigned words = step >> 2;
        nfs::CopyWords(destination, source, words);
        // The actual output cell is reloaded between the DWORD run and tail.
        unsigned char* const output = incoming.output;
        nfs::CopyBytes(Offset(destination, words * 4), Offset(source, words * 4), step & 3);
        const unsigned remaining = stream->remaining;
        const unsigned char* const cursor = stream->cursor;
        wanted -= step;
        stream->remaining = remaining - step;
        stream->cursor = Offset(cursor, step);
        incoming.output = Offset(output, step);
    } while (wanted != 0);
    return 0;
}

const unsigned char* FileChunkReader::ReadArguments(FileReadArguments& incoming) {
    FileChunkReader* const holder = incoming.holder;
    nfs::file::Stream* const stream = holder->stream;
    if ((*reinterpret_cast<const unsigned char volatile*>(
             reinterpret_cast<const unsigned char*>(stream) + 0xc) & 0x10) != 0) {
        return nullptr;
    }
    unsigned char* const buffer = holder->buffer;
    const unsigned read = nfs::file::StreamService::Read(buffer, 1, 0x200, stream);
    unsigned* const count = incoming.count;
    *count = read;
    return read != 0 ? buffer : nullptr;
}

const unsigned char* BufferChunkReader::Take(ValueStack*, void* context, unsigned* count) {
    auto* const holder = static_cast<BufferChunkReader*>(context);
    const unsigned length = holder->length;
    if (length == 0) {
        return nullptr;
    }
    *count = length;
    holder->length = 0;
    return holder->bytes;
}

ChunkInputStream* __attribute__((naked, noipa)) ChunkInputStream::Initialize(
    ChunkInputStream*, ChunkReader*, void*, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&InitializeArguments) : "memory");
}
int __attribute__((naked, noipa)) ChunkInputStream::Refill(ChunkInputStream*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&RefillArguments) : "memory");
}
int __attribute__((naked, noipa)) ChunkInputStream::Lookahead(ChunkInputStream*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&LookaheadArguments) : "memory");
}
unsigned __attribute__((naked, noipa)) ChunkInputStream::Read(ChunkInputStream*, void*, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&ReadArguments) : "memory");
}
const unsigned char* __attribute__((naked, noipa)) FileChunkReader::Read(ValueStack*, void*, unsigned*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&ReadArguments) : "memory");
}
}  // namespace nfs::lua
