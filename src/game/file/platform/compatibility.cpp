#include "game/file/platform/compatibility.h"
#include "core/hook.h"
#include "platform/threads.h"
#include "platform/files.h"
#include "platform/window.h"

// Legacy entries preserve their original ABI and delegate native work to platform services.

namespace nfs::file {

// kernelimports compatibility entries.
// 0x0085D440, 6 bytes. WriteFile (slot 0x00890228). stdcall, five words.
unsigned NFS_STDCALL WriteFile_85d440(void* file, void* buffer,
                                      unsigned count, unsigned* done,
                                      void* overlapped) {
    return ::nfs::platform::files::Write(file, buffer, count, done,
                                            overlapped);
}

// 0x0085D47C, 6 bytes. ReadFile (slot 0x00890250). stdcall, five words.
unsigned NFS_STDCALL ReadFile_85d47c(void* file, void* buffer,
                                     unsigned count, unsigned* done,
                                     void* overlapped) {
    return ::nfs::platform::files::Read(file, buffer, count, done,
                                            overlapped);
}

// 0x0085D4EE, 6 bytes. SetFilePointer (slot 0x0089029C): handle, low
// distance, high distance in/out, method. stdcall, four words.

unsigned NFS_STDCALL SetFilePointer_85d4ee(void* file, long low,
                                           long* high, unsigned method) {
    return ::nfs::platform::files::Seek(file, low, high, method);
}

// 0x0085D506, 6 bytes. CreateFileA (slot 0x008902AC): name, access, share
// mode, attributes, disposition, flags, template. stdcall, seven words.

void* NFS_STDCALL CreateFileA_85d506(const char* name, unsigned access,
                                     unsigned share, void* security,
                                     unsigned disposition, unsigned flags,
                                     void* pattern) {
    return ::nfs::platform::files::Open(
        name, access, share, security, disposition, flags, pattern);
}

// 0x0085D50C, 6 bytes. SetEndOfFile (slot 0x008902B0): handle. stdcall,
// one word.
unsigned NFS_STDCALL SetEndOfFile_85d50c(void* file) {
    return ::nfs::platform::files::Truncate(file);
}

// 0x0085D554, 6 bytes. SetEvent (slot 0x00890198): event. stdcall, one
// word.
unsigned NFS_STDCALL SetEvent_85d554(void* event) {
    return ::nfs::platform::SetEvent(event);
}

// 0x0085D566, 6 bytes. GetCurrentDirectoryA (slot 0x00890174): buffer
// size, buffer. stdcall, two words.
unsigned NFS_STDCALL GetCurrentDirectoryA_85d566(unsigned size,
                                                 char* buffer) {
    return ::nfs::platform::files::WorkingDirectory(
        size, buffer);
}

// 0x0085D56C, 6 bytes. MoveFileA (slot 0x00890170): from, to. stdcall,
// two words.
unsigned NFS_STDCALL MoveFileA_85d56c(const char* from, const char* to) {
    return ::nfs::platform::files::Move(from, to);
}

// 0x0085D572, 6 bytes. GetFileSize (slot 0x0089016C): handle, high word
// out. stdcall, two words.
unsigned NFS_STDCALL GetFileSize_85d572(void* file, unsigned* high) {
    return ::nfs::platform::files::Size(
        file, high);
}

// 0x0085D578, 6 bytes. GetDiskFreeSpaceExA (slot 0x00890168): directory,
// free to caller out, total out, total free out. stdcall, four words.

unsigned NFS_STDCALL GetDiskFreeSpaceExA_85d578(const char* directory,
                                                void* available,
                                                void* total, void* free) {
    return ::nfs::platform::files::FreeSpace(directory, available,
                                                   total, free);
}

// kernelimports2 compatibility entries.
// 0x007C3F6A, 6 bytes. FindClose (slot 0x00890108): search handle.
// stdcall, one word.
unsigned NFS_STDCALL FindClose_7c3f6a(void* search) {
    return ::nfs::platform::files::CloseSearch(search);
}

// 0x007C3F70, 6 bytes. FindNextFileA (slot 0x00890104): search handle,
// find data out. stdcall, two words.
unsigned NFS_STDCALL FindNextFile_7c3f70(void* search, void* data) {
    return ::nfs::platform::files::FindNext(search, data);
}

// 0x007C3F76, 6 bytes. FindFirstFileA (slot 0x00890100): pattern, find
// data out; answers the search handle. stdcall, two words.
void* NFS_STDCALL FindFirstFile_7c3f76(const char* pattern, void* data) {
    return ::nfs::platform::files::FindFirst(pattern, data);
}

// 0x007C3F82, 6 bytes. DeleteFileA (slot 0x008900F8): path. stdcall, one
// word.
unsigned NFS_STDCALL DeleteFile_7c3f82(const char* path) {
    return ::nfs::platform::files::Remove(path);
}

// 0x007C3F9A, 6 bytes. GetDriveTypeA (slot 0x008900E8): root path.
// stdcall, one word.
unsigned NFS_STDCALL GetDriveType_7c3f9a(const char* root) {
    return ::nfs::platform::files::DriveType(root);
}

// 0x007C3FA0, 6 bytes. GetLogicalDrives (slot 0x008900E4): answers the
// drive bit mask. stdcall, no words.
unsigned NFS_STDCALL GetLogicalDrives_7c3fa0() {
    return ::nfs::platform::files::LogicalDrives();
}

// 0x007C3FE2, 6 bytes. GetLongPathNameA (slot 0x00890070): short path,
// buffer, its size. stdcall, three words.
unsigned NFS_STDCALL GetLongPathName_7c3fe2(const char* path, char* out,
                                            unsigned size) {
    return ::nfs::platform::files::LongPath(path, out, size);
}

// 0x007C4006, 6 bytes. CreateDirectoryA (slot 0x00890088): path,
// security attributes. stdcall, two words.
unsigned NFS_STDCALL CreateDirectory_7c4006(const char* path,
                                            void* security) {
    return ::nfs::platform::files::CreateDirectory(path, security);
}

// userimports compatibility entries.
// 0x007E87F6, 6 bytes. MessageBoxA (slot 0x0089039C): window, text,
// caption, type; answers the button. stdcall, four words.
int NFS_STDCALL MessageBoxA_7e87f6(void* window, const char* text,
                                   const char* caption, unsigned type) {
    return ::nfs::platform::window::MessageBox(
        window, text, caption, type);
}

}  // namespace nfs::file

NFS_BIND_CODE(0x0085d440, nfs::file::WriteFile_85d440);
NFS_DIAGNOSTIC_CODE(0x0085d440, nfs::file::WriteFile_85d440);
NFS_BIND_CODE(0x0085d47c, nfs::file::ReadFile_85d47c);
NFS_DIAGNOSTIC_CODE(0x0085d47c, nfs::file::ReadFile_85d47c);
NFS_BIND_CODE(0x0085d4ee, nfs::file::SetFilePointer_85d4ee);
NFS_DIAGNOSTIC_CODE(0x0085d4ee, nfs::file::SetFilePointer_85d4ee);
NFS_BIND_CODE(0x0085d506, nfs::file::CreateFileA_85d506);
NFS_DIAGNOSTIC_CODE(0x0085d506, nfs::file::CreateFileA_85d506);
NFS_BIND_CODE(0x0085d50c, nfs::file::SetEndOfFile_85d50c);
NFS_DIAGNOSTIC_CODE(0x0085d50c, nfs::file::SetEndOfFile_85d50c);
NFS_BIND_CODE(0x0085d554, nfs::file::SetEvent_85d554);
NFS_DIAGNOSTIC_CODE(0x0085d554, nfs::file::SetEvent_85d554);
NFS_BIND_CODE(0x0085d566, nfs::file::GetCurrentDirectoryA_85d566);
NFS_DIAGNOSTIC_CODE(0x0085d566, nfs::file::GetCurrentDirectoryA_85d566);
NFS_BIND_CODE(0x0085d56c, nfs::file::MoveFileA_85d56c);
NFS_DIAGNOSTIC_CODE(0x0085d56c, nfs::file::MoveFileA_85d56c);
NFS_BIND_CODE(0x0085d572, nfs::file::GetFileSize_85d572);
NFS_DIAGNOSTIC_CODE(0x0085d572, nfs::file::GetFileSize_85d572);
NFS_BIND_CODE(0x0085d578, nfs::file::GetDiskFreeSpaceExA_85d578);
NFS_DIAGNOSTIC_CODE(0x0085d578, nfs::file::GetDiskFreeSpaceExA_85d578);
NFS_BIND_CODE(0x007c3f6a, nfs::file::FindClose_7c3f6a);
NFS_DIAGNOSTIC_CODE(0x007c3f6a, nfs::file::FindClose_7c3f6a);
NFS_BIND_CODE(0x007c3f70, nfs::file::FindNextFile_7c3f70);
NFS_DIAGNOSTIC_CODE(0x007c3f70, nfs::file::FindNextFile_7c3f70);
NFS_BIND_CODE(0x007c3f76, nfs::file::FindFirstFile_7c3f76);
NFS_DIAGNOSTIC_CODE(0x007c3f76, nfs::file::FindFirstFile_7c3f76);
NFS_BIND_CODE(0x007c3f82, nfs::file::DeleteFile_7c3f82);
NFS_DIAGNOSTIC_CODE(0x007c3f82, nfs::file::DeleteFile_7c3f82);
NFS_BIND_CODE(0x007c3f9a, nfs::file::GetDriveType_7c3f9a);
NFS_DIAGNOSTIC_CODE(0x007c3f9a, nfs::file::GetDriveType_7c3f9a);
NFS_BIND_CODE(0x007c3fa0, nfs::file::GetLogicalDrives_7c3fa0);
NFS_DIAGNOSTIC_CODE(0x007c3fa0, nfs::file::GetLogicalDrives_7c3fa0);
NFS_BIND_CODE(0x007c3fe2, nfs::file::GetLongPathName_7c3fe2);
NFS_DIAGNOSTIC_CODE(0x007c3fe2, nfs::file::GetLongPathName_7c3fe2);
NFS_BIND_CODE(0x007c4006, nfs::file::CreateDirectory_7c4006);
NFS_DIAGNOSTIC_CODE(0x007c4006, nfs::file::CreateDirectory_7c4006);
NFS_BIND_CODE(0x007e87f6, nfs::file::MessageBoxA_7e87f6);
NFS_DIAGNOSTIC_CODE(0x007e87f6, nfs::file::MessageBoxA_7e87f6);
