#include "game/save/storage_defaults.h"
#include "game/save/storage_interface.h"
#include "game/save/storage_consumers.h"
#include "game/save/requests.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net {
void NFS_THISCALL Nothing_7f4cb2(void*, unsigned);
void NFS_THISCALL Reset_7f4e25(void*);
}
namespace nfs::frontend {
void NFS_THISCALL Release_7f3e62(void*);
void* NFS_THISCALL Delete_7f3f82(void*, unsigned);
void* NFS_THISCALL Delete_7f3f5d(void*, unsigned);
int NFS_THISCALL SetMode_7f5ae8(void*, int);
}
namespace nfs::sweep11 {
int ForwardSlot1_f4093(unsigned, unsigned);
}

namespace nfs::save {
namespace {
template<class T> volatile T& Cell(T& value) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(&value);
}
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
}
StorageInterface* StorageInterface::Initialize(
        const void* descriptor, void* owner, const void* settings) {
    unsigned words[]{reinterpret_cast<unsigned>(descriptor), reinterpret_cast<unsigned>(owner),
                     reinterpret_cast<unsigned>(settings)};
    return InitializeBorrowed(words);
}
StorageInterface* StorageInterface::InitializeBorrowed(volatile unsigned* words) {
    void* const storage = StorageMemory::Allocate(sizeof(SaveStorageBackend));
    SaveStorageBackend* inner = nullptr;
    if (storage != nullptr) {
        // Allocation callbacks precede all three reads of the caller cells.
        const void* const settings = reinterpret_cast<const void*>(words[2]);
        void* const owner = reinterpret_cast<void*>(words[1]);
        const void* const descriptor = reinterpret_cast<const void*>(words[0]);
        inner = SaveStorageBackend::Construct(storage, descriptor, owner, settings);
    }
    Cell(backend) = inner;
    return this;
}
SaveStorageBackend* StorageInterface::Backend() const { return Cell(backend); }
unsigned StorageInterface::UpdateFlags(unsigned which, unsigned bits) {
    return Backend()->UpdateFlags(which, bits);
}
void StorageInterface::ReleaseBackend() {
    SaveStorageBackend* const owned = Backend();
    if (owned != nullptr) owned->Delete(1);
}
StorageInterface* StorageInterface::Delete(unsigned flags) {
    return static_cast<StorageInterface*>(frontend::Delete_7f3f82(this, flags));
}
SaveStorageBackend* SaveStorageBackend::Delete(unsigned flags) {
    return static_cast<SaveStorageBackend*>(frontend::Delete_7f3f5d(this, flags));
}
void* StorageInterface::Device() const { return Cell(Backend()->device); }

struct __attribute__((may_alias)) StorageInterfaceFrame {
    unsigned eax, ecx, edx;
};
static_assert(sizeof(StorageInterfaceFrame) == 12);
static_assert(offsetof(StorageInterfaceFrame, ecx) == 4);
static_assert(offsetof(StorageInterfaceFrame, edx) == 8);

namespace {
struct __attribute__((may_alias)) FindFilterPrefix {
    int unk_00, unk_04[2], unk_0c;
};
static_assert(offsetof(FindFilterPrefix, unk_0c) == 12);

struct StorageModeTarget;
struct StorageModeTable {
    unsigned unknown00[21];
    using Notify = int NFS_THISCALL(StorageModeTarget*, int, int);
    Notify* notify;
};
struct StorageModeTarget {
    StorageModeTable* table;
};
static_assert(offsetof(StorageModeTable, notify) == 0x54);
}  // namespace

void SaveStorageBackend::PostLoad(unsigned name, unsigned second, unsigned third,
                                  unsigned value, unsigned extra) {
    Cell(requests)->PostLoad(name, second, third, value, extra);
}
void SaveStorageBackend::PostFind(unsigned name, unsigned extra) {
    Cell(requests)->PostFind(name, extra);
}
void SaveStorageBackend::PostSave(unsigned first, unsigned second, unsigned third,
                                  unsigned fourth, unsigned fifth) {
    Cell(requests)->PostSave(first, second, third, fourth, fifth);
}
void SaveStorageBackend::DeleteName(const char* name, int title) {
    // The named request copies the pointer into its own record during admission.
    // Only the multi-name delete route publishes a list for later steps.
    Cell(requests)->PostDelete(1, &name, title);
}
void SaveStorageBackend::PrepareMode(int mode, StorageInterfaceFrame* registers) {
    Cell(deviceAnswer) = mode;
    unsigned code = 0;
    if (static_cast<unsigned>(mode) - 1u < 4u)
        code = static_cast<unsigned>(mode) + 9u;
    auto* const target = static_cast<StorageModeTarget*>(Cell(device));
    StorageModeTable* const table = Cell(target->table);
    registers->eax = reinterpret_cast<unsigned>(table);
    registers->ecx = reinterpret_cast<unsigned>(target);
    registers->edx = code;
}
int SaveStorageBackend::SetMode(int mode) {
    return frontend::SetMode_7f5ae8(this, mode);
}
void StorageInterface::LoadNames(unsigned header, unsigned count,
                                  const unsigned* names, unsigned value) {
    Cell(Backend()->requests)->BeginLoadNames(header, count, names, value);
}
void StorageInterface::DeleteName(const char* name, int title) {
    Backend()->DeleteName(name, title);
}
const void* StorageInterface::SelectFindFilter(const void* filter) {
    if (filter == nullptr) return nullptr;
    const auto& prefix = *static_cast<const FindFilterPrefix*>(filter);
    return Cell(prefix.unk_0c) == 1 || Cell(prefix.unk_00) == 1 ? filter : nullptr;
}
void StorageInterface::FindEntries(const void* pattern, const void* filter) {
    const void* const selected = SelectFindFilter(filter);
    Backend()->PostFind(reinterpret_cast<unsigned>(pattern),
                        reinterpret_cast<unsigned>(selected));
}
int StorageInterface::SetMode(int mode) { return Backend()->SetMode(mode); }
void StorageInterface::BeginStatus(unsigned value) {
    Cell(Backend()->requests)->BeginStatus(value);
}
void StorageInterface::PostAutosave(unsigned first, unsigned second, unsigned third,
                                    unsigned fourth, unsigned fifth) {
    Cell(Backend()->requests)->PostAutosave(first, second, third, fourth, fifth);
}
void StorageInterface::SetMonitor(unsigned flag) {
    Backend()->SetMonitor(flag);
}
unsigned StorageInterface::Step(unsigned argument) { return Backend()->Step(argument); }

struct StorageInterfaceEntries {
    __attribute__((used, noinline)) static SaveStorageBackend* Backend(StorageInterface* self) {
        return self->Backend();
    }
    __attribute__((used, noinline)) static StorageInterface* Construct(
            StorageInterface* self, volatile unsigned* words) {
        return self->InitializeBorrowed(words);
    }
    static void Device(StorageInterfaceFrame* frame) {
        frame->eax = reinterpret_cast<unsigned>(reinterpret_cast<StorageInterface*>(frame->ecx)->Device());
    }
    static void DefaultWord(StorageInterfaceFrame* frame) {
        frame->eax = reinterpret_cast<unsigned>(Cell(DefaultSaveSearchPatternSlot()));
    }
    static void PrepareNotice(StorageInterfaceFrame* frame) {
        auto& backend = *reinterpret_cast<SaveStorageBackend*>(frame->ecx);
        auto* const target = static_cast<StorageNotificationTarget*>(Cell(backend.device));
        StorageNotificationTable* const table = Cell(target->table);
        frame->ecx = reinterpret_cast<unsigned>(target);
        frame->edx = reinterpret_cast<unsigned>(table);
        frame->eax = reinterpret_cast<unsigned>(&backend.unk_68);
    }
    static void PrepareInnerNotice(StorageInterfaceFrame* frame) {
        auto* const self = reinterpret_cast<StorageInterface*>(frame->ecx);
        frame->ecx = reinterpret_cast<unsigned>(self->Backend());
        PrepareNotice(frame);
    }
    __attribute__((used, noinline)) static void Mode(
            SaveStorageBackend* self, int mode, StorageInterfaceFrame* frame) {
        self->PrepareMode(mode, frame);
    }
};
}  // namespace nfs::save

// These entries must retain the incoming physical argument cells. Resolving
// the typed owner changes ECX only; the tail target sees the original frame.
#define STORAGE_RESOLVE(helper) \
    "pushl %%eax\n\tpushl %%edx\n\tpushl %%ecx\n\tcall %c0\n\t" \
    "leal 4(%%esp), %%esp\n\tmovl %%eax, %%ecx\n\tpopl %%edx\n\tpopl %%eax\n\t"
#define STORAGE_FORWARD(helper, target) \
    asm volatile(STORAGE_RESOLVE(helper) "jmp %c1" \
        : : "i"(&::nfs::save::StorageInterfaceEntries::helper), "i"(&target) : "memory")
#define STORAGE_FRAME(helper, suffix) \
    asm volatile("pushl %%edx\n\tpushl %%ecx\n\tpushl %%eax\n\tpushl %%esp\n\t" \
        "call %c0\n\tleal 4(%%esp), %%esp\n\tpopl %%eax\n\tpopl %%ecx\n\tpopl %%edx\n\t" suffix \
        : : "i"(&::nfs::save::StorageInterfaceEntries::helper), \
            "i"(offsetof(::nfs::save::StorageNotificationTable, notify)) : "memory")
namespace nfs::net {
__attribute__((naked)) unsigned NFS_THISCALL InterfaceNotification(void*) {
    STORAGE_FRAME(PrepareInnerNotice, "pushl %%eax\n\tcall *%c1(%%edx)\n\tret");
}
__attribute__((naked)) unsigned NFS_THISCALL StorageNotification(void*) {
    STORAGE_FRAME(PrepareNotice, "pushl %%eax\n\tcall *%c1(%%edx)\n\tret");
}
__attribute__((naked)) unsigned NFS_THISCALL StorageNotificationArgument(void*, unsigned) {
    STORAGE_FRAME(PrepareNotice, "pushl %%eax\n\tcall *%c1(%%edx)\n\tret $4");
}
__attribute__((naked)) unsigned NFS_THISCALL InterfaceNotificationArgument(void*, unsigned) {
    STORAGE_FORWARD(Backend, StorageNotificationArgument);
}
__attribute__((naked)) unsigned NFS_THISCALL InterfaceDevice(void*) {
    STORAGE_FRAME(Device, "ret");
}
__attribute__((naked)) unsigned StorageDefaultWord() {
    STORAGE_FRAME(DefaultWord, "ret");
}
__attribute__((naked)) save::StorageInterface* NFS_THISCALL Construct_7f3b64(void*, const void*, void*, const void*) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\tpushl %%ecx\n\t"
        "call %c0\n\tleal 8(%%esp), %%esp\n\tret $12"
        : : "i"(&save::StorageInterfaceEntries::Construct) : "memory");
}
void* Alloc_7f3b06(unsigned bytes) { return save::StorageMemory::Allocate(bytes); }
int Send_7f3fb1(unsigned first, unsigned bytes, unsigned third) {
    return save::StorageMemory::Request(first, bytes, third);
}
int Free_7f3b3b(void*, unsigned);
}  // namespace nfs::net

namespace nfs::frontend {
// Release preserves the null-path incoming EAX/EDX and delegates all three
// native output registers to the deleting backend when it exists.
__attribute__((naked)) void NFS_THISCALL Release_7f3e62(void*) {
    asm volatile(STORAGE_RESOLVE(Backend)
        "testl %%ecx,%%ecx\n\tje 1f\n\tpushl $1\n\tcall %c1\n\t1:\n\tret"
        :: "i"(&save::StorageInterfaceEntries::Backend),
           "i"(&Delete_7f3f5d) : "memory");
}
// The flag is read from its actual incoming cell only after destruction.
// POP ECX twice is observable on the freeing path; EDX comes from the free.
__attribute__((naked)) void* NFS_THISCALL Delete_7f3f82(void*, unsigned) {
    asm volatile("pushl %%ebp\n\tmovl %%esp,%%ebp\n\tpushl %%esi\n\t"
        "movl %%ecx,%%esi\n\tcall %c0\n\ttestb $1,8(%%ebp)\n\tje 1f\n\t"
        "pushl $%c2\n\tpushl %%esi\n\tcall %c1\n\tpopl %%ecx\n\tpopl %%ecx\n\t"
        "1:\n\tmovl %%esi,%%eax\n\tpopl %%esi\n\tpopl %%ebp\n\tret $4"
        :: "i"(&Release_7f3e62), "i"(&sweep11::ForwardSlot1_f4093),
           "i"(sizeof(save::StorageInterface)) : "memory");
}
__attribute__((naked)) void* NFS_THISCALL Delete_7f3f5d(void*, unsigned) {
    asm volatile("pushl %%ebp\n\tmovl %%esp,%%ebp\n\tpushl %%esi\n\t"
        "movl %%ecx,%%esi\n\tcall %c0\n\ttestb $1,8(%%ebp)\n\tje 1f\n\t"
        "pushl $%c2\n\tpushl %%esi\n\tcall %c1\n\tpopl %%ecx\n\tpopl %%ecx\n\t"
        "1:\n\tmovl %%esi,%%eax\n\tpopl %%esi\n\tpopl %%ebp\n\tret $4"
        :: "i"(&net::Reset_7f4e25), "i"(&sweep11::ForwardSlot1_f4093),
           "i"(sizeof(save::SaveStorageBackend)) : "memory");
}
// Keep the existing physical mode callback and its return registers.
__attribute__((naked)) int NFS_THISCALL Forward_7f3c69(void*, unsigned) {
    STORAGE_FORWARD(Backend, SetMode_7f5ae8);
}
__attribute__((naked)) int NFS_THISCALL Forward_7f3c7f(void*, unsigned) {
    STORAGE_FORWARD(Backend, ::nfs::net::Nothing_7f4cb2);
}
__attribute__((naked)) int NFS_THISCALL SetMode_7f5ae8(void*, int) {
    // C++ prepares the state, target and register inputs. Invoke the native
    // callback after removing the record so its outputs reach the caller intact.
    asm volatile("pushl %%ebp\n\tmovl %%esp,%%ebp\n\t"
        "pushl %%edx\n\tpushl %%ecx\n\tpushl %%eax\n\tmovl %%esp,%%eax\n\t"
        "pushl %%eax\n\tpushl 8(%%ebp)\n\tpushl %%ecx\n\tcall %c0\n\t"
        "leal 12(%%esp),%%esp\n\tpopl %%eax\n\tpopl %%ecx\n\tpopl %%edx\n\t"
        "pushl $0\n\tpushl %%edx\n\tcall *%c1(%%eax)\n\tpopl %%ebp\n\tret $4"
        :: "i"(&save::StorageInterfaceEntries::Mode),
           "i"(offsetof(save::StorageModeTable, notify)) : "memory");
}
}  // namespace nfs::frontend
#undef STORAGE_FRAME
#undef STORAGE_FORWARD
#undef STORAGE_RESOLVE

NFS_BIND_CODE(0x007f3e62, nfs::frontend::Release_7f3e62);
NFS_DIAGNOSTIC_CODE(0x007f3e62, nfs::frontend::Release_7f3e62);
NFS_BIND_CODE(0x007f3f82, nfs::frontend::Delete_7f3f82);
NFS_DIAGNOSTIC_CODE(0x007f3f82, nfs::frontend::Delete_7f3f82);
NFS_BIND_CODE(0x007f3f5d, nfs::frontend::Delete_7f3f5d);
NFS_DIAGNOSTIC_CODE(0x007f3f5d, nfs::frontend::Delete_7f3f5d);

NFS_BIND_CODE(0x007f3b64, nfs::net::Construct_7f3b64);
NFS_DIAGNOSTIC_CODE(0x007f3b64, nfs::net::Construct_7f3b64);
NFS_BIND_CODE(0x007f3b06, nfs::net::Alloc_7f3b06);
NFS_DIAGNOSTIC_CODE(0x007f3b06, nfs::net::Alloc_7f3b06);
NFS_BIND_CODE(0x007f3b25, nfs::net::Alloc_7f3b06);
NFS_DIAGNOSTIC_CODE(0x007f3b25, nfs::net::Alloc_7f3b06);
NFS_BIND_CODE(0x007f414d, nfs::net::Alloc_7f3b06);
NFS_DIAGNOSTIC_CODE(0x007f414d, nfs::net::Alloc_7f3b06);
NFS_BIND_CODE(0x007f3b1c, nfs::net::Free_7f3b3b);
NFS_DIAGNOSTIC_CODE(0x007f3b1c, nfs::net::Free_7f3b3b);
NFS_BIND_CODE(0x007f4163, nfs::net::Free_7f3b3b);
NFS_DIAGNOSTIC_CODE(0x007f4163, nfs::net::Free_7f3b3b);
NFS_BIND_CODE(0x007f3fb1, nfs::net::Send_7f3fb1);
NFS_DIAGNOSTIC_CODE(0x007f3fb1, nfs::net::Send_7f3fb1);
NFS_BIND_CODE(0x007f3b44, nfs::net::StorageNotification);
NFS_DIAGNOSTIC_CODE(0x007f3b44, nfs::net::StorageNotification);
NFS_BIND_CODE(0x007f3b5e, nfs::net::StorageDefaultWord);
NFS_DIAGNOSTIC_CODE(0x007f3b5e, nfs::net::StorageDefaultWord);
NFS_BIND_CODE(0x007f3cab, nfs::net::InterfaceNotification);
NFS_DIAGNOSTIC_CODE(0x007f3cab, nfs::net::InterfaceNotification);
NFS_BIND_CODE(0x007f3cba, nfs::net::InterfaceNotificationArgument);
NFS_DIAGNOSTIC_CODE(0x007f3cba, nfs::net::InterfaceNotificationArgument);
NFS_BIND_CODE(0x007f3cf1, nfs::net::InterfaceDevice);
NFS_DIAGNOSTIC_CODE(0x007f3cf1, nfs::net::InterfaceDevice);
NFS_BIND_CODE(0x007f4858, nfs::net::StorageNotificationArgument);
NFS_DIAGNOSTIC_CODE(0x007f4858, nfs::net::StorageNotificationArgument);

NFS_BIND_CODE(0x007f3c69, nfs::frontend::Forward_7f3c69);
NFS_DIAGNOSTIC_CODE(0x007f3c69, nfs::frontend::Forward_7f3c69);
NFS_BIND_CODE(0x007f3c7f, nfs::frontend::Forward_7f3c7f);
NFS_DIAGNOSTIC_CODE(0x007f3c7f, nfs::frontend::Forward_7f3c7f);
NFS_BIND_CODE(0x007f5ae8, nfs::frontend::SetMode_7f5ae8);
NFS_DIAGNOSTIC_CODE(0x007f5ae8, nfs::frontend::SetMode_7f5ae8);
