#include "game/file/descriptors/registry.h"
#include "game/file/descriptors/bank_table.h"
#include "platform/imports.h"
#include "game/memory/runtime_memory.h"
#include "game/thread/runtime_locks.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/runtime/original_data/objects.h"

#include <new>

namespace nfs::file {
namespace {

// The startup import writes this native packet; it is deliberately not zeroed.
struct StartupInformation {
    unsigned size;
    char* reserved;
    char* desktop;
    char* title;
    unsigned x;
    unsigned y;
    unsigned width;
    unsigned height;
    unsigned columns;
    unsigned rows;
    unsigned fill;
    unsigned flags;
    unsigned short show;
    unsigned short inheritedSize;
    unsigned char* inherited;
    void* input;
    void* output;
    void* error;
};
static_assert(sizeof(StartupInformation) == 0x44);
static_assert(offsetof(StartupInformation, inheritedSize) == 0x32);
static_assert(offsetof(StartupInformation, inherited) == 0x34);

template <class Function>
Function* Import(unsigned slot) {
    return *OpaqueAt<Function* volatile>(slot);
}

// Preserve the existing import seams without introducing another OS backend.
void ReadStartupInformation(StartupInformation& info) {
    Import<void NFS_STDCALL(void*)>(NFS_IMPORT_AT(GetStartupInfoA))(&info);
}
unsigned NativeFileType(int handle) {
    return Import<unsigned NFS_STDCALL(int)>(NFS_IMPORT_AT(GetFileType))(handle);
}
int StandardHandle(int selector) {
    return Import<int NFS_STDCALL(int)>(NFS_IMPORT_AT(GetStdHandle))(selector);
}
void PublishHandleCount(int count) {
    Import<unsigned NFS_STDCALL(int)>(NFS_IMPORT_AT(SetHandleCount))(count);
}

unsigned char* volatile& Bank(unsigned index) {
    return descriptor_detail::BankSlots()[index];
}
volatile unsigned& Capacity() {
    return *OpaqueAt<volatile unsigned>(NFS_AT(bss_009C5320));
}
volatile Descriptor& BankRecord(unsigned index) {
    return *reinterpret_cast<volatile Descriptor*>(
        Bank(index >> 5) + (index & 31u) * sizeof(Descriptor));
}

typedef int InheritedWord __attribute__((may_alias, aligned(1)));
int InheritedHandle(const unsigned char* bytes) {
    return *reinterpret_cast<const volatile InheritedWord*>(bytes);
}

}  // namespace

void DescriptorRegistry::InitializeBank(unsigned bank, unsigned char* cursor) {
    // Native tests the freshly published bank limit on every iteration.
    while (reinterpret_cast<unsigned>(cursor) <
           reinterpret_cast<unsigned>(Bank(bank)) + 0x480u) {
        auto* const record = ::new (cursor) Descriptor;
        auto& fields = static_cast<volatile Descriptor&>(*record);
        fields.flags = 0;
        fields.nativeHandle = -1;
        fields.lookAhead = 0xa;
        fields.lockInitialized = 0;
        cursor += sizeof(Descriptor);
    }
}

bool DescriptorRegistry::InitializeInitialBank() {
    auto* const records = static_cast<unsigned char*>(memory::runtime::Allocate(0x480));
    if (records == nullptr) {
        return false;
    }
    Bank(0) = records;
    Capacity() = 32;
    InitializeBank(0, records);
    return true;
}

int DescriptorRegistry::InitializeInheritedDescriptors(unsigned char* inheritedData) {
    int inherited = InheritedHandle(inheritedData);
    unsigned char* flags = inheritedData + 4;
    // Handle words follow the original count, before the count is capped.
    auto* handles = reinterpret_cast<unsigned char*>(
        reinterpret_cast<unsigned>(flags) + static_cast<unsigned>(inherited));
    if (inherited >= 0x800) {
        inherited = 0x800;
    }
    for (unsigned bank = 1; static_cast<int>(Capacity()) < inherited; ++bank) {
        auto* const records = static_cast<unsigned char*>(memory::runtime::Allocate(0x480));
        if (records == nullptr) {
            inherited = static_cast<int>(Capacity());
            break;
        }
        Bank(bank) = records;
        Capacity() = Capacity() + 32u;
        InitializeBank(bank, records);
    }

    for (int index = 0; index < inherited; ++index, ++flags, handles += 4) {
        if (InheritedHandle(handles) == -1) {
            continue;
        }
        if ((*static_cast<volatile unsigned char*>(flags) & 1u) == 0) {
            continue;
        }
        if ((*static_cast<volatile unsigned char*>(flags) & 8u) == 0 &&
            NativeFileType(InheritedHandle(handles)) == 0) {
            continue;
        }
        auto& record = BankRecord(static_cast<unsigned>(index));
        record.nativeHandle = InheritedHandle(handles);
        record.flags = *static_cast<volatile unsigned char*>(flags);
        if (thread::ThreadRuntimeLocks::InitializeSection(
                const_cast<unsigned char*>(record.criticalSection), 0xfa0) == 0) {
            return -1;
        }
        record.lockInitialized = record.lockInitialized + 1u;
    }
    return 0;
}

int DescriptorRegistry::InitializeStandardHandles() {
    for (unsigned index = 0; index < 3; ++index) {
        auto& record = BankRecord(index);
        if (record.nativeHandle != -1) {
            record.flags = static_cast<unsigned char>(record.flags | 0x80u);
            continue;
        }
        record.flags = 0x81;
        const int selector = index == 0 ? -10 : (index == 1 ? -11 : -12);
        const int handle = StandardHandle(selector);
        if (handle == -1) {
            record.flags = static_cast<unsigned char>(record.flags | 0x40u);
            continue;
        }
        const unsigned kind = NativeFileType(handle);
        if (kind == 0) {
            record.flags = static_cast<unsigned char>(record.flags | 0x40u);
            continue;
        }
        record.nativeHandle = handle;
        if ((kind & 0xffu) == 2) {
            record.flags = static_cast<unsigned char>(record.flags | 0x40u);
        } else if ((kind & 0xffu) == 3) {
            record.flags = static_cast<unsigned char>(record.flags | 8u);
        }
        if (thread::ThreadRuntimeLocks::InitializeSection(
                const_cast<unsigned char*>(record.criticalSection), 0xfa0) == 0) {
            return -1;
        }
        record.lockInitialized = record.lockInitialized + 1u;
    }
    return 0;
}

int DescriptorRegistry::Initialize() {
    if (!InitializeInitialBank()) {
        return -1;
    }
    StartupInformation info;
    ReadStartupInformation(info);
    if (info.inheritedSize != 0 && info.inherited != nullptr &&
        InitializeInheritedDescriptors(info.inherited) < 0) {
        return -1;
    }
    if (InitializeStandardHandles() < 0) {
        return -1;
    }
    PublishHandleCount(static_cast<int>(Capacity()));
    return 0;
}

}  // namespace nfs::file

NFS_BIND_CODE(0x007cca20, nfs::file::DescriptorRegistry::Initialize);
NFS_DIAGNOSTIC_CODE(0x007cca20, nfs::file::DescriptorRegistry::Initialize);
