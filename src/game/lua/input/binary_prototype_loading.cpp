#include "game/lua/input/binary_prototype_loading.h"

#include "game/lua/debug/bytecode_validation.h"
#include "game/lua/input/binary_chunk_reader.h"
#include "game/lua/input/binary_chunk_validation.h"
#include "game/lua/input/binary_prototype_names.h"
#include "game/lua/memory/function_prototype.h"
#include "game/lua/parser/binary_prototype_sections.h"
#include "core/original.h"
#include "game/lua/original_data/objects.h"

namespace nfs::lua {
void RunError_613880(void* state, const char* format, ...);

namespace {
// The source and function header are distinct from the section-owned arrays.
struct __attribute__((may_alias)) PrototypeHeader {
    unsigned char unk_00[0x20];
    PrototypeName* volatile source;
    unsigned char unk_24[0x18];
    int volatile definingLine;
    unsigned char unk_40[4];
    unsigned char volatile upvalueCount;
    unsigned char volatile parameterCount;
    unsigned char volatile isVararg;
    unsigned char volatile stackSize;
};
static_assert(offsetof(PrototypeHeader, source) == 0x20);
static_assert(offsetof(PrototypeHeader, definingLine) == 0x3c);
static_assert(offsetof(PrototypeHeader, upvalueCount) == 0x44);
static_assert(offsetof(PrototypeHeader, parameterCount) == 0x45);
static_assert(offsetof(PrototypeHeader, isVararg) == 0x46);
static_assert(offsetof(PrototypeHeader, stackSize) == 0x47);
static_assert(sizeof(PrototypeHeader) == sizeof(FunctionPrototype));

class PrototypeLoadingSession {
public:
    explicit PrototypeLoadingSession(BinaryChunkLoadState* load) : load_(load) {}

    FunctionPrototype* Load(volatile unsigned* incoming) {
        prototype_ = FunctionPrototype::Create(load_->state);
        ReadSource(incoming);
        ReadHeader();
        ReadSections();
        Validate();
        return prototype_;
    }
private:
    PrototypeHeader& Header() const {
        return *reinterpret_cast<PrototypeHeader*>(prototype_);
    }
    void ReadSource(volatile unsigned* incoming) {
        auto* const source = BinaryPrototypeNames::ReadString(load_);
        Header().source = source;
        if (source == nullptr) {
            // The reader may have changed its caller's original parent cell.
            Header().source = reinterpret_cast<PrototypeName*>(incoming[1]);
        }
    }
    void ReadHeader() {
        Header().definingLine = BinaryChunkReader::ReadInteger(load_);
        Header().upvalueCount = static_cast<unsigned char>(BinaryChunkReader::ReadByte(load_));
        Header().parameterCount = static_cast<unsigned char>(BinaryChunkReader::ReadByte(load_));
        Header().isVararg = static_cast<unsigned char>(BinaryChunkReader::ReadByte(load_));
        Header().stackSize = static_cast<unsigned char>(BinaryChunkReader::ReadByte(load_));
    }
    void ReadSections() {
        BinaryPrototypeSections::ReadLineNumbers(load_, prototype_);
        BinaryPrototypeSections::ReadLocals(load_, prototype_);
        BinaryPrototypeNames::ReadUpvalues(load_, prototype_);
        BinaryPrototypeSections::ReadConstants(load_, prototype_);
        BinaryPrototypeSections::ReadInstructions(load_, prototype_);
    }
    void Validate() {
        const int instructions = __builtin_bit_cast(int, prototype_->instructionCount);
        if (BytecodeValidation::Inspect(prototype_, instructions, 0xff) == 0) {
            const char* const name = load_->name;
            ValueStack* const state = load_->state;
            RunError_613880(state,
                reinterpret_cast<const char*>(NFS_AT_INT(rdata_008A46C4)), name);
        }
    }

    BinaryChunkLoadState* load_;
    FunctionPrototype* prototype_ = nullptr;
};
}  // namespace

FunctionPrototype* BinaryPrototypeLoading::LoadPrototypeIncoming(volatile unsigned* cells) {
    auto* const load = reinterpret_cast<BinaryChunkLoadState*>(cells[0]);
    PrototypeLoadingSession session(load);
    return session.Load(cells);
}

FunctionPrototype* BinaryPrototypeLoading::LoadPrototype(BinaryChunkLoadState*, PrototypeName*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&LoadPrototypeIncoming) : "memory");
}

FunctionPrototype* BinaryPrototypeLoading::LoadChunk(
    ValueStack* state, ChunkInputStream* stream, void* buffer) {
    const char* name = reinterpret_cast<const char*>(stream->unk_10);
    const unsigned char first = *reinterpret_cast<const volatile unsigned char*>(name);
    if (first == '@' || first == '=') {
        ++name;
    } else if (first == 0x1b) {
        name = reinterpret_cast<const char*>(NFS_AT_INT(rdata_008A46D4));
    }
    // The swap word remains unspecified until ReadHeader publishes it.
    BinaryChunkLoadState load;
    load.name = name;
    load.state = state;
    load.stream = stream;
    load.buffer = buffer;
    BinaryChunkValidation::ReadHeader(&load);
    return LoadPrototype(&load, nullptr);
}
}  // namespace nfs::lua
