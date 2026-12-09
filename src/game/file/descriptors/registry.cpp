#include "game/thread/runtime_locks.h"
#include "platform/imports.h"
#include "game/file/descriptors/registry.h"
#include "game/file/descriptors/bank_table.h"
#include "core/opaque.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/memory/runtime_memory.h"
#include "game/runtime/thread_errors.h"
#include "platform/files.h"
#include "platform/runtime_cleanup.h"
#include "platform/threads.h"
#include "game/runtime/original_data/objects.h"

#include <new>


namespace nfs::file {

constinit unsigned char* descriptor_detail::banks[descriptor_detail::kBankCount]{};

namespace {
unsigned char*& Bank(int index) {
    return descriptor_detail::BankSlots()[index];
}
void BadHandle() {
    runtime::ThreadErrors::Number() = 9;
    runtime::ThreadErrors::SystemCode() = 0;
}
struct SectionInitialization {
    Descriptor* record;
    bool success = true;
};
void InitializeSection(void* payload) {
    auto& operation = *static_cast<SectionInitialization*>(payload);
    if (operation.record->lockInitialized == 0) {
        operation.success = ::nfs::thread::ThreadRuntimeLocks::InitializeSection(
            operation.record->criticalSection, 0xfa0) != 0;
        if (operation.success) ++operation.record->lockInitialized;
    }
}
void UnlockInitialization(void*) { ::nfs::thread::ThreadRuntimeLocks::Unlock(0xa); }
bool EnsureSection(Descriptor& record) {
    SectionInitialization operation{&record};
    ::nfs::thread::ThreadRuntimeLocks::Lock(0xa);
    // Original scope 8bf0b0 level 1 / 8bf0d8: arm after lock A returns.
    platform::RunWithRuntimeCleanup(InitializeSection, UnlockInitialization, &operation);
    return operation.success;
}
struct Allocation { int result = -1; };
void AllocateUnderTableLock(void* payload) {
    auto& operation = *static_cast<Allocation*>(payload);
    for (int bank = 0; bank < descriptor_detail::kBankCount; ++bank) {
        if (Bank(bank) == nullptr) {
            auto* cursor = static_cast<unsigned char*>(memory::runtime::Allocate(0x480));
            if (cursor != nullptr) {
                Bank(bank) = cursor;
                *OpaqueAt<unsigned>(NFS_AT(bss_009C5320)) += 0x20u;
                for (; reinterpret_cast<unsigned>(cursor) <
                       reinterpret_cast<unsigned>(Bank(bank)) + 0x480u; cursor += 0x24) {
                    auto* record = ::new (cursor) Descriptor;
                    record->flags = 0;
                    record->nativeHandle = -1;
                    record->lookAhead = 0xa;
                    record->lockInitialized = 0;
                }
                operation.result = bank << 5;
                if (DescriptorRegistry::Lock(operation.result) == 0) operation.result = -1;
            }
            break;
        }
        for (auto* cursor = Bank(bank); reinterpret_cast<unsigned>(cursor) <
             reinterpret_cast<unsigned>(Bank(bank)) + 0x480u; cursor += 0x24) {
            auto& record = *reinterpret_cast<Descriptor*>(cursor);
            if ((record.flags & 1) != 0) continue;
            if (record.lockInitialized == 0 && !EnsureSection(record)) return;
            platform::EnterCriticalSection(record.criticalSection);
            if ((record.flags & 1) != 0) {
                platform::LeaveCriticalSection(record.criticalSection);
                continue;
            }
            record.nativeHandle = -1;
            const int displacement = static_cast<int>(reinterpret_cast<unsigned>(cursor) -
                reinterpret_cast<unsigned>(Bank(bank)));
            operation.result = (bank << 5) + displacement / 0x24;
            break;
        }
        if (operation.result != -1) break;
    }
}
void UnlockTable(void*) { ::nfs::thread::ThreadRuntimeLocks::Unlock(0xb); }
using FileType = unsigned NFS_STDCALL(unsigned);
using SetStandardHandle = int NFS_STDCALL(unsigned long, void*);
void PublishStandardHandle(int descriptor, int nativeHandle) {
    if (*OpaqueAt<int>(NFS_AT(data_00906230)) == 1) {
        if (descriptor == 0)
            (*OpaqueAt<SetStandardHandle*>(NFS_IMPORT_AT(SetStdHandle)))(0xfffffff6u, reinterpret_cast<void*>(nativeHandle));
        else if (descriptor == 1)
            (*OpaqueAt<SetStandardHandle*>(NFS_IMPORT_AT(SetStdHandle)))(0xfffffff5u, reinterpret_cast<void*>(nativeHandle));
        else if (descriptor == 2)
            (*OpaqueAt<SetStandardHandle*>(NFS_IMPORT_AT(SetStdHandle)))(0xfffffff4u, reinterpret_cast<void*>(nativeHandle));
    }
}
struct Adoption { int descriptor; unsigned nativeHandle; unsigned char flags; };
void AdoptLocked(void* payload) {
    auto& operation = *static_cast<Adoption*>(payload);
    DescriptorRegistry::BindNativeHandle(operation.descriptor, static_cast<int>(operation.nativeHandle));
    operation.flags |= 1;
    DescriptorRegistry::Record(operation.descriptor).flags = operation.flags;
}
void UnlockAdoption(void* payload) {
    DescriptorRegistry::Unlock(static_cast<Adoption*>(payload)->descriptor);
}
}  // namespace

unsigned DescriptorRegistry::Count() { return *OpaqueAt<unsigned>(NFS_AT(bss_009C5320)); }
Descriptor& DescriptorRegistry::Record(int descriptor) {
    return *reinterpret_cast<Descriptor*>(Bank(descriptor >> 5) + (descriptor & 31) * 0x24);
}
bool DescriptorRegistry::IsOpen(int descriptor) { return (Record(descriptor).flags & 1) != 0; }

// 0x007DF010: out-of-range descriptors, including negative values, are not devices.
bool DescriptorRegistry::IsDevice(int descriptor) {
    return static_cast<unsigned>(descriptor) < Count() &&
           (Record(descriptor).flags & 0x40u) != 0u;
}
int DescriptorRegistry::SetTextMode(int descriptor, int mode) {
    // Reload the record for each access: the flag byte can alias the bank table.
    const unsigned previous = static_cast<volatile Descriptor&>(Record(descriptor)).flags & 0x80u;
    if (mode == 0x8000) {
        const unsigned flags = static_cast<volatile Descriptor&>(Record(descriptor)).flags;
        static_cast<volatile Descriptor&>(Record(descriptor)).flags =
            static_cast<unsigned char>(flags & ~0x80u);
    } else if (mode == 0x4000) {
        const unsigned flags = static_cast<volatile Descriptor&>(Record(descriptor)).flags;
        static_cast<volatile Descriptor&>(Record(descriptor)).flags =
            static_cast<unsigned char>(flags | 0x80u);
    } else {
        runtime::ThreadErrors::Number() = 22;
        return -1;
    }
    return previous != 0 ? 0x4000 : 0x8000;
}
int DescriptorRegistry::Allocate() {
    if (::nfs::thread::ThreadRuntimeLocks::Ensure(0xb) == 0) return -1;
    Allocation operation;
    ::nfs::thread::ThreadRuntimeLocks::Lock(0xb);
    // Scope 8bf0b0 level 0. The selected record lock is returned to the caller.
    platform::RunWithRuntimeCleanup(AllocateUnderTableLock, UnlockTable, &operation);
    return operation.result;
}
int DescriptorRegistry::Lock(int descriptor) {
    auto& record = Record(descriptor);
    if (record.lockInitialized == 0 && !EnsureSection(record)) return 0;
    platform::EnterCriticalSection(Record(descriptor).criticalSection);
    return 1;
}
void DescriptorRegistry::Unlock(int descriptor) {
    platform::LeaveCriticalSection(Record(descriptor).criticalSection);
}
int DescriptorRegistry::NativeHandle(int descriptor) {
    if (static_cast<unsigned>(descriptor) < Count() && IsOpen(descriptor))
        return Record(descriptor).nativeHandle;
    BadHandle();
    return -1;
}
int DescriptorRegistry::BindNativeHandle(int descriptor, int nativeHandle) {
    if (static_cast<unsigned>(descriptor) < Count() && Record(descriptor).nativeHandle == -1) {
        PublishStandardHandle(descriptor, nativeHandle);
        Record(descriptor).nativeHandle = nativeHandle;
        return 0;
    }
    BadHandle();
    return -1;
}
int DescriptorRegistry::ReleaseNativeHandle(int descriptor) {
    if (static_cast<unsigned>(descriptor) < Count() && IsOpen(descriptor) &&
        Record(descriptor).nativeHandle != -1) {
        PublishStandardHandle(descriptor, 0);
        Record(descriptor).nativeHandle = -1;
        return 0;
    }
    BadHandle();
    return -1;
}
int DescriptorRegistry::Adopt(unsigned nativeHandle, unsigned flags) {
    unsigned char fileFlags = 0;
    if ((flags & 8) != 0) fileFlags |= 0x20;
    if ((flags & 0x4000) != 0) fileFlags |= 0x80;
    if ((flags & 0x80) != 0) fileFlags |= 0x10;
    const unsigned type = (*OpaqueAt<FileType*>(NFS_IMPORT_AT(GetFileType)))(nativeHandle);
    if (type == 0) {
        runtime::ThreadErrors::RecordSystemError(platform::files::LastError());
        return -1;
    }
    if (type == 2) fileFlags |= 0x40;
    else if (type == 3) fileFlags |= 8;
    const int descriptor = Allocate();
    if (descriptor == -1) {
        runtime::ThreadErrors::Number() = 0x18;
        runtime::ThreadErrors::SystemCode() = 0;
        return -1;
    }
    Adoption operation{descriptor, nativeHandle, fileFlags};
    // Original 8bf0c8 arms only after Allocate has returned a locked slot.
    platform::RunWithRuntimeCleanup(AdoptLocked, UnlockAdoption, &operation);
    return descriptor;
}

}  // namespace nfs::file

NFS_BIND_CODE(0x007e4090, nfs::file::DescriptorRegistry::Allocate);
NFS_DIAGNOSTIC_CODE(0x007e4090, nfs::file::DescriptorRegistry::Allocate);
NFS_BIND_CODE(0x007e4520, nfs::file::DescriptorRegistry::Adopt);
NFS_DIAGNOSTIC_CODE(0x007e4520, nfs::file::DescriptorRegistry::Adopt);
NFS_BIND_CODE(0x007e4670, nfs::file::DescriptorRegistry::Lock);
NFS_DIAGNOSTIC_CODE(0x007e4670, nfs::file::DescriptorRegistry::Lock);
NFS_BIND_CODE(0x007e4760, nfs::file::DescriptorRegistry::Unlock);
NFS_DIAGNOSTIC_CODE(0x007e4760, nfs::file::DescriptorRegistry::Unlock);
NFS_BIND_CODE(0x007e44b0, nfs::file::DescriptorRegistry::NativeHandle);
NFS_DIAGNOSTIC_CODE(0x007e44b0, nfs::file::DescriptorRegistry::NativeHandle);
NFS_BIND_CODE(0x007e4310, nfs::file::DescriptorRegistry::BindNativeHandle);
NFS_DIAGNOSTIC_CODE(0x007e4310, nfs::file::DescriptorRegistry::BindNativeHandle);
NFS_BIND_CODE(0x007e43d0, nfs::file::DescriptorRegistry::ReleaseNativeHandle);
NFS_DIAGNOSTIC_CODE(0x007e43d0, nfs::file::DescriptorRegistry::ReleaseNativeHandle);
NFS_BIND_CODE(0x007e75c0, nfs::file::DescriptorRegistry::SetTextMode);
NFS_DIAGNOSTIC_CODE(0x007e75c0, nfs::file::DescriptorRegistry::SetTextMode);
