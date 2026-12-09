#include "game/string/byte_string.h"
#include "game/save/storage_consumers.h"
#include "game/save/storage_records.h"
#include "game/save/storage_interface.h"
#include "game/save/request_records.h"
#include "game/save/requests.h"
#include "game/save/storage.h"
#include "game/file/filesystem/directory.h"
#include "game/text/localized_text.h"
#include "game/video/playback/av_player_member_dispatch.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net {
void NFS_THISCALL SplitBytes_7f41b3(void*, int);
}

namespace nfs::save {
struct __attribute__((may_alias)) StorageConsumerFrame {
    unsigned eax, ecx, edx;
    unsigned returnAddress;
    volatile unsigned words[5];
};
static_assert(offsetof(StorageConsumerFrame, words) == 0x10);
namespace {
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
template<class T> volatile T& Cell(T& value) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(&value);
}
struct MemoryRequest {
    unsigned kind;
    unsigned unknown04;
    StorageCountedValue* counted;
    StorageCountedValue value;
    unsigned unknown14;
};
static_assert(sizeof(MemoryRequest) == 0x18);
static_assert(offsetof(MemoryRequest, value) == 0xc);
struct MemoryRouter;
struct MemoryRouterTable {
    using Allocate = int NFS_THISCALL(MemoryRouter*, unsigned, MemoryRequest*);
    using Release = unsigned NFS_THISCALL(MemoryRouter*, void*, unsigned);
    Allocate* allocate;
    Release* release;
};
struct MemoryRouter { MemoryRouterTable* table; };

// Capture the caller-saved outputs which these native entries leave live.
// The C++ owners below retain the data operations and borrowed caller cells.
__attribute__((naked, noinline)) void CopyNameRegisters(
        StorageConsumerFrame*, char*, const char*, unsigned) {
    asm volatile("pushl %%ebx\n\tmovl 8(%%esp), %%ebx\n\t"
        "pushl 20(%%esp)\n\tpushl 20(%%esp)\n\tpushl 20(%%esp)\n\t"
        "movl (%%ebx), %%eax\n\tmovl 4(%%ebx), %%ecx\n\tmovl 8(%%ebx), %%edx\n\t"
        "call %c0\n\tleal 12(%%esp), %%esp\n\t"
        "movl %%eax, (%%ebx)\n\tmovl %%ecx, 4(%%ebx)\n\tmovl %%edx, 8(%%ebx)\n\t"
        "popl %%ebx\n\tret"
        : : "i"(&::nfs::str::bytes::CopyPadded) : "memory");
}
void FormatKeyRegisters(StorageConsumerFrame* registers) {
    text::LocalizedTextFormatter::FormatKey(
        reinterpret_cast<text::LocalizedTextRegisters*>(registers));
}
}
void StorageOpaqueRecord::Clear() {
    FillWords(unknown00, 0, 16);
    Cell(unknown40) = 0;
    Cell(unknown44) = 0;
    Cell(unknown48) = 0;
    Cell(unknown49) = 0;
}
void StorageStatusPair::Reset() {
    Cell(unknown04) = -1;
    Cell(unknown00) = 1;
}
void StorageInterfacePrefix::SetTable() {
    Cell(table) = video::AvPlayerMemberTableAddress();
}
void StorageThreeWordState::Clear() {
    Cell(unknown00) = 0;
    Cell(unknown04) = 0;
    Cell(unknown08) = 0;
}
bool SaveStorageBackend::IsBusy() const { return Cell(busy) != 0; }
bool SaveStorageBackend::IsIdle() const { return Cell(operation) == 0; }
void StorageListing::Reset() {
    Cell(handle) = 0;
    Cell(status) = -1;
    Cell(isDirectory) = 2;
    entry.Reset();
}
StorageListing* StorageListing::Initialize() {
    entry.Initialize();
    Reset();
    return this;
}
void* StorageMemory::Allocate(unsigned bytes) {
    // The original allocator request consumes only (0, bytes, 0).
    return reinterpret_cast<void*>(Request(0, bytes, 0));
}
int StorageMemory::Request(unsigned first, unsigned bytes, unsigned third) {
    MemoryRequest request;
    Cell(request.unknown04) = third;
    auto* const router = static_cast<MemoryRouter*>(NFS_OBJ(bss_009BB428, .field_00));
    Cell(request.unknown14) = 0;
    Cell(request.value.value) = first;
    Cell(request.counted) = &request.value;
    MemoryRouterTable* const table = Cell(router->table);
    Cell(request.kind) = 2;
    Cell(request.value.count) = 1;
    return table->allocate(router, bytes, &request);
}
unsigned StorageMemory::Release(void* block, unsigned bytes) {
    auto* const router = static_cast<MemoryRouter*>(NFS_OBJ(bss_009BB428, .field_00));
    return router->table->release(router, block, bytes);
}
void StorageMemory::ReleaseInterface() {
    void* const object = NFS_OBJ(bss_009BB424);
    if (object != nullptr) static_cast<StorageInterface*>(object)->Delete(1);
    NFS_OBJ(bss_009BB424) = nullptr;
}
unsigned SaveNameRecord::Clear() {
    FillWords(name, 0, sizeof(name) / sizeof(unsigned));
    for (unsigned& word : metadata) Cell(word) = 0;
    return 0;
}
unsigned SaveFileEntry::Clear() {
    FillWords(name, 0, sizeof(name) / sizeof(unsigned));
    Cell(unk_40) = 0;
    Cell(unk_44) = 0;
    Cell(unk_48) = 0;
    for (unsigned& word : metadata) Cell(word) = 0;
    Cell(selected) = 0;
    return 0;
}
void SaveFileEntry::Initialize(const char* source, unsigned first, unsigned second,
                               unsigned third, const unsigned* extra) {
    unsigned words[]{reinterpret_cast<unsigned>(source), first, second, third,
                     reinterpret_cast<unsigned>(extra)};
    StorageConsumerFrame registers{};
    registers.ecx = reinterpret_cast<unsigned>(this);
    InitializeBorrowed(words, &registers);
}
void SaveFileEntry::InitializeBorrowed(
        volatile unsigned* words, StorageConsumerFrame* registers) {
    Clear();
    const char* const source = reinterpret_cast<const char*>(words[0]);
    registers->eax = 0;
    registers->ecx = reinterpret_cast<unsigned>(metadata);
    CopyNameRegisters(registers, name, source, sizeof(name));
    const unsigned first = words[1];
    const auto* const extra = reinterpret_cast<const unsigned*>(words[4]);
    Cell(unk_40) = first;
    Cell(unk_44) = words[2];
    const unsigned third = words[3];
    Cell(unk_48) = third;
    if (extra != nullptr) {
        // Four forward DWORD transfers, including overlapping metadata.
        for (unsigned index = 0; index != 4; ++index) {
            Cell(metadata[index]) = Cell(extra[index]);
        }
    }
    Cell(selected) = 0;
    registers->eax = third;
}
void SaveStorageBackend::SetName(const char* source) {
    unsigned words[]{reinterpret_cast<unsigned>(source)};
    StorageConsumerFrame registers{};
    SetNameBorrowed(words, &registers);
}
void SaveStorageBackend::SetNameBorrowed(
        volatile unsigned* words, StorageConsumerFrame* registers) {
    // Native captures the source before clearing the possibly aliased name.
    const char* const source = reinterpret_cast<const char*>(words[0]);
    FillWords(fileName, 0, sizeof(fileName) / sizeof(unsigned));
    registers->eax = 0;
    registers->ecx = 0;
    registers->edx = reinterpret_cast<unsigned>(fileName);
    CopyNameRegisters(registers, fileName, source, 0x1f);
    Cell(code) = -1;
    Cell(writeEnabled) = 0;
    Cell(outcome) = 4;
    Cell(operation) = 4;
    Cell(step) = 9;
    registers->eax = 4;
}
void* StorageNamedCommand::PrepareBorrowed(volatile unsigned* words) {
    // The text pointer is captured before clearing; the key is read after.
    const char* const source = reinterpret_cast<const char*>(words[1]);
    FillWords(this, 0, sizeof(*this) / sizeof(unsigned));
    const int requestedKey = static_cast<int>(words[0]);
    Cell(operation) = 0x1b;
    Cell(key) = requestedKey;
    return text::LocalizedTextFormatter::FormatWithText(requestedKey,
        reinterpret_cast<const char*>(NFS_AT(rdata_008C24F8, 0x10)), source);
}
void StorageNamedCommand::Initialize(int requestedKey, const char* source, int split) {
    unsigned words[]{static_cast<unsigned>(requestedKey), reinterpret_cast<unsigned>(source),
                     static_cast<unsigned>(split)};
    void* const formatted = PrepareBorrowed(words);
    const int splitValue = static_cast<int>(Cell(words[2]));
    Cell(text) = formatted;
    SplitPairs(splitValue);
}
void StorageNamedCommand::PrepareKeyBorrowed(
        volatile unsigned* words, StorageConsumerFrame* registers) {
    FillWords(this, 0, sizeof(*this) / sizeof(unsigned));
    const int requestedKey = static_cast<int>(words[0]);
    Cell(operation) = 0x1b;
    Cell(key) = requestedKey;
    registers->eax = static_cast<unsigned>(requestedKey);
    registers->ecx = 0;
    FormatKeyRegisters(registers);
}
void StorageNamedCommand::Initialize(int requestedKey, int split) {
    unsigned words[]{static_cast<unsigned>(requestedKey), static_cast<unsigned>(split)};
    StorageConsumerFrame registers{};
    PrepareKeyBorrowed(words, &registers);
    const int splitValue = static_cast<int>(Cell(words[1]));
    Cell(text) = reinterpret_cast<void*>(registers.eax);
    SplitPairs(splitValue);
}
StorageCommandPair& StorageNamedCommand::PairAt(unsigned index) {
    // The native walk is unbounded and uses wrapping 32-bit addresses.
    const unsigned address = reinterpret_cast<unsigned>(this) +
        offsetof(StorageNamedCommand, unknown1c) + index * sizeof(StorageCommandPair);
    return *reinterpret_cast<StorageCommandPair*>(address);
}
void StorageNamedCommand::SplitPairs(int split) {
    StorageConsumerFrame registers{};
    SplitPairsBorrowed(split, &registers);
}
void StorageNamedCommand::SplitPairsBorrowed(
        volatile int& split, StorageConsumerFrame* registers) {
    Cell(pairCount) = 0;
    if (split == 0) return;
    int shifted;
    do {
        const unsigned index = Cell(pairCount);
        const int low = split & 0xff;
        Cell(pairCount) = index + 1u;
        Cell(PairAt(index).key) = low;
        registers->eax = static_cast<unsigned>(low);
        registers->ecx = index + 1u;
        FormatKeyRegisters(registers);
        // This is the incoming cell, read again after the formatter callback.
        shifted = split >> 8;
        split = shifted;
        Cell(PairAt(index).text) = reinterpret_cast<void*>(registers->eax);
        // Native uses the shift's flags even when the text store aliases split.
    } while (shifted != 0);
}
struct StorageConsumerEntries {
    template<class T> static T& Self(StorageConsumerFrame* f) {
        return *reinterpret_cast<T*>(f->ecx);
    }
    static void Busy(StorageConsumerFrame* f) {
        // 7f3b57 writes AL only, preserving the high three EAX bytes.
        const auto& self = Self<SaveStorageBackend>(f);
        f->eax = (f->eax & ~0xffu) | Cell(self.busy);
    }
    static void Idle(StorageConsumerFrame* f) {
        f->eax = (f->eax & ~0xffu) | Self<SaveStorageBackend>(f).IsIdle();
    }
    static void ClearOpaque(StorageConsumerFrame* f) {
        Self<StorageOpaqueRecord>(f).Clear();
        f->edx = f->ecx;
        f->ecx = 0;
        f->eax = 0;
    }
    static void ClearTriple(StorageConsumerFrame* f) {
        Self<StorageThreeWordState>(f).Clear(); f->eax = 0;
    }
    static void ClearHeader(StorageConsumerFrame* f) {
        Self<SaveFileHeader>(f).Clear(); f->eax = 0;
    }
    static void SetTable(StorageConsumerFrame* f) { Self<StorageInterfacePrefix>(f).SetTable(); }
    static void ResetPair(StorageConsumerFrame* f) { Self<StorageStatusPair>(f).Reset(); }
    static void ClearName(StorageConsumerFrame* f) {
        f->eax = Self<SaveNameRecord>(f).Clear();
        f->edx = f->ecx; f->ecx += 0x40;
    }
    static void ClearEntry(StorageConsumerFrame* f) {
        f->eax = Self<SaveFileEntry>(f).Clear(); f->ecx += 0x4c;
    }
    static void ResetListing(StorageConsumerFrame* f) {
        Self<StorageListing>(f).Reset(); f->eax = 0; f->ecx += 8;
    }
    static void ConstructListing(StorageConsumerFrame* f) {
        f->eax = reinterpret_cast<unsigned>(Self<StorageListing>(f).Initialize()); f->ecx += 8;
    }
    static void Drop(StorageConsumerFrame* f) {
        // The native target is an empty ret 8, but its preceding load survives.
        f->ecx = Cell(*reinterpret_cast<unsigned*>(f->ecx));
    }
    __attribute__((used, noinline)) static void* PrepareNamed(
            StorageNamedCommand* self, volatile unsigned* words) {
        return self->PrepareBorrowed(words);
    }
    __attribute__((used, noinline)) static void PrepareKey(
            StorageNamedCommand* self, volatile unsigned* words,
            StorageConsumerFrame* registers) {
        self->PrepareKeyBorrowed(words, registers);
    }
    static void SplitPairs(StorageConsumerFrame* f) {
        Self<StorageNamedCommand>(f).SplitPairsBorrowed(
            *reinterpret_cast<volatile int*>(&f->words[0]), f);
    }
    static void FillEntry(StorageConsumerFrame* f) {
        Self<SaveFileEntry>(f).InitializeBorrowed(f->words, f);
    }
    static void SetName(StorageConsumerFrame* f) {
        Self<SaveStorageBackend>(f).SetNameBorrowed(f->words, f);
    }
};
}  // namespace nfs::save

#define CONSUMER_ENTRY(helper, cleanup) \
    asm volatile("pushl %%edx\n\tpushl %%ecx\n\tpushl %%eax\n\t" \
        "pushl %%esp\n\tcall %c0\n\tleal 4(%%esp), %%esp\n\t" \
        "popl %%eax\n\tpopl %%ecx\n\tpopl %%edx\n\t" cleanup \
        : : "i"(&::nfs::save::StorageConsumerEntries::helper) : "memory")
namespace nfs::net {
__attribute__((naked)) unsigned char NFS_THISCALL Flag84_7f3b57(void*) { CONSUMER_ENTRY(Busy, "ret"); }
__attribute__((naked)) unsigned NFS_THISCALL Idle_7f62a7(void*) { CONSUMER_ENTRY(Idle, "ret"); }
__attribute__((naked)) void NFS_THISCALL Clear_7f3d8b(void*) { CONSUMER_ENTRY(ClearOpaque, "ret"); }
__attribute__((naked)) void NFS_THISCALL Clear3_7f3de5(void*) { CONSUMER_ENTRY(ClearTriple, "ret"); }
__attribute__((naked)) void NFS_THISCALL Clear7_7f40e8(void*) { CONSUMER_ENTRY(ClearHeader, "ret"); }
__attribute__((naked)) void NFS_THISCALL SetTable_7f416c(void*) { CONSUMER_ENTRY(SetTable, "ret"); }
__attribute__((naked)) void NFS_THISCALL Reset_7f6283(void*) { CONSUMER_ENTRY(ResetPair, "ret"); }
__attribute__((naked)) unsigned NFS_THISCALL Clear_7f608c(void*) { CONSUMER_ENTRY(ClearName, "ret"); }
__attribute__((naked)) unsigned NFS_THISCALL Clear_7f6021(void*) { CONSUMER_ENTRY(ClearEntry, "ret"); }
__attribute__((naked)) void NFS_THISCALL ResetRecord_7f4137(void*) { CONSUMER_ENTRY(ResetListing, "ret"); }
__attribute__((naked)) void* NFS_THISCALL Construct_7f5a15(void*) { CONSUMER_ENTRY(ConstructListing, "ret"); }
__attribute__((naked)) void NFS_THISCALL Drop_7f3ce6(void*, unsigned, unsigned) { CONSUMER_ENTRY(Drop, "ret $8"); }
__attribute__((naked)) void NFS_THISCALL SplitBytes_7f41b3(void*, int) { CONSUMER_ENTRY(SplitPairs, "ret $4"); }
__attribute__((naked)) void NFS_THISCALL SetEntry_7f6046(void*, const char*, unsigned,
        unsigned, unsigned, const unsigned*) { CONSUMER_ENTRY(FillEntry, "ret $20"); }
__attribute__((naked)) void NFS_THISCALL SetName_7f4414(void*, const char*, unsigned,
        unsigned) { CONSUMER_ENTRY(SetName, "ret $12"); }
__attribute__((naked)) void NFS_THISCALL Init_7f5a37(void*, int, int) {
    asm volatile("pushl %%esi\n\tmovl %%ecx, %%esi\n\t"
        "pushl %%edx\n\tpushl %%ecx\n\tpushl %%eax\n\tmovl %%esp, %%eax\n\t"
        "leal 20(%%esp), %%edx\n\tpushl %%eax\n\tpushl %%edx\n\tpushl %%esi\n\t"
        "call %c0\n\tleal 12(%%esp), %%esp\n\tpopl %%eax\n\tpopl %%ecx\n\tpopl %%edx\n\t"
        "pushl 12(%%esp)\n\tmovl %%esi, %%ecx\n\tmovl %%eax, 20(%%esi)\n\t"
        "call %c1\n\tpopl %%esi\n\tret $8"
        : : "i"(&save::StorageConsumerEntries::PrepareKey), "i"(&SplitBytes_7f41b3) : "memory");
}
__attribute__((naked)) void NFS_THISCALL Fill_7f5a71(void*, int, const char*, int) {
    // Only bridge the borrowed caller frame and the native splitter ABI.
    asm volatile("pushl %%esi\n\tmovl %%ecx, %%esi\n\tleal 8(%%esp), %%eax\n\t"
        "pushl %%eax\n\tpushl %%esi\n\tcall %c0\n\taddl $8, %%esp\n\t"
        "pushl 16(%%esp)\n\tmovl %%esi, %%ecx\n\tmovl %%eax, 20(%%esi)\n\t"
        "call %c1\n\tpopl %%esi\n\tret $12"
        : : "i"(&save::StorageConsumerEntries::PrepareNamed), "i"(&SplitBytes_7f41b3) : "memory");
}
unsigned Free_7f407e(void* block) { return save::StorageMemory::Release(block); }
__attribute__((naked)) unsigned Free_7f6013(void*) {
    asm volatile("pushl 4(%%esp)\n\tcall %c0\n\tpopl %%ecx\n\tret"
        : : "i"(&Free_7f407e) : "memory");
}
int Free_7f3b3b(void* block, unsigned size) { return save::StorageMemory::Release(block, size); }
void* Alloc_7f5ffc(unsigned size) { return save::StorageMemory::Allocate(size); }
void Release_7f3f44() { save::StorageMemory::ReleaseInterface(); }
}  // namespace nfs::net
#undef CONSUMER_ENTRY

NFS_BIND_CODE(0x007f3b57, nfs::net::Flag84_7f3b57);
NFS_DIAGNOSTIC_CODE(0x007f3b57, nfs::net::Flag84_7f3b57);
NFS_BIND_CODE(0x007f3d8b, nfs::net::Clear_7f3d8b);
NFS_DIAGNOSTIC_CODE(0x007f3d8b, nfs::net::Clear_7f3d8b);
NFS_BIND_CODE(0x007f3de5, nfs::net::Clear3_7f3de5);
NFS_DIAGNOSTIC_CODE(0x007f3de5, nfs::net::Clear3_7f3de5);
NFS_BIND_CODE(0x007f40e8, nfs::net::Clear7_7f40e8);
NFS_DIAGNOSTIC_CODE(0x007f40e8, nfs::net::Clear7_7f40e8);
NFS_BIND_CODE(0x007f416c, nfs::net::SetTable_7f416c);
NFS_DIAGNOSTIC_CODE(0x007f416c, nfs::net::SetTable_7f416c);
NFS_BIND_CODE(0x007f6283, nfs::net::Reset_7f6283);
NFS_DIAGNOSTIC_CODE(0x007f6283, nfs::net::Reset_7f6283);
NFS_BIND_CODE(0x007f62a7, nfs::net::Idle_7f62a7);
NFS_DIAGNOSTIC_CODE(0x007f62a7, nfs::net::Idle_7f62a7);
NFS_BIND_CODE(0x007f5a15, nfs::net::Construct_7f5a15);
NFS_DIAGNOSTIC_CODE(0x007f5a15, nfs::net::Construct_7f5a15);
NFS_BIND_CODE(0x007f5a71, nfs::net::Fill_7f5a71);
NFS_DIAGNOSTIC_CODE(0x007f5a71, nfs::net::Fill_7f5a71);
NFS_BIND_CODE(0x007f407e, nfs::net::Free_7f407e);
NFS_DIAGNOSTIC_CODE(0x007f407e, nfs::net::Free_7f407e);
NFS_BIND_CODE(0x007f4137, nfs::net::ResetRecord_7f4137);
NFS_DIAGNOSTIC_CODE(0x007f4137, nfs::net::ResetRecord_7f4137);
NFS_BIND_CODE(0x007f5ffc, nfs::net::Alloc_7f5ffc);
NFS_DIAGNOSTIC_CODE(0x007f5ffc, nfs::net::Alloc_7f5ffc);
NFS_BIND_CODE(0x007f6021, nfs::net::Clear_7f6021);
NFS_DIAGNOSTIC_CODE(0x007f6021, nfs::net::Clear_7f6021);
NFS_BIND_CODE(0x007f608c, nfs::net::Clear_7f608c);
NFS_DIAGNOSTIC_CODE(0x007f608c, nfs::net::Clear_7f608c);
NFS_BIND_CODE(0x007f6013, nfs::net::Free_7f6013);
NFS_DIAGNOSTIC_CODE(0x007f6013, nfs::net::Free_7f6013);
NFS_BIND_CODE(0x007f3b3b, nfs::net::Free_7f3b3b);
NFS_DIAGNOSTIC_CODE(0x007f3b3b, nfs::net::Free_7f3b3b);
NFS_BIND_CODE(0x007f3ce6, nfs::net::Drop_7f3ce6);
NFS_DIAGNOSTIC_CODE(0x007f3ce6, nfs::net::Drop_7f3ce6);
NFS_BIND_CODE(0x007f3f44, nfs::net::Release_7f3f44);
NFS_DIAGNOSTIC_CODE(0x007f3f44, nfs::net::Release_7f3f44);

// The shared router leaves are twins of the allocation/free service already
// owned here. Keep the external names used by existing native consumers.
namespace nfs::net {
int Send_7f4004(unsigned first, unsigned bytes, unsigned third) {
    return save::StorageMemory::Request(first, bytes, third);
}
int Send_7f4041(unsigned first, unsigned bytes, unsigned third) {
    return save::StorageMemory::Request(first, bytes, third);
}
}
namespace nfs::sweep11 {
int ForwardSlot1_f4093(unsigned block, unsigned bytes) {
    return save::StorageMemory::Release(reinterpret_cast<void*>(block), bytes);
}
}
NFS_BIND_CODE(0x007f4004, nfs::net::Send_7f4004);
NFS_DIAGNOSTIC_CODE(0x007f4004, nfs::net::Send_7f4004);
NFS_BIND_CODE(0x007f4041, nfs::net::Send_7f4041);
NFS_DIAGNOSTIC_CODE(0x007f4041, nfs::net::Send_7f4041);
NFS_BIND_CODE(0x007f4093, nfs::sweep11::ForwardSlot1_f4093);
NFS_DIAGNOSTIC_CODE(0x007f4093, nfs::sweep11::ForwardSlot1_f4093);
NFS_BIND_CODE(0x007f3fee, nfs::sweep11::ForwardSlot1_f4093);
NFS_DIAGNOSTIC_CODE(0x007f3fee, nfs::sweep11::ForwardSlot1_f4093);

NFS_BIND_CODE(0x007f5a37, nfs::net::Init_7f5a37);
NFS_DIAGNOSTIC_CODE(0x007f5a37, nfs::net::Init_7f5a37);
NFS_BIND_CODE(0x007f41b3, nfs::net::SplitBytes_7f41b3);
NFS_DIAGNOSTIC_CODE(0x007f41b3, nfs::net::SplitBytes_7f41b3);
NFS_BIND_CODE(0x007f6046, nfs::net::SetEntry_7f6046);
NFS_DIAGNOSTIC_CODE(0x007f6046, nfs::net::SetEntry_7f6046);
NFS_BIND_CODE(0x007f4414, nfs::net::SetName_7f4414);
NFS_DIAGNOSTIC_CODE(0x007f4414, nfs::net::SetName_7f4414);
