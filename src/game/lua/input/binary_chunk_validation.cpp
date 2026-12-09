#include "game/lua/input/chunk_validation_text.h"
#include "core/original_data/shared/mixed_record_tokens.h"
#include "game/lua/input/binary_chunk_validation.h"
#include "game/math/scalar/integer_conversion_x87.h"
#include "game/lua/input/binary_prototype_loading.h"
#include "core/original.h"
#include "game/lua/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::lua {
void RunError_613880(void* state, const char* format, ...);
namespace {
using Error = void(void*, const char*, ...);
const char* Text(unsigned address) { return reinterpret_cast<const char*>(address); }
}

void BinaryChunkValidation::ReadSignature(BinaryChunkLoadState* load) {
    const auto* cursor = reinterpret_cast<const volatile signed char*>(NFS_AT_INT(rdata_008A41FC, 8));
    for (;;) {
        const int byte = BinaryChunkReader::ReadByte(load);
        const int expected = *cursor;
        if (byte != expected) {
            if (*cursor != 0) {
                const char* const name = load->name;
                ValueStack* const state = load->state;
                ::nfs::Named<Error>(&RunError_613880)(state, Text(NFS_AT_INT(rdata_008A4518)), name);
            }
            return;
        }
        ++cursor;
        if (*cursor == 0) return;
    }
}

void BinaryChunkValidation::UnexpectedEnd(BinaryChunkLoadState* load) {
    const char* const name = load->name;
    ValueStack* const state = load->state;
    // The native entry has a returning cleanup path after the diagnostic call.
    ::nfs::Named<Error>(&RunError_613880)(state, Text(NFS_AT_INT(rdata_008A4498)), name);
}

void BinaryChunkValidation::CheckSize(BinaryChunkLoadState* load, const char* label, int expected) {
    const int actual = BinaryChunkReader::ReadByte(load) & 255;
    if (actual != expected) {
        const char* const name = load->name;
        ValueStack* const state = load->state;
        ::nfs::Named<Error>(&RunError_613880)(state, Text(NFS_AT_INT(rdata_008A452C)),
                                          name, label, expected, actual);
    }
}

// The probe is truncated as a signed 64-bit x87 value; only its low word is tested.
unsigned __attribute__((noipa, optimize("no-omit-frame-pointer")))
BinaryChunkValidation::ReadProbe(BinaryChunkLoadState* load) {
    unsigned low;
    asm volatile("push %[load]\n\tcall %P[read]\n\tadd $4,%%esp\n\tcall %P[truncate]"
        : "=a"(low)
        : [load] "m"(load), [read] "i"(&BinaryChunkReader::ReadNumber),
          [truncate] "i"(&::nfs::math::TruncateX87ToInt64)
        : "ecx", "edx", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return low;
}

void BinaryChunkValidation::CheckSizeIncoming(
        int expected, BinaryChunkLoadState* load, const char* const volatile& labelCell) {
    asm volatile("" : "+r"(load), "+r"(expected) : : "memory");
    const int actual = BinaryChunkReader::ReadByte(load) & 255;
    if (actual != expected) {
        const char* const name = load->name;
        ValueStack* const state = load->state;
        const char* const label = labelCell;
        RunError_613880(state, Text(NFS_AT_INT(rdata_008A452C)),
                       name, label, expected, actual);
    }
}

void BinaryChunkValidation::ReadHeader(BinaryChunkLoadState* load) {
    ReadSignature(load);
    const int version = BinaryChunkReader::ReadByte(load) & 255;
    if (version > 0x50) {
        const char* const name = load->name;
        ValueStack* const state = load->state;
        ::nfs::Named<Error>(&RunError_613880)(state, Text(NFS_AT_INT(rdata_008A45E4)),
                                          name, version / 16, version % 16, 5, 0);
    }
    if (version < 0x50) {
        const char* const name = load->name;
        ValueStack* const state = load->state;
        ::nfs::Named<Error>(&RunError_613880)(state, Text(NFS_AT_INT(rdata_008A45AC)),
                                          name, version / 16, version % 16, 5, 0);
    }
    load->swap = (BinaryChunkReader::ReadByte(load) & 255) != 1 ? 1u : 0u;
    CheckSize(load, Text(NFS_AT_INT(rdata_008A45A0, 8)), 4);
    CheckSize(load, Text(NFS_AT_INT(rdata_008A45A0)), 4);
    CheckSize(load, Text(NFS_AT_INT(rdata_008A4594)), 4);
    CheckSize(load, Text(NFS_AT_INT(luaChunkOpcodeSizeName)), 6);
    CheckSize(load, Text(NFS_AT_INT(sharedSingleLetterA)), 8);
    CheckSize(load, Text(NFS_AT_INT(sharedSingleLetterB)), 9);
    CheckSize(load, Text(NFS_AT_INT(sharedSingleLetterC)), 9);
    CheckSize(load, Text(NFS_AT_INT(rdata_008A3CD0)), 4);
    if (ReadProbe(load) != 0x01df5e76u) {
        const char* const name = load->name;
        ValueStack* const state = load->state;
        ::nfs::Named<Error>(&RunError_613880)(state, Text(NFS_AT_INT(luaUnsupportedNumberFormat)), name);
    }
}

void* BinaryChunkValidation::LoadChunk(BinaryChunkLoadState* load) {
    ReadHeader(load);
    return BinaryPrototypeLoading::LoadPrototype(load, nullptr);
}
}  // namespace nfs::lua
