#pragma once

#include "game/file/async/operation.h"

namespace nfs::file {

enum class ConcreteOperation { Exists, Remove, Open, Close, Read, Read64, Write, Size };

namespace detail {
// These are the original relocation words. FileOperationDispatch interprets
// the four slots at the call sites without changing the providers' ABI.
struct RawFileOperationRow {
    using Code = void (*)();
    Code destroy;
    Code run;
    Code finish;
    Code cancel;
};
static_assert(sizeof(RawFileOperationRow) == sizeof(FileOperationDispatch));

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern const RawFileOperationRow concreteOperationRows[8];
#endif
}  // namespace detail

inline unsigned ConcreteOperationTable(ConcreteOperation operation) {
    const auto index = static_cast<unsigned>(operation);
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return reinterpret_cast<unsigned>(&detail::concreteOperationRows[index]);
#else
    return 0x008c2028u + index * sizeof(detail::RawFileOperationRow);
#endif
}

// These operation objects live in the FileSystem pool. Constructors publish
// them only after their payload is complete; Finish is called by the collector.
struct NamedFileOperation {
    FileOperation operation;

    static NamedFileOperation* NFS_THISCALL ConstructExists(void* storage, const char* name,
        unsigned priority, unsigned user, FileDeviceWorker* device);
    static NamedFileOperation* NFS_THISCALL ConstructRemove(void* storage, const char* name,
        unsigned priority, unsigned user, FileDeviceWorker* device);
    static NamedFileOperation* NFS_THISCALL ConstructOpen(void* storage, const char* name,
        unsigned mode, unsigned priority, unsigned user, FileDeviceWorker* device);
    static void* NFS_THISCALL KeepName(NamedFileOperation* self, const char* name);
    static int NFS_THISCALL CheckExists(NamedFileOperation* self, FileDeviceWorker* device);
    static unsigned NFS_THISCALL Open(NamedFileOperation* self, FileDeviceWorker* device);
    static unsigned NFS_THISCALL Remove(NamedFileOperation* self, FileDeviceWorker* device);
    static unsigned long long NFS_THISCALL FinishExists(NamedFileOperation* self);
    static unsigned long long NFS_THISCALL FinishRemove(NamedFileOperation* self);
    static long long NFS_THISCALL FinishOpen(NamedFileOperation* self);

private:
    static NamedFileOperation* Construct(void* storage, const char* name, unsigned table,
        unsigned priority, unsigned user, FileDeviceWorker* device);
};
static_assert(sizeof(NamedFileOperation) == 0x34);

struct FileTransferOperation {
    FileOperation operation;
    unsigned unk_34;
    unsigned transferredLow;
    unsigned transferredHigh;

    static FileTransferOperation* NFS_THISCALL ConstructRead(void* storage, FileHandleRecord* file,
        int count, int position, void* buffer, unsigned priority, unsigned user,
        FileDeviceWorker* device);
    static FileTransferOperation* NFS_THISCALL ConstructRead64(void* storage, FileHandleRecord* file,
        unsigned countLow, unsigned countHigh, unsigned positionLow,
        unsigned positionHigh, void* buffer, unsigned priority, unsigned user,
        FileDeviceWorker* device);
    static FileTransferOperation* NFS_THISCALL ConstructWrite(void* storage, FileHandleRecord* file,
        int count, int position, void* buffer, unsigned priority, unsigned user,
        FileDeviceWorker* device);
    static unsigned NFS_THISCALL ReadStep(FileTransferOperation* self, FileDeviceWorker* device);
    static unsigned NFS_THISCALL ReadChunkStep(FileTransferOperation* self, FileDeviceWorker* device);
    static FileHandleRecord* NFS_THISCALL Write(FileTransferOperation* self, FileDeviceWorker* device);
    static unsigned long long NFS_THISCALL Transferred(const FileTransferOperation* self);
    static unsigned long long NFS_THISCALL Written(const FileTransferOperation* self);
};
static_assert(sizeof(FileTransferOperation) == 0x40);
static_assert(offsetof(FileTransferOperation, transferredLow) == 0x38);

struct FileHandleOperation {
    FileOperation operation;

    static FileHandleOperation* NFS_THISCALL ConstructClose(void* storage, FileHandleRecord* file,
        unsigned priority, unsigned user, FileDeviceWorker* device);
    static FileHandleOperation* NFS_THISCALL ConstructSize(void* storage, FileHandleRecord* file,
        unsigned priority, unsigned user, FileDeviceWorker* device);
    static unsigned NFS_THISCALL ReadSize(FileHandleOperation* self, FileDeviceWorker* device);
    static unsigned long long NFS_THISCALL Size(const FileHandleOperation* self);
    static unsigned long long NFS_THISCALL Close(FileHandleOperation* self);

private:
    static FileHandleOperation* Construct(void* storage, FileHandleRecord* file,
        unsigned table, unsigned priority, unsigned user, FileDeviceWorker* device);
};

}  // namespace nfs::file
