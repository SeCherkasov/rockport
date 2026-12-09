#include "game/file/descriptors/registry.h"
#include "platform/imports.h"
#include "game/file/descriptors/io.h"
#include "game/runtime/diagnostics/diagnostic_report.h"
#include "core/opaque.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/runtime/thread_errors.h"
#include "platform/files.h"
#include "platform/runtime_cleanup.h"
#include "game/runtime/thread_record.h"
#include "platform/threads.h"
#include "game/runtime/original_data/objects.h"

#include <bit>

namespace nfs::file {
namespace {
void BadHandle(bool clearSystemError) {
    runtime::ThreadErrors::Number() = 9;
    if (clearSystemError) runtime::ThreadErrors::SystemCode() = 0;
}
// Guarded lowio used one thread-record acquisition for both error stores.
void BadTransferHandle() {
    runtime::ThreadRecord* const record = runtime::ThreadRecord::Current();
    record->errorNumber = 9;
    record->systemError = 0;
}
enum class OperationKind { Close, Read, Write, Seek, Seek64, Commit, Length };
struct LockedOperation {
    int descriptor;
    OperationKind kind;
    char* readBuffer = nullptr;
    const char* writeBuffer = nullptr;
    int readCount = 0;
    unsigned writeCount = 0;
    unsigned origin = 0;
    unsigned distanceLow = 0;
    int high = 0;
    int result = -1;
    long long wideResult = -1;
};
void RunLocked(void* payload) {
    auto& operation = *static_cast<LockedOperation*>(payload);
    const int descriptor = operation.descriptor;
    if (!DescriptorRegistry::IsOpen(descriptor)) {
        switch (operation.kind) {
        case OperationKind::Read:
        case OperationKind::Write:
        case OperationKind::Seek: BadTransferHandle(); break;
        case OperationKind::Close:
        case OperationKind::Commit: BadHandle(false); break;
        case OperationKind::Seek64:
        case OperationKind::Length: BadHandle(true); break;
        }
        return;
    }
    switch (operation.kind) {
    case OperationKind::Close:
        operation.result = DescriptorRegistry::CloseLocked(descriptor);
        break;
    case OperationKind::Read:
        operation.result = DescriptorIO::ReadLocked(descriptor,
            operation.readBuffer, operation.readCount);
        break;
    case OperationKind::Write:
        operation.result = DescriptorIO::WriteLocked(descriptor,
            operation.writeBuffer, operation.writeCount);
        break;
    case OperationKind::Seek:
        operation.result = DescriptorRegistry::SeekLocked(descriptor,
            static_cast<int>(operation.distanceLow), operation.origin);
        break;
    case OperationKind::Seek64:
        operation.wideResult = DescriptorRegistry::Seek64Locked(descriptor,
            operation.distanceLow, operation.high, operation.origin);
        break;
    case OperationKind::Commit: {
        using FlushFile = int NFS_STDCALL(int);
        const int nativeHandle = DescriptorRegistry::NativeHandle(descriptor);
        const unsigned error = (*OpaqueAt<FlushFile*>(NFS_IMPORT_AT(FlushFileBuffers)))(nativeHandle) == 0
            ? platform::files::LastError() : 0;
        if (error == 0) operation.result = 0;
        else {
            runtime::ThreadErrors::SystemCode() = error;
            runtime::ThreadErrors::Number() = 9;
        }
        break;
    }
    case OperationKind::Length: {
        const int here = DescriptorRegistry::SeekLocked(descriptor, 0, 1);
        if (here != -1) {
            operation.result = DescriptorRegistry::SeekLocked(descriptor, 0, 2);
            // Restore even when the end seek failed and returned -1.
            if (here != operation.result) DescriptorRegistry::SeekLocked(descriptor, here, 0);
        }
        break;
    }
    }
}
void UnlockOperation(void* payload) {
    DescriptorRegistry::Unlock(static_cast<LockedOperation*>(payload)->descriptor);
}
bool Validate(int descriptor, OperationKind kind) {
    if (static_cast<unsigned>(descriptor) < DescriptorRegistry::Count() &&
        DescriptorRegistry::IsOpen(descriptor)) return true;
    if (kind == OperationKind::Read || kind == OperationKind::Write || kind == OperationKind::Seek)
        BadTransferHandle();
    else BadHandle(kind != OperationKind::Commit);
    return false;
}
void RunWithDescriptorLock(LockedOperation& operation) {
    // Old fronts do not turn Lock's zero result into a new early-return path.
    DescriptorRegistry::Lock(operation.descriptor);
    // Arm only after Lock returns, as in the original finally scopes. Results
    // live in the payload across both normal cleanup and native unwind.
    platform::RunWithRuntimeCleanup(RunLocked, UnlockOperation, &operation);
}
}  // namespace

int DescriptorRegistry::CloseLocked(int descriptor) {
    unsigned error = 0;
    if (NativeHandle(descriptor) != -1) {
        bool shared = false;
        if (descriptor == 1 || descriptor == 2) {
            const int first = NativeHandle(1);
            const int second = NativeHandle(2);
            shared = first == second;
        }
        if (!shared) {
            const int handle = NativeHandle(descriptor);
            if (platform::CloseHandle(reinterpret_cast<void*>(handle)) == 0)
                error = platform::files::LastError();
        }
    }
    ReleaseNativeHandle(descriptor);
    Record(descriptor).flags = 0;
    if (error != 0) {
        runtime::ThreadErrors::RecordSystemError(error);
        return -1;
    }
    return 0;
}
int DescriptorRegistry::SeekLocked(int descriptor, int distance, unsigned origin) {
    const int handle = NativeHandle(descriptor);
    if (handle == -1) {
        runtime::ThreadErrors::Number() = 9;
        return -1;
    }
    const unsigned position = platform::files::Seek(reinterpret_cast<void*>(handle), distance, nullptr, origin);
    const unsigned error = position == 0xffffffffu ? platform::files::LastError() : 0;
    if (error != 0) {
        runtime::ThreadErrors::RecordSystemError(error);
        return -1;
    }
    Record(descriptor).flags &= static_cast<unsigned char>(~2u);
    return static_cast<int>(position);
}
long long DescriptorRegistry::Seek64Locked(int descriptor, unsigned low, int high, unsigned origin) {
    const int handle = NativeHandle(descriptor);
    if (handle == -1) {
        runtime::ThreadErrors::Number() = 9;
        return -1;
    }
    low = platform::files::Seek(reinterpret_cast<void*>(handle), static_cast<int>(low), &high, origin);
    if (low == 0xffffffffu) {
        const unsigned error = platform::files::LastError();
        if (error != 0) {
            runtime::ThreadErrors::RecordSystemError(error);
            return -1;
        }
    }
    Record(descriptor).flags &= static_cast<unsigned char>(~2u);
    const unsigned long long bits = (static_cast<unsigned long long>(static_cast<unsigned>(high)) << 32) | low;
    long long result;
    __builtin_memcpy(&result, &bits, sizeof(result));
    return result;
}
int DescriptorRegistry::Close(int descriptor) {
    if (!Validate(descriptor, OperationKind::Close)) return -1;
    LockedOperation operation{descriptor, OperationKind::Close};
    RunWithDescriptorLock(operation);
    return operation.result;
}
int DescriptorRegistry::Read(int descriptor, char* buffer, int count) {
    if (!Validate(descriptor, OperationKind::Read)) return -1;
    LockedOperation operation{descriptor, OperationKind::Read};
    operation.readBuffer = buffer;
    operation.readCount = count;
    RunWithDescriptorLock(operation);
    return operation.result;
}
int DescriptorRegistry::Write(int descriptor, const char* buffer, unsigned count) {
    if (!Validate(descriptor, OperationKind::Write)) return -1;
    LockedOperation operation{descriptor, OperationKind::Write};
    operation.writeBuffer = buffer;
    operation.writeCount = count;
    RunWithDescriptorLock(operation);
    return operation.result;
}
int DescriptorRegistry::Seek(int descriptor, int distance, unsigned origin) {
    if (!Validate(descriptor, OperationKind::Seek)) return -1;
    LockedOperation operation{descriptor, OperationKind::Seek};
    operation.distanceLow = static_cast<unsigned>(distance);
    operation.origin = origin;
    RunWithDescriptorLock(operation);
    return operation.result;
}
long long DescriptorRegistry::Seek64(int descriptor, long long distance, int origin) {
    if (!Validate(descriptor, OperationKind::Seek64)) return -1;
    const auto bits = static_cast<unsigned long long>(distance);
    LockedOperation operation{descriptor, OperationKind::Seek64};
    operation.distanceLow = static_cast<unsigned>(bits);
    operation.high = static_cast<int>(bits >> 32);
    operation.origin = static_cast<unsigned>(origin);
    RunWithDescriptorLock(operation);
    return operation.wideResult;
}
int DescriptorRegistry::Commit(int descriptor) {
    if (!Validate(descriptor, OperationKind::Commit)) return -1;
    LockedOperation operation{descriptor, OperationKind::Commit};
    RunWithDescriptorLock(operation);
    return operation.result;
}
int DescriptorRegistry::Length(int descriptor) {
    if (!Validate(descriptor, OperationKind::Length)) return -1;
    LockedOperation operation{descriptor, OperationKind::Length};
    RunWithDescriptorLock(operation);
    return operation.result;
}

namespace {
int SubtractFileOffset(int left, int right) {
    return std::bit_cast<int>(static_cast<unsigned>(left) - static_cast<unsigned>(right));
}

int ExtendFileLocked(int descriptor, int remaining) {
    static constexpr char zeros[0x1000]{};
    const int previousMode = DescriptorRegistry::SetTextMode(descriptor, 0x8000);
    int result = 0;
    do {
        const unsigned count = remaining < 0x1000 ? static_cast<unsigned>(remaining) : 0x1000u;
        const int written = DescriptorIO::WriteLocked(descriptor, zeros, count);
        if (written == -1) {
            if (runtime::ThreadErrors::SystemCode() == 5) runtime::ThreadErrors::Number() = 13;
            result = written;
            break;
        }
        remaining = SubtractFileOffset(remaining, written);
    } while (remaining > 0);
    DescriptorRegistry::SetTextMode(descriptor, previousMode);
    return result;
}

int TruncateFileLocked(int descriptor, int length) {
    DescriptorRegistry::SeekLocked(descriptor, length, 0);
    const int handle = DescriptorRegistry::NativeHandle(descriptor);
    if (platform::files::Truncate(reinterpret_cast<void*>(handle)) != 0) return 0;
    runtime::ThreadErrors::Number() = 13;
    const unsigned failure = platform::files::LastError();
    runtime::ThreadErrors::SystemCode() = failure;
    return -1;
}
}  // namespace

// Native 7E6890 took two cdecl words and returned the status in EAX.
// Its remaining caller owns the lock and passes ordinary descriptor values.
int DescriptorRegistry::ResizeLocked(int descriptor, int length) {
    if (length < 0 && runtime::DiagnosticReport::Report(2,
            reinterpret_cast<const char*>(NFS_AT(rdata_008BF15C)), 0x79,
            nullptr, reinterpret_cast<const char*>(NFS_AT(rdata_008BF168))) == 1) {
        asm volatile("int3");
    }
    const int position = SeekLocked(descriptor, 0, 1);
    if (position == -1) return -1;
    const int end = SeekLocked(descriptor, 0, 2);
    if (end == -1) return -1;

    const int remaining = SubtractFileOffset(length, end);
    int result = 0;
    if (remaining > 0) result = ExtendFileLocked(descriptor, remaining);
    else if (remaining < 0) result = TruncateFileLocked(descriptor, length);
    SeekLocked(descriptor, position, 0);
    return result;
}

}  // namespace nfs::file

NFS_BIND_CODE(0x0085e570, nfs::file::DescriptorRegistry::Length);
NFS_DIAGNOSTIC_CODE(0x0085e570, nfs::file::DescriptorRegistry::Length);
NFS_BIND_CODE(0x007d75b0, nfs::file::DescriptorRegistry::CloseLocked);
NFS_DIAGNOSTIC_CODE(0x007d75b0, nfs::file::DescriptorRegistry::CloseLocked);
NFS_BIND_CODE(0x007d74c0, nfs::file::DescriptorRegistry::Close);
NFS_DIAGNOSTIC_CODE(0x007d74c0, nfs::file::DescriptorRegistry::Close);
NFS_BIND_CODE(0x007e3b90, nfs::file::DescriptorRegistry::SeekLocked);
NFS_DIAGNOSTIC_CODE(0x007e3b90, nfs::file::DescriptorRegistry::SeekLocked);
NFS_BIND_CODE(0x007e5860, nfs::file::DescriptorRegistry::Seek64);
NFS_DIAGNOSTIC_CODE(0x007e5860, nfs::file::DescriptorRegistry::Seek64);
NFS_BIND_CODE(0x007e3f80, nfs::file::DescriptorRegistry::Commit);
NFS_DIAGNOSTIC_CODE(0x007e3f80, nfs::file::DescriptorRegistry::Commit);
NFS_BIND_CODE(0x007db5b0, nfs::file::DescriptorRegistry::Read);
NFS_DIAGNOSTIC_CODE(0x007db5b0, nfs::file::DescriptorRegistry::Read);
NFS_BIND_CODE(0x007dbbc0, nfs::file::DescriptorRegistry::Write);
NFS_DIAGNOSTIC_CODE(0x007dbbc0, nfs::file::DescriptorRegistry::Write);
NFS_BIND_CODE(0x007e3a80, nfs::file::DescriptorRegistry::Seek);
NFS_DIAGNOSTIC_CODE(0x007e3a80, nfs::file::DescriptorRegistry::Seek);
NFS_BIND_CODE(0x007e5980, nfs::file::DescriptorRegistry::Seek64Locked);
NFS_DIAGNOSTIC_CODE(0x007e5980, nfs::file::DescriptorRegistry::Seek64Locked);
