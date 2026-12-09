#pragma once

#include "core/original.h"

// Legacy entry signatures retained by the platform service adapters.
namespace nfs::file {

unsigned NFS_STDCALL WriteFile_85d440(void* file, void* buffer,
                                      unsigned count, unsigned* done,
                                      void* overlapped);

unsigned NFS_STDCALL ReadFile_85d47c(void* file, void* buffer,
                                     unsigned count, unsigned* done,
                                     void* overlapped);

unsigned NFS_STDCALL SetFilePointer_85d4ee(void* file, long low,
                                           long* high, unsigned method);

void* NFS_STDCALL CreateFileA_85d506(const char* name, unsigned access,
                                     unsigned share, void* security,
                                     unsigned disposition, unsigned flags,
                                     void* pattern);

unsigned NFS_STDCALL SetEndOfFile_85d50c(void* file);

unsigned NFS_STDCALL SetEvent_85d554(void* event);

unsigned NFS_STDCALL GetCurrentDirectoryA_85d566(unsigned size,
                                                 char* buffer);

unsigned NFS_STDCALL MoveFileA_85d56c(const char* from, const char* to);

unsigned NFS_STDCALL GetFileSize_85d572(void* file, unsigned* high);

unsigned NFS_STDCALL GetDiskFreeSpaceExA_85d578(const char* directory,
                                                void* available,
                                                void* total, void* free);

unsigned NFS_STDCALL FindClose_7c3f6a(void* search);

unsigned NFS_STDCALL FindNextFile_7c3f70(void* search, void* data);

void* NFS_STDCALL FindFirstFile_7c3f76(const char* pattern, void* data);

unsigned NFS_STDCALL DeleteFile_7c3f82(const char* path);

unsigned NFS_STDCALL GetDriveType_7c3f9a(const char* root);

unsigned NFS_STDCALL GetLogicalDrives_7c3fa0();

unsigned NFS_STDCALL GetLongPathName_7c3fe2(const char* path, char* out,
                                            unsigned size);

unsigned NFS_STDCALL CreateDirectory_7c4006(const char* path,
                                            void* security);

int NFS_STDCALL MessageBoxA_7e87f6(void* window, const char* text,
                                   const char* caption, unsigned type);

}  // namespace nfs::file
