#include "game/car/physics/rbtrailer.h"
#include "platform/debug_break.h"

#include "core/hook.h"
#include "game/car/physics/rbvehicle.h"
#include "core/opaque.h"
#include "game/memory/legacy/memory.h"
#include "platform/runtime_cleanup.h"
#include "game/car/original_data/objects.h"

namespace nfs::message {
unsigned* RBComplexParams_TypeName(unsigned*);
}
namespace nfs::car {

namespace {
using Word = unsigned __attribute__((may_alias));

Word ReadWord(const void* base, unsigned offset) {
    const unsigned address = reinterpret_cast<unsigned>(base) + offset;
    return *reinterpret_cast<const volatile Word*>(address);
}
unsigned char ReadByte(const void* base, unsigned offset) {
    const unsigned address = reinterpret_cast<unsigned>(base) + offset;
    return *reinterpret_cast<const volatile unsigned char*>(address);
}

// The factory leaves word 0C and bytes 2D..2F uninitialized. The base body
// receives this exact record shape; fields with unknown meaning stay unnamed.
struct TrailerParameters {
    volatile unsigned unk_00, unk_04, unk_08, unk_0c;
    volatile unsigned unk_10, unk_14, unk_18, unk_1c;
    volatile unsigned unk_20, unk_24, unk_28;
    volatile unsigned char unk_2c;
    unsigned char padding_2d[3];
    volatile unsigned unk_30, unk_34;

    void CopyFrom(const void* parameters) {
        const unsigned first = ReadWord(parameters, 0);
        const unsigned second = ReadWord(parameters, 4);
        unk_00 = first;
        const unsigned third = ReadWord(parameters, 8);
        unk_04 = second;
        const unsigned fourth = ReadWord(parameters, 0x10);
        unk_08 = third;
        const unsigned fifth = ReadWord(parameters, 0x14);
        unk_10 = fourth;
        const unsigned sixth = ReadWord(parameters, 0x18);
        unk_14 = fifth;
        const unsigned seventh = ReadWord(parameters, 0x1c);
        unk_18 = sixth;
        const unsigned eighth = ReadWord(parameters, 0x20);
        unk_1c = seventh;
        const unsigned ninth = ReadWord(parameters, 0x24);
        unk_20 = eighth;
        const unsigned tenth = ReadWord(parameters, 0x28);
        unk_24 = ninth;
        const unsigned char byte = ReadByte(parameters, 0x2c);
        unk_28 = tenth;
        const unsigned eleventh = ReadWord(parameters, 0x30);
        const unsigned twelfth = ReadWord(parameters, 0x34);
        unk_2c = byte;
        unk_30 = eleventh;
        unk_34 = twelfth;
    }
};
static_assert(sizeof(TrailerParameters) == 0x38);
static_assert(offsetof(TrailerParameters, unk_2c) == 0x2c);
static_assert(offsetof(TrailerParameters, unk_30) == 0x30);

struct TrailerCreation {
    volatile unsigned* const originalWord;
    void** const source;
    void* result = nullptr;
    volatile bool allocationCredit = false;

    const void* ReadParameters() {
        const void* record = reinterpret_cast<const void*>(ReadWord(source, 0));
        message::RBComplexParams_TypeName(const_cast<unsigned*>(originalWord));
        if (ReadWord(record, 4) != 0xa6b47facu) {
            record = nullptr;
        } else {
            unsigned recordName = ReadWord(record, 0);
            asm volatile("" : "+r"(recordName) : : "memory");
            if (recordName != *originalWord) {
                ::nfs::platform::BreakIntoDebugger();
                record = nullptr;
            }
        }
        // A rejected record still reaches the native read at address 8.
        return reinterpret_cast<const void*>(ReadWord(record, 8));
    }

    static void Build(void* payload) {
        auto& state = *static_cast<TrailerCreation*>(payload);
        TrailerParameters parameters;
        parameters.CopyFrom(state.ReadParameters());
        void* allocation = memory::FastMemAlloc(memory::kFastMem, sizeof(RBTrailer), nullptr);
        *state.originalWord = reinterpret_cast<unsigned>(allocation);
        asm volatile("" : "+r"(allocation) : : "memory");
        state.allocationCredit = true;
        if (allocation != nullptr) {
            state.result = RBTrailer::ConstructEntry(allocation, state.source, &parameters);
        }
        state.allocationCredit = false;
    }
    static void Release(void* payload) {
        auto& state = *static_cast<TrailerCreation*>(payload);
        if (state.allocationCredit) {
            state.allocationCredit = false;
            memory::FastMem::ReleaseBlock(reinterpret_cast<void*>(*state.originalWord), sizeof(RBTrailer));
        }
    }
};
}  // namespace

void RBTrailer::InstallInterfaceTables() {
    primaryTable = NFS_AT(rdata_008ACDE0);
    interfaceTable_08 = NFS_AT(rdata_008ACC80, 0x154);
    interfaceTable_48 = NFS_AT(rdata_008ACC80, 0xa8);
    interfaceTable_50 = NFS_AT(rdata_008ACC80);
    interfaceTable_58 = NFS_AT(rdata_008ACC0C, 0x6c);
    interfaceTable_60 = NFS_AT(rdata_008ACC0C, 0x34);
    interfaceTable_64 = NFS_AT(rdata_008ACC0C, 0x30);
    interfaceTable_68 = NFS_AT(rdata_008ACC0C, 0x20);
    interfaceTable_130 = NFS_AT(rdata_008ACC0C);
}

void* NFS_THISCALL RBTrailer::ConstructEntry(void* self, void** source, void* parameters) {
    RBVehicle::ConstructEntry(self, source, parameters);
    static_cast<RBTrailer*>(self)->InstallInterfaceTables();
    return self;
}
void NFS_THISCALL RBTrailer::DestroyEntry(void* self) {
    static_cast<RBTrailer*>(self)->InstallInterfaceTables();
    RBVehicle::DestroyEntry(self);
}
void* RBTrailer::CreateIncoming(volatile unsigned* originalWord) {
    void** const source = reinterpret_cast<void**>(*originalWord);
    TrailerCreation creation{originalWord, source};
    platform::RunWithRuntimeCleanup(&TrailerCreation::Build, &TrailerCreation::Release, &creation);
    return creation.result;
}
__attribute__((naked, noipa)) void* RBTrailer::CreateEntry(void**) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P[run]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : [run] "i"(&RBTrailer::CreateIncoming) : "memory");
}
void* RBTrailer::DeleteIncoming(void* self, const volatile unsigned char* flags) {
    DestroyEntry(self);
    if ((*flags & 1u) != 0 && self != nullptr) {
        memory::FastMemFree(memory::kFastMem, self, sizeof(RBTrailer), nullptr);
    }
    return self;
}
__attribute__((naked, noipa)) void* NFS_THISCALL RBTrailer::DeleteEntry(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[run]\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 : : [run] "i"(&RBTrailer::DeleteIncoming) : "memory");
}

#define TRAILER_DELETE_ADJUSTER(Name, Offset) \
    __attribute__((naked, noipa)) void* NFS_THISCALL RBTrailer::Name(void*, unsigned) { \
        asm volatile("sub $%c[offset],%%ecx\n\tjmp %P[target]" \
                     : : [offset] "i"(Offset), [target] "i"(&RBTrailer::DeleteEntry) : "memory"); \
    }
TRAILER_DELETE_ADJUSTER(DeleteFrom08, 0x08)
TRAILER_DELETE_ADJUSTER(DeleteFrom48, 0x48)
TRAILER_DELETE_ADJUSTER(DeleteFrom50, 0x50)
TRAILER_DELETE_ADJUSTER(DeleteFrom58, 0x58)
TRAILER_DELETE_ADJUSTER(DeleteFrom68, 0x68)
TRAILER_DELETE_ADJUSTER(DeleteFrom130, 0x130)
#undef TRAILER_DELETE_ADJUSTER

}  // namespace nfs::car

NFS_BIND_CODE(0x006b8300, nfs::car::RBTrailer::ConstructEntry);
NFS_DIAGNOSTIC_CODE(0x006b8300, nfs::car::RBTrailer::ConstructEntry);
NFS_BIND_CODE(0x006b83f0, nfs::car::RBTrailer::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x006b83f0, nfs::car::RBTrailer::DestroyEntry);
NFS_BIND_CODE(0x006b83c0, nfs::car::RBTrailer::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x006b83c0, nfs::car::RBTrailer::DeleteEntry);
NFS_BIND_CODE(0x006b8440, nfs::car::RBTrailer::CreateEntry);
NFS_DIAGNOSTIC_CODE(0x006b8440, nfs::car::RBTrailer::CreateEntry);
NFS_BIND_CODE(0x006b8360, nfs::car::RBTrailer::DeleteFrom08);
NFS_DIAGNOSTIC_CODE(0x006b8360, nfs::car::RBTrailer::DeleteFrom08);
NFS_BIND_CODE(0x006b8370, nfs::car::RBTrailer::DeleteFrom48);
NFS_DIAGNOSTIC_CODE(0x006b8370, nfs::car::RBTrailer::DeleteFrom48);
NFS_BIND_CODE(0x006b8380, nfs::car::RBTrailer::DeleteFrom50);
NFS_DIAGNOSTIC_CODE(0x006b8380, nfs::car::RBTrailer::DeleteFrom50);
NFS_BIND_CODE(0x006b8390, nfs::car::RBTrailer::DeleteFrom58);
NFS_DIAGNOSTIC_CODE(0x006b8390, nfs::car::RBTrailer::DeleteFrom58);
NFS_BIND_CODE(0x006b83a0, nfs::car::RBTrailer::DeleteFrom68);
NFS_DIAGNOSTIC_CODE(0x006b83a0, nfs::car::RBTrailer::DeleteFrom68);
NFS_BIND_CODE(0x006b83b0, nfs::car::RBTrailer::DeleteFrom130);
NFS_DIAGNOSTIC_CODE(0x006b83b0, nfs::car::RBTrailer::DeleteFrom130);
