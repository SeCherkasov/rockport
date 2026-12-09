#pragma once

#include "platform/legacy_abi.h"

namespace nfs::platform::files {

// Compatibility services for the existing 32-bit game. Handles and native
// request records are opaque; the backend preserves their binary contracts.
unsigned Write(void* file, const void* buffer, unsigned count, void* done, void* request);
unsigned Read(void* file, void* buffer, unsigned count, void* done, void* request);
unsigned Seek(void* file, int distance, void* high, unsigned origin);
void* Open(const char* path, unsigned access, unsigned share, void* security, unsigned disposition, unsigned flags, void* pattern);
unsigned Truncate(void* file);
unsigned WorkingDirectory(unsigned size, char* buffer);
unsigned Move(const char* from, const char* to);
unsigned Size(void* file, void* high);
unsigned FreeSpace(const char* directory, void* available, void* total, void* freeBytes);
unsigned ClusterSpace(const char* root, unsigned* sectors, unsigned* bytes,
                      unsigned* freeClusters, unsigned* totalClusters);
unsigned CloseSearch(const void* search);
unsigned FindNext(void* search, void* entry);
void* FindFirst(const char* pattern, void* entry);
unsigned Remove(const char* path);
unsigned DriveType(const char* root);
unsigned LogicalDrives();
unsigned LongPath(const char* path, char* out, unsigned size);
unsigned CreateDirectory(const char* path, void* security);
unsigned LastError();

// Serial-port records and asynchronous requests keep their native layouts.
unsigned WaitSerialEvent(void* port, unsigned* mask, void* overlapped);
unsigned GetOverlappedResult(void* handle, void* overlapped, unsigned* done, unsigned wait);
unsigned SetSerialMask(void* port, unsigned mask);
unsigned PurgeSerial(void* port, unsigned flags);
unsigned SetSerialState(void* port, void* state);
unsigned GetSerialState(void* port, void* state);
unsigned SetSerialConfig(void* port, void* config, unsigned size);
unsigned GetSerialConfig(void* port, void* config, unsigned* size);
unsigned SetSerialTimeouts(void* port, void* timeouts);
unsigned SetupSerialQueues(void* port, unsigned inputSize, unsigned outputSize);

using CreateDirectoryCallback = unsigned NFS_PLATFORM_CALL(const char*, void*);
CreateDirectoryCallback* CaptureCreateDirectory();

using FindNextCallback = unsigned NFS_PLATFORM_CALL(void*, void*);
FindNextCallback* CaptureFindNext();

using OpenCallback = void* NFS_PLATFORM_CALL(const char*, unsigned, unsigned, void*, unsigned, unsigned, void*);
OpenCallback* CaptureOpen();

using ReadCallback = unsigned NFS_PLATFORM_CALL(void*, void*, unsigned, void*, void*);
ReadCallback* CaptureRead();

using RemoveCallback = unsigned NFS_PLATFORM_CALL(const char*);
RemoveCallback* CaptureRemove();

}  // namespace nfs::platform::files
