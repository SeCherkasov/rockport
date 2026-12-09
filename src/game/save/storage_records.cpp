#include "game/save/storage_records.h"
#include "game/save/storage.h"

#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::save {
namespace {
template <class T>
volatile T& Cell(T& value) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(&value);
}
}

void StorageDiskInfo::Reset() {
    Cell(unknown00) |= ~0u;
    Cell(unknown04) |= ~0u;
    Cell(unknown08) = 0;
    Cell(unknown0c) = 0;
    Cell(unknown10) = 0;
    Cell(unknown14) = 0;
    Cell(unknown15) = 0;
}
StorageDiskInfo* StorageDiskInfo::Initialize() {
    Reset();
    return this;
}
void StorageFileRecord::Reset() {
    Cell(unk_04[3]) = 0;
    Cell(unk_04[4]) = 0;
    Cell(unk_04[5]) = 0;
    Cell(name) = nullptr;
    Cell(unk_04[0]) = 8;
    Cell(unk_04[1]) = 0;
    Cell(unk_04[2]) = 0;
    Cell(unk_1c[1]) = 0;
    Cell(unk_1c[0]) = 0;
    Cell(unk_1c[5]) = 0;
    Cell(unk_1c[4]) = 0;
    Cell(unk_1c[3]) = 0;
    Cell(unk_1c[2]) = 0;
}
StorageFileRecord* StorageFileRecord::Initialize() {
    Cell(unk_04[3]) = 0;
    Cell(unk_04[4]) = 0;
    Cell(unk_04[5]) = 0;
    Reset();
    return this;
}
static_assert(offsetof(StorageFileRecord, unk_1c) == 0x1c);
static_assert(offsetof(StorageFileRecord, unk_22) == 0x22);

void StorageCountedValue::Clear() {
    Cell(count) = 0;
    Cell(value) = 0;
}
StorageCountedValue* StorageCountedValue::Initialize() {
    Clear();
    return this;
}
unsigned StorageDeviceDescriptor::Assign(unsigned first, unsigned second,
                                          unsigned third, unsigned fourth) {
    unsigned words[]{first, second, third, fourth};
    return AssignBorrowed(words);
}
unsigned StorageDeviceDescriptor::AssignBorrowed(volatile unsigned* words) {
    Cell(unknown00) = words[0];
    Cell(unknown04) = words[1];
    Cell(unknown08) = words[2];
    const unsigned fourth = words[3];
    Cell(unknown0c) = fourth;
    return fourth;
}
StorageDeviceDescriptor* StorageDeviceDescriptor::CopyFrom(
    const StorageDeviceDescriptor& source) {
    unsigned third, fourth;
    return CopyWithTail(source, third, fourth);
}
StorageDeviceDescriptor* StorageDeviceDescriptor::CopyWithTail(
    const StorageDeviceDescriptor& source, unsigned& third, unsigned& fourth) {
    // Each source load follows the preceding destination store, including
    // overlaps. The last two loaded words are also native register results.
    Cell(unknown00) = Cell(source.unknown00);
    Cell(unknown04) = Cell(source.unknown04);
    third = Cell(source.unknown08);
    Cell(unknown08) = third;
    fourth = Cell(source.unknown0c);
    Cell(unknown0c) = fourth;
    return this;
}
void StorageSixWordRecord::Clear() {
    Cell(unknown00) = 0;
    Cell(unknown04) = 0;
    Cell(unknown08) = 0;
    Cell(unknown0c) = 0;
    Cell(unknown10) = 0;
    Cell(unknown14) = 0;
}
StorageSixWordRecord* StorageSixWordRecord::Initialize() {
    Clear();
    return this;
}
void StorageElevenWordRecord::Clear() {
    Cell(unknown00) = 0;
    Cell(unknown04) = 0;
    Cell(unknown08) = 0;
    Cell(unknown0c) = 0;
    Cell(unknown10) = 0;
    Cell(unknown14) = 0;
    Cell(unknown18) = 0;
    Cell(unknown1c) = 0;
    Cell(unknown20) = 0;
    Cell(unknown24) = 0;
    Cell(unknown28) = 0;
}
StorageElevenWordRecord* StorageElevenWordRecord::Initialize() {
    Clear();
    return this;
}
unsigned StorageCommandRecord::Clear() {
    FillWords(this, 0, sizeof(*this) / sizeof(unsigned));
    return 0;
}
unsigned StorageCommandRecord::Initialize(unsigned requestedOperation) {
    return InitializeBorrowed(requestedOperation);
}
unsigned StorageCommandRecord::InitializeBorrowed(
    const volatile unsigned& requestedOperation) {
    Clear();
    const unsigned value = requestedOperation;
    Cell(operation) = value;
    return value;
}
StorageThreeWordState* StorageThreeWordState::Initialize() {
    Cell(unknown00) = 0;
    Cell(unknown08) = ~0u;
    Cell(unknown04) = 4;
    return this;
}
SaveFileHeader* InitializeFileHeader(SaveFileHeader& header) {
    header.Clear();
    return &header;
}
unsigned PackStorageCode(unsigned first, unsigned second, unsigned third, unsigned fourth) {
    // Whole words participate in each OR; these arguments are not bytes.
    return ((((fourth << 8) | third) << 8 | second) << 8) | first;
}
unsigned NormalizeStorageCode(unsigned code) {
    return code < 4 ? code : 4u;
}

// Only the physical entries borrow this frame. Saving caller registers gives
// the small record operations their proven EAX/ECX/EDX outcomes independently
// of the platform C++ member ABI; words remain in the original caller cells.
struct __attribute__((may_alias)) StorageRecordFrame {
    volatile unsigned eax, ecx, edx;
    unsigned returnAddress;
    volatile unsigned words[4];
};
static_assert(offsetof(StorageRecordFrame, words) == 0x10);

struct StorageRecordEntries {
    template <class T>
    static T& Self(StorageRecordFrame* frame) {
        return *reinterpret_cast<T*>(frame->ecx);
    }
    static void ResetDisk(StorageRecordFrame* frame) {
        Self<StorageDiskInfo>(frame).Reset();
        frame->eax = 0;
    }
    static void ConstructDisk(StorageRecordFrame* frame) {
        frame->eax = reinterpret_cast<unsigned>(Self<StorageDiskInfo>(frame).Initialize());
    }
    static void ResetFile(StorageRecordFrame* frame) {
        Self<StorageFileRecord>(frame).Reset();
        frame->eax = 0;
    }
    static void ConstructFile(StorageRecordFrame* frame) {
        frame->eax = reinterpret_cast<unsigned>(Self<StorageFileRecord>(frame).Initialize());
    }
    static void ClearPair(StorageRecordFrame* frame) {
        Self<StorageCountedValue>(frame).Clear();
    }
    static void ConstructPair(StorageRecordFrame* frame) {
        frame->eax = reinterpret_cast<unsigned>(Self<StorageCountedValue>(frame).Initialize());
    }
    static void ClearSix(StorageRecordFrame* frame) {
        Self<StorageSixWordRecord>(frame).Clear();
        frame->eax = 0;
    }
    static void ConstructSix(StorageRecordFrame* frame) {
        frame->eax = reinterpret_cast<unsigned>(Self<StorageSixWordRecord>(frame).Initialize());
        frame->ecx = 0;
    }
    static void ClearEleven(StorageRecordFrame* frame) {
        Self<StorageElevenWordRecord>(frame).Clear();
        frame->eax = 0;
    }
    static void ConstructEleven(StorageRecordFrame* frame) {
        frame->eax = reinterpret_cast<unsigned>(Self<StorageElevenWordRecord>(frame).Initialize());
    }
    static void SetDescriptor(StorageRecordFrame* frame) {
        frame->eax = Self<StorageDeviceDescriptor>(frame).AssignBorrowed(frame->words);
    }
    static void CopyDescriptor(StorageRecordFrame* frame) {
        auto& target = Self<StorageDeviceDescriptor>(frame);
        const auto& source = *reinterpret_cast<const StorageDeviceDescriptor*>(frame->words[0]);
        unsigned third, fourth;
        frame->eax = reinterpret_cast<unsigned>(target.CopyWithTail(source, third, fourth));
        frame->ecx = fourth;
        frame->edx = third;
    }
    static void ClearCommand(StorageRecordFrame* frame) {
        frame->eax = Self<StorageCommandRecord>(frame).Clear();
        frame->ecx = 0;
    }
    static void InitializeCommand(StorageRecordFrame* frame) {
        auto& target = Self<StorageCommandRecord>(frame);
        const unsigned self = frame->ecx;
        frame->eax = target.InitializeBorrowed(frame->words[0]);
        frame->ecx = 0;
        frame->edx = self;
    }
    static void ConstructHeader(StorageRecordFrame* frame) {
        frame->eax = reinterpret_cast<unsigned>(InitializeFileHeader(Self<SaveFileHeader>(frame)));
    }
    static void ConstructState(StorageRecordFrame* frame) {
        frame->eax = reinterpret_cast<unsigned>(Self<StorageThreeWordState>(frame).Initialize());
    }
    static void PackCode(StorageRecordFrame* frame) {
        const unsigned fourth = frame->words[3];
        const unsigned third = frame->words[2];
        const unsigned second = frame->words[1];
        const unsigned first = frame->words[0];
        frame->eax = PackStorageCode(first, second, third, fourth);
    }
    static void NormalizeCode(StorageRecordFrame* frame) {
        const unsigned code = frame->words[0];
        frame->eax = NormalizeStorageCode(code);
        frame->ecx = code < 3 ? 0 : code - 3u;
    }
};
}  // namespace nfs::save

// Each helper takes one cdecl argument. The entry restores exactly the
// captured register words, then performs the native caller-stack cleanup.
#define STORAGE_ENTRY_BODY(helper, cleanup) \
    __asm__ __volatile__( \
        "pushl %%edx\n\tpushl %%ecx\n\tpushl %%eax\n\t" \
        "pushl %%esp\n\tcall %c0\n\tleal 4(%%esp), %%esp\n\t" \
        "popl %%eax\n\tpopl %%ecx\n\tpopl %%edx\n\t" cleanup \
        : : "i"(&::nfs::save::StorageRecordEntries::helper) : "memory")

namespace nfs::net {
__attribute__((naked)) unsigned NFS_THISCALL Clear6_7f3da6(void*) {
    STORAGE_ENTRY_BODY(ClearSix, "ret\n\t");
}
__attribute__((naked)) void* NFS_THISCALL Construct6_7f3ea5(void*) {
    STORAGE_ENTRY_BODY(ConstructSix, "ret\n\t");
}
__attribute__((naked)) void NFS_THISCALL Clear11_7f3dba(void*) {
    STORAGE_ENTRY_BODY(ClearEleven, "ret\n\t");
}
__attribute__((naked)) void* NFS_THISCALL Construct_7f3ebb(void*) {
    STORAGE_ENTRY_BODY(ConstructEleven, "ret\n\t");
}
__attribute__((naked)) void NFS_THISCALL Clear2_7f3e1c(void*) {
    STORAGE_ENTRY_BODY(ClearPair, "ret\n\t");
}
__attribute__((naked)) void* NFS_THISCALL Construct_7f40ce(void*) {
    STORAGE_ENTRY_BODY(ConstructPair, "ret\n\t");
}
__attribute__((naked)) unsigned NFS_THISCALL Set4_7f3dfe(void*, unsigned, unsigned, unsigned, unsigned) {
    STORAGE_ENTRY_BODY(SetDescriptor, "ret $16\n\t");
}
__attribute__((naked)) void* NFS_THISCALL Copy4_7f40a9(void*, const void*) {
    STORAGE_ENTRY_BODY(CopyDescriptor, "ret $4\n\t");
}
__attribute__((naked)) unsigned NFS_THISCALL ClearRequest_7f4173(void*) {
    STORAGE_ENTRY_BODY(ClearCommand, "ret\n\t");
}
__attribute__((naked)) unsigned NFS_THISCALL ClearRequest_7f417f(void*, unsigned) {
    STORAGE_ENTRY_BODY(InitializeCommand, "ret $4\n\t");
}
__attribute__((naked)) unsigned FourCc_7f4199(unsigned, unsigned, unsigned, unsigned) {
    STORAGE_ENTRY_BODY(PackCode, "ret\n\t");
}
__attribute__((naked)) void* NFS_THISCALL Construct7_7f59f7(void*) {
    STORAGE_ENTRY_BODY(ConstructHeader, "ret\n\t");
}
__attribute__((naked)) void* NFS_THISCALL Construct_7f5ab2(void*) {
    STORAGE_ENTRY_BODY(ConstructState, "ret\n\t");
}
__attribute__((naked)) unsigned NFS_STDCALL Code_7f5c1e(unsigned) {
    STORAGE_ENTRY_BODY(NormalizeCode, "ret $4\n\t");
}
}  // namespace nfs::net

namespace nfs::sweep11 {
__attribute__((naked)) void NFS_THISCALL ResetSeven_f3d26(void*) {
    STORAGE_ENTRY_BODY(ResetDisk, "ret\n\t");
}
__attribute__((naked)) void NFS_THISCALL ZeroInitFields_f3e78(void*) {
    STORAGE_ENTRY_BODY(ResetFile, "ret\n\t");
}
}
namespace nfs::frontend {
__attribute__((naked)) void* NFS_THISCALL Construct_7f3e70(void*) {
    STORAGE_ENTRY_BODY(ConstructDisk, "ret\n\t");
}
__attribute__((naked)) void* NFS_THISCALL Construct_7f3f10(void*) {
    STORAGE_ENTRY_BODY(ConstructFile, "ret\n\t");
}
}

#undef STORAGE_ENTRY_BODY

NFS_BIND_CODE(0x007f3d26, nfs::sweep11::ResetSeven_f3d26);
NFS_DIAGNOSTIC_CODE(0x007f3d26, nfs::sweep11::ResetSeven_f3d26);
NFS_BIND_CODE(0x007f3e78, nfs::sweep11::ZeroInitFields_f3e78);
NFS_DIAGNOSTIC_CODE(0x007f3e78, nfs::sweep11::ZeroInitFields_f3e78);
NFS_BIND_CODE(0x007f3e70, nfs::frontend::Construct_7f3e70);
NFS_DIAGNOSTIC_CODE(0x007f3e70, nfs::frontend::Construct_7f3e70);
NFS_BIND_CODE(0x007f3f10, nfs::frontend::Construct_7f3f10);
NFS_DIAGNOSTIC_CODE(0x007f3f10, nfs::frontend::Construct_7f3f10);

NFS_BIND_CODE(0x007f3da6, nfs::net::Clear6_7f3da6);
NFS_DIAGNOSTIC_CODE(0x007f3da6, nfs::net::Clear6_7f3da6);
NFS_BIND_CODE(0x007f3dba, nfs::net::Clear11_7f3dba);
NFS_DIAGNOSTIC_CODE(0x007f3dba, nfs::net::Clear11_7f3dba);
NFS_BIND_CODE(0x007f3ddd, nfs::net::Clear2_7f3e1c);
NFS_DIAGNOSTIC_CODE(0x007f3ddd, nfs::net::Clear2_7f3e1c);
NFS_BIND_CODE(0x007f3e1c, nfs::net::Clear2_7f3e1c);
NFS_DIAGNOSTIC_CODE(0x007f3e1c, nfs::net::Clear2_7f3e1c);
NFS_BIND_CODE(0x007f3dfe, nfs::net::Set4_7f3dfe);
NFS_DIAGNOSTIC_CODE(0x007f3dfe, nfs::net::Set4_7f3dfe);
NFS_BIND_CODE(0x007f3ea5, nfs::net::Construct6_7f3ea5);
NFS_DIAGNOSTIC_CODE(0x007f3ea5, nfs::net::Construct6_7f3ea5);
NFS_BIND_CODE(0x007f3ebb, nfs::net::Construct_7f3ebb);
NFS_DIAGNOSTIC_CODE(0x007f3ebb, nfs::net::Construct_7f3ebb);
NFS_BIND_CODE(0x007f3eef, nfs::net::Construct_7f40ce);
NFS_DIAGNOSTIC_CODE(0x007f3eef, nfs::net::Construct_7f40ce);
NFS_BIND_CODE(0x007f40ce, nfs::net::Construct_7f40ce);
NFS_DIAGNOSTIC_CODE(0x007f40ce, nfs::net::Construct_7f40ce);
NFS_BIND_CODE(0x007f40a9, nfs::net::Copy4_7f40a9);
NFS_DIAGNOSTIC_CODE(0x007f40a9, nfs::net::Copy4_7f40a9);
NFS_BIND_CODE(0x007f4173, nfs::net::ClearRequest_7f4173);
NFS_DIAGNOSTIC_CODE(0x007f4173, nfs::net::ClearRequest_7f4173);
NFS_BIND_CODE(0x007f417f, nfs::net::ClearRequest_7f417f);
NFS_DIAGNOSTIC_CODE(0x007f417f, nfs::net::ClearRequest_7f417f);
NFS_BIND_CODE(0x007f4199, nfs::net::FourCc_7f4199);
NFS_DIAGNOSTIC_CODE(0x007f4199, nfs::net::FourCc_7f4199);
NFS_BIND_CODE(0x007f59f7, nfs::net::Construct7_7f59f7);
NFS_DIAGNOSTIC_CODE(0x007f59f7, nfs::net::Construct7_7f59f7);
NFS_BIND_CODE(0x007f5a2b, nfs::net::ClearRequest_7f4173);
NFS_DIAGNOSTIC_CODE(0x007f5a2b, nfs::net::ClearRequest_7f4173);
NFS_BIND_CODE(0x007f5ab2, nfs::net::Construct_7f5ab2);
NFS_DIAGNOSTIC_CODE(0x007f5ab2, nfs::net::Construct_7f5ab2);
NFS_BIND_CODE(0x007f5c1e, nfs::net::Code_7f5c1e);
NFS_DIAGNOSTIC_CODE(0x007f5c1e, nfs::net::Code_7f5c1e);
