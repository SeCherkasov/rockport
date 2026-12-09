#include "platform/files.h"
#include "platform/imports.h"
#include "core/original.h"

namespace nfs::platform::files {

unsigned Write(void* file, const void* buffer, unsigned count, void* done, void* request) {
    using Import = unsigned NFS_STDCALL(void*, const void*, unsigned, void*, void*);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(WriteFile)))(file, buffer, count, done, request);
}

unsigned Read(void* file, void* buffer, unsigned count, void* done, void* request) {
    using Import = unsigned NFS_STDCALL(void*, void*, unsigned, void*, void*);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(ReadFile)))(file, buffer, count, done, request);
}

unsigned Seek(void* file, int distance, void* high, unsigned origin) {
    using Import = unsigned NFS_STDCALL(void*, int, void*, unsigned);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(SetFilePointer)))(file, distance, high, origin);
}

void* Open(const char* path, unsigned access, unsigned share, void* security, unsigned disposition, unsigned flags, void* pattern) {
    using Import = void* NFS_STDCALL(const char*, unsigned, unsigned, void*, unsigned, unsigned, void*);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(CreateFileA)))(path, access, share, security, disposition, flags, pattern);
}

unsigned Truncate(void* file) {
    using Import = unsigned NFS_STDCALL(void*);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(SetEndOfFile)))(file);
}

unsigned WorkingDirectory(unsigned size, char* buffer) {
    using Import = unsigned NFS_STDCALL(unsigned, char*);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(GetCurrentDirectoryA)))(size, buffer);
}

unsigned Move(const char* from, const char* to) {
    using Import = unsigned NFS_STDCALL(const char*, const char*);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(MoveFileA)))(from, to);
}

unsigned Size(void* file, void* high) {
    using Import = unsigned NFS_STDCALL(void*, void*);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(GetFileSize)))(file, high);
}

unsigned FreeSpace(const char* directory, void* available, void* total, void* freeBytes) {
    using Import = unsigned NFS_STDCALL(const char*, void*, void*, void*);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(GetDiskFreeSpaceExA)))(directory, available, total, freeBytes);
}

unsigned ClusterSpace(const char* root, unsigned* sectors, unsigned* bytes,
                      unsigned* freeClusters, unsigned* totalClusters) {
    using Import = unsigned NFS_STDCALL(const char*, unsigned*, unsigned*, unsigned*, unsigned*);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(GetDiskFreeSpaceA)))(
        root, sectors, bytes, freeClusters, totalClusters);
}

unsigned CloseSearch(const void* search) {
    using Import = unsigned NFS_STDCALL(const void*);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(FindClose)))(search);
}

unsigned FindNext(void* search, void* entry) {
    using Import = unsigned NFS_STDCALL(void*, void*);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(FindNextFileA)))(search, entry);
}

void* FindFirst(const char* pattern, void* entry) {
    using Import = void* NFS_STDCALL(const char*, void*);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(FindFirstFileA)))(pattern, entry);
}

unsigned Remove(const char* path) {
    using Import = unsigned NFS_STDCALL(const char*);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(DeleteFileA)))(path);
}

unsigned DriveType(const char* root) {
    using Import = unsigned NFS_STDCALL(const char*);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(GetDriveTypeA)))(root);
}

unsigned LogicalDrives() {
    using Import = unsigned NFS_STDCALL();
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(GetLogicalDrives)))();
}

unsigned LongPath(const char* path, char* out, unsigned size) {
    using Import = unsigned NFS_STDCALL(const char*, char*, unsigned);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(GetLongPathNameA)))(path, out, size);
}

unsigned CreateDirectory(const char* path, void* security) {
    using Import = unsigned NFS_STDCALL(const char*, void*);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(CreateDirectoryA)))(path, security);
}

unsigned LastError() {
    using Import = unsigned NFS_STDCALL();
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(GetLastError)))();
}

CreateDirectoryCallback* CaptureCreateDirectory() {
    return *reinterpret_cast<CreateDirectoryCallback**>(NFS_IMPORT_AT(CreateDirectoryA));
}

FindNextCallback* CaptureFindNext() {
    return *reinterpret_cast<FindNextCallback**>(NFS_IMPORT_AT(FindNextFileA));
}

OpenCallback* CaptureOpen() {
    return *reinterpret_cast<OpenCallback**>(NFS_IMPORT_AT(CreateFileA));
}

ReadCallback* CaptureRead() {
    return *reinterpret_cast<ReadCallback**>(NFS_IMPORT_AT(ReadFile));
}

RemoveCallback* CaptureRemove() {
    return *reinterpret_cast<RemoveCallback**>(NFS_IMPORT_AT(DeleteFileA));
}

unsigned WaitSerialEvent(void* port, unsigned* mask, void* overlapped) {
    using Import = unsigned NFS_STDCALL(void* port, unsigned* mask, void* overlapped);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(WaitCommEvent)))(port, mask, overlapped);
}

unsigned GetOverlappedResult(void* handle, void* overlapped, unsigned* done, unsigned wait) {
    using Import = unsigned NFS_STDCALL(void* handle, void* overlapped, unsigned* done, unsigned wait);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(GetOverlappedResult)))(handle, overlapped, done, wait);
}

unsigned SetSerialMask(void* port, unsigned mask) {
    using Import = unsigned NFS_STDCALL(void* port, unsigned mask);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(SetCommMask)))(port, mask);
}

unsigned PurgeSerial(void* port, unsigned flags) {
    using Import = unsigned NFS_STDCALL(void* port, unsigned flags);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(PurgeComm)))(port, flags);
}

unsigned SetSerialState(void* port, void* state) {
    using Import = unsigned NFS_STDCALL(void* port, void* state);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(SetCommState)))(port, state);
}

unsigned GetSerialState(void* port, void* state) {
    using Import = unsigned NFS_STDCALL(void* port, void* state);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(GetCommState)))(port, state);
}

unsigned SetSerialConfig(void* port, void* config, unsigned size) {
    using Import = unsigned NFS_STDCALL(void* port, void* config, unsigned size);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(SetCommConfig)))(port, config, size);
}

unsigned GetSerialConfig(void* port, void* config, unsigned* size) {
    using Import = unsigned NFS_STDCALL(void* port, void* config, unsigned* size);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(GetCommConfig)))(port, config, size);
}

unsigned SetSerialTimeouts(void* port, void* timeouts) {
    using Import = unsigned NFS_STDCALL(void* port, void* timeouts);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(SetCommTimeouts)))(port, timeouts);
}

unsigned SetupSerialQueues(void* port, unsigned inputSize, unsigned outputSize) {
    using Import = unsigned NFS_STDCALL(void* port, unsigned inputSize, unsigned outputSize);
    return (*reinterpret_cast<Import**>(NFS_IMPORT_AT(SetupComm)))(port, inputSize, outputSize);
}

}  // namespace nfs::platform::files
