#include "core/original_data/shared/online_mixed_operands.h"
#include "core/original_data/shared/text_tokens.h"
#include "game/lua/strings/interned_string.h"
#include "game/runtime/locale/characters.h"
#include "game/lua/values/scalar_text_conversion.h"
#include "game/lua/input/chunk_loader.h"
#include "game/lua/parser/chunk_parser.h"
#include "game/lua/strings/string_format.h"
#include "game/file/streams/registry.h"
#include "game/file/streams/static_streams.h"
#include "game/file/streams/byte_input.h"
#include "game/runtime/thread_errors.h"
#include "core/original.h"
#include "game/lua/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::lua {
const char* PushFormat_6137d0(void*, const char*, ...);
namespace {
template<class T> volatile T& At(void* p, unsigned offset) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(p) + offset);
}
const char* Text(unsigned address) { return reinterpret_cast<const char*>(address); }

// The reader's size destination is the caller's original fourth word.
const unsigned char* __attribute__((noipa, optimize("no-omit-frame-pointer")))
PrimeIncoming(ChunkInputStream* stream, unsigned volatile* arguments) {
    const unsigned char* answer;
    asm volatile("mov %[stream],%%edi\n\tmov %[arguments],%%esi\n\t"
        "mov 8(%%esi),%%ecx\n\tmov 4(%%esi),%%eax\n\tlea 12(%%esi),%%edx\n\t"
        "push %%edx\n\tpush %%ecx\n\tpush $0\n\t"
        "mov %%eax,8(%%edi)\n\tmov %%ecx,12(%%edi)\n\t"
        "movl $0,(%%edi)\n\tmovl $0,4(%%edi)\n\tcall *%%eax\n\tadd $12,%%esp"
        : "=a"(answer) : [stream] "m"(stream), [arguments] "m"(arguments)
        : "ecx", "edx", "esi", "edi", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return answer;
}

// Holds the three formatting words until the following two-word open returns.
void* __attribute__((noipa, optimize("no-omit-frame-pointer")))
OpenNamed(ValueStack* state, const char* name) {
    void* answer;
    asm volatile("mov %[name],%%esi\n\tmov %[state],%%edi\n\t"
        "push %%esi\n\tpush %[format]\n\tpush %%edi\n\t"
        "call %P[formatCall]\n\tpush %[mode]\n\tpush %%esi\n\t"
        "call %P[open]\n\tadd $20,%%esp"
        : "=a"(answer) : [state] "m"(state), [name] "m"(name),
          [format] "i"(NFS_AT(luaChunkSourceFormat)),
          [mode] "i"(NFS_AT(lowercaseRToken)),
          [formatCall] "i"(&PushFormat_6137d0), [open] "i"(&nfs::file::StreamService::OpenDefaultSharing)
        : "ecx", "edx", "esi", "edi", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return answer;
}
void __attribute__((noipa, optimize("no-omit-frame-pointer")))
PushStandardName(ValueStack* state, Value* top) {
    asm volatile("mov %[top],%%esi\n\tmov %[state],%%edi\n\t"
        "push $6\n\tpush %[literal]\n\tpush %%edi\n\tmovl $4,(%%esi)\n\t"
        "call %P[newString]\n\tmov %%eax,4(%%esi)\n\tmov 8(%%edi),%%eax\n\t"
        "add $12,%%esp\n\tadd $8,%%eax\n\tmov %%eax,8(%%edi)"
        : : [top] "m"(top), [state] "m"(state),
            [literal] "i"(NFS_AT(rdata_008A481C)), [newString] "i"(&InternedString::Intern)
        : "eax", "ecx", "edx", "esi", "edi", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
struct Peek { int character; int space; };
Peek __attribute__((noipa, optimize("no-omit-frame-pointer")))
PeekFile(nfs::file::Stream* stream) {
    int character, space;
    asm volatile("push %[stream]\n\tpush %[stream]\n\tcall %P[get]\n\t"
        "add $4,%%esp\n\tpush %%eax\n\tcall %P[unget]\n\tmov %%eax,%%esi\n\t"
        "push %%esi\n\tcall %P[classify]\n\tadd $12,%%esp"
        : "=a"(space), "=S"(character) : [stream] "m"(stream),
          [get] "i"(&nfs::file::StreamByteInput::ReadAgain), [unget] "i"(&nfs::file::StreamService::PushBackByteLocked),
          [classify] "i"(&::nfs::runtime::LocaleCharacters::IsWhitespace)
        : "ecx", "edx", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return {character, space};
}
void* __attribute__((noipa, optimize("no-omit-frame-pointer")))
ReopenBinary(nfs::file::Stream* stream, const char* name) {
    void* answer;
    asm volatile("mov %[name],%%esi\n\tpush %[stream]\n\tcall %P[close]\n\t"
        "push %[mode]\n\tpush %%esi\n\t"
        "call %P[open]\n\tadd $12,%%esp"
        : "=a"(answer) : [stream] "m"(stream), [name] "m"(name),
          [mode] "i"(NFS_AT(binaryReadFileMode)),
          [close] "i"(&nfs::file::StreamService::Close), [open] "i"(&nfs::file::StreamService::OpenDefaultSharing)
        : "ecx", "edx", "esi", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return answer;
}
struct FileResult { int status; nfs::file::Stream* stream; unsigned failed; };
// The four load words remain pending while the stream/error snapshot is taken.
FileResult __attribute__((noipa, optimize("no-omit-frame-pointer")))
ReadFile(ValueStack* state, FileChunkReader* file, const char* name) {
    int status; nfs::file::Stream* stream; unsigned failed;
    asm volatile("mov %[file],%%esi\n\tmov %[state],%%edi\n\tmov %[name],%%ebx\n\t"
        "push %%ebx\n\tpush %%esi\n\tpush %[reader]\n\tpush %%edi\n\tcall %P[load]\n\t"
        "mov %%eax,%%edi\n\tmov (%%esi),%%eax\n\tmov 12(%%eax),%%edx\n\t"
        "add $16,%%esp\n\tand $0x20,%%edx"
        : "=D"(status), "=a"(stream), "=d"(failed)
        : [state] "m"(state), [file] "m"(file), [name] "m"(name),
          [reader] "i"(&FileChunkReader::Read), [load] "i"(&ChunkLoader::Load)
        : "ecx", "esi", "ebx", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return {status, stream, failed};
}
const char* ValueText(ValueStack* state, Value* value) {
    if (value != nullptr && (At<unsigned>(value, 0) == 4 ||
        ScalarTextConversion::ConvertNumber(state, value) != 0)) {
        return Text(At<unsigned>(value, 4) + 0x10u);
    }
    return nullptr;
}
void __attribute__((noipa)) RemoveName(ValueStack* state, int index) { state->Remove(index); }

// strerror's argument, four formatting words and two removal words share ADD28.
int __attribute__((noipa, optimize("no-omit-frame-pointer")))
PublishFileError(ValueStack* state, int index, const char* name) {
    asm volatile("mov %[state],%%edi\n\tmov %[index],%%ebx\n\tmov %[name],%%esi\n\t"
        "call %P[number]\n\tpush (%%eax)\n\tcall %P[reason]\n\tpush %%eax\n\t"
        "inc %%esi\n\tpush %%esi\n\tpush %[format]\n\tpush %%edi\n\tcall %P[formatCall]\n\t"
        "push %%ebx\n\tpush %%edi\n\tcall %P[remove]\n\tadd $28,%%esp"
        : : [state] "m"(state), [index] "m"(index), [name] "m"(name),
            [number] "i"(&nfs::runtime::ThreadErrors::Number),
            [reason] "i"(&nfs::runtime::ThreadErrors::Text),
            [format] "i"(NFS_AT(rdata_008A4708)),
            [formatCall] "i"(&StringFormat::Format), [remove] "i"(&RemoveName)
        : "eax", "ecx", "edx", "esi", "edi", "ebx", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return 2;
}
}

int __attribute__((noipa, optimize("no-optimize-sibling-calls")))
ChunkLoader::LoadIncoming(unsigned volatile* arguments) {
    unsigned name = arguments[3];
    if (name == 0) name = NFS_AT(rdata_008A3EC8, 0xc);
    ChunkInputStream stream;
    stream.unk_10 = name;
    const unsigned char* const buffer = PrimeIncoming(&stream, arguments);
    int first = -1;
    if (buffer != nullptr) {
        const unsigned size = arguments[3];
        if (size != 0) {
            stream.cursor = buffer;
            stream.remaining = size - 1u;
            const int byte = *reinterpret_cast<const volatile unsigned char*>(buffer);
            stream.cursor = reinterpret_cast<const unsigned char*>(reinterpret_cast<unsigned>(buffer) + 1u);
            if (byte != -1) {
                stream.remaining = stream.remaining + 1u;
                stream.cursor = buffer;
                first = *reinterpret_cast<const volatile unsigned char*>(buffer);
            }
        }
    }
    auto* const state = reinterpret_cast<ValueStack*>(arguments[0]);
    return ChunkParser::RunProtected(state, &stream, first == 0x1b);
}

int __attribute__((noipa, optimize("no-optimize-sibling-calls", "no-omit-frame-pointer")))
ChunkLoader::LoadBuffer(ValueStack* state, const unsigned char* bytes, unsigned length,
                            const char* name) {
    BufferChunkReader buffer;
    int status;
    // Native name/context words surround the two reader-pair publications.
    asm volatile("mov %[bytes],%%eax\n\tmov %[name],%%edx\n\t"
        "mov %[length],%%ecx\n\tpush %%edx\n\tmov %%eax,%[buffer]\n\t"
        "lea %[buffer],%%eax\n\tpush %%eax\n\tmov %%ecx,4(%%eax)\n\t"
        "mov %[state],%%ecx\n\tpush %[reader]\n\tpush %%ecx\n\t"
        "call %P[load]\n\tadd $16,%%esp"
        : "=a"(status) : [bytes] "m"(bytes), [name] "m"(name),
          [length] "m"(length), [state] "m"(state), [buffer] "m"(buffer),
          [reader] "i"(&BufferChunkReader::Take), [load] "i"(&ChunkLoader::Load)
        : "ecx", "edx", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return status;
}

namespace {
int __attribute__((noipa)) LoadFileHeld(ValueStack* state, const char* name) {
    Value* const top = state->top;
    const unsigned difference = reinterpret_cast<unsigned>(top) - reinterpret_cast<unsigned>(state->base);
    const int nameIndex = (__builtin_bit_cast(int, difference) >> 3) + 1;
    FileChunkReader file;
    auto* const standardInput = nfs::file::StandardInputStream();
    if (name == nullptr) {
        PushStandardName(state, top);
        file.stream = standardInput;
    } else {
        file.stream = static_cast<nfs::file::Stream*>(OpenNamed(state, name));
        if (file.stream == nullptr) return ChunkLoader::ReportFileError(state, nameIndex);
    }
    const Peek first = PeekFile(file.stream);
    if (first.space == 0 && ::nfs::runtime::LocaleCharacters::IsPrintable(first.character) == 0 &&
        file.stream != standardInput) {
        file.stream = static_cast<nfs::file::Stream*>(ReopenBinary(file.stream, name));
        if (file.stream == nullptr) return ChunkLoader::ReportFileError(state, nameIndex);
    }
    Value* const last = reinterpret_cast<Value*>(reinterpret_cast<unsigned>(state->top) - 8u);
    const char* const chunkName = ValueText(state, last);
    const FileResult result = ReadFile(state, &file, chunkName);
    if (result.stream != standardInput) nfs::file::StreamService::Close(result.stream);
    if (result.failed != 0) {
        state->SetTop(nameIndex);
        return ChunkLoader::ReportFileError(state, nameIndex);
    }
    state->Remove(nameIndex);
    return result.status;
}

}  // namespace

int ChunkLoader::LoadFile(ValueStack* state, const char* name) {
    // Keep the native held name in a separate packet before any callback.
    return LoadFileHeld(state, name);
}

int ChunkLoader::ReportFileError(ValueStack* state, int nameIndex) {
    Value* value;
    if (nameIndex > 0) {
        const unsigned address = reinterpret_cast<unsigned>(state->base) +
                                 (static_cast<unsigned>(nameIndex) << 3) - 8u;
        value = address < reinterpret_cast<unsigned>(state->top) ? reinterpret_cast<Value*>(address) : nullptr;
    } else {
        value = state->PseudoIndex(nameIndex);
    }
    return PublishFileError(state, nameIndex, ValueText(state, value));
}
}  // namespace nfs::lua
