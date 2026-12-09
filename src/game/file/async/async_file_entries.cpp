#include "game/file/async/async_file.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

namespace nfs::file {
namespace {
unsigned AppendEntry(void* record, void* queue) {
    return static_cast<AsyncFileRequestQueue*>(queue)->Append(static_cast<AsyncFileRequest*>(record));
}
void* PopEntry(void* queue) { return static_cast<AsyncFileRequestQueue*>(queue)->Pop(); }
int ReleaseEntry(void* record) { return static_cast<int>(static_cast<AsyncFileRequest*>(record)->Release()); }
int FinishEntry(void* record) { return static_cast<int>(static_cast<AsyncFileRequest*>(record)->Finish()); }
}
// Register-only legacy inputs remain at the address entries, outside the owner.
NFS_TAKE_ESI_EDI_CDECL(0, Append_862254, (), AppendEntry)
NFS_TAKE_ESI_CDECL_R(0, void*, TakeFreeRecord_86227f,
    ([[maybe_unused]] void* queue), PopEntry)
NFS_TAKE_EAX_CDECL_R(0, int, Release_862307, (), ReleaseEntry)
NFS_TAKE_ESI_CDECL_R(0, int, Finish_86233d, (), FinishEntry)
unsigned NFS_THISCALL Stamp_8622aa(unsigned* record) {
    return reinterpret_cast<AsyncFileRequest*>(record)->Stamp();
}
void* RecordFor_8622cc(int ticket) { return AsyncFileService::Find(ticket); }
int Complete_862390(void*, void*, void* record) {
    return static_cast<int>(static_cast<AsyncFileRequest*>(record)->Closed());
}
int OpenedForRead_86252f(void*, void*, void* record) {
    return static_cast<int>(static_cast<AsyncFileRequest*>(record)->Opened());
}
int ContinueRead_8625cd(void*, void*, void* record) {
    return static_cast<int>(static_cast<AsyncFileRequest*>(record)->ContinueRead());
}
__attribute__((naked)) void SetCallback_86287e(int, AsyncFileRequest::ClientCompletion*) {
    // Installation and inline delivery use the actual incoming argument words.
    asm volatile(".cfi_def_cfa %%esp,4\n\tlea 4(%%esp),%%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tlea 4(%%esp),%%esp\n\t"
                 ".cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&AsyncFileService::SetCallbackBorrowed) : "memory");
}
__attribute__((naked)) int TakeResult_862905(int, int*, unsigned*) {
    // The first store can alias the original bytes-output argument word.
    asm volatile(".cfi_def_cfa %%esp,4\n\tlea 4(%%esp),%%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tlea 4(%%esp),%%esp\n\t"
                 ".cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&AsyncFileService::TakeResultBorrowed) : "memory");
}
void CreatePool_862640(int count, unsigned flags) { AsyncFileService::CreatePool(count, flags); }
void Shutdown_862a25() { AsyncFileService::Shutdown(); }
}  // namespace nfs::file

NFS_BIND_CODE(0x00862254, nfs::file::Append_862254);
NFS_DIAGNOSTIC_CODE(0x00862254, nfs::file::Append_862254);
NFS_BIND_CODE(0x0086227f, nfs::file::TakeFreeRecord_86227f);
NFS_DIAGNOSTIC_CODE(0x0086227f, nfs::file::TakeFreeRecord_86227f);
NFS_BIND_CODE(0x008622aa, nfs::file::Stamp_8622aa);
NFS_DIAGNOSTIC_CODE(0x008622aa, nfs::file::Stamp_8622aa);
NFS_BIND_CODE(0x008622cc, nfs::file::RecordFor_8622cc);
NFS_DIAGNOSTIC_CODE(0x008622cc, nfs::file::RecordFor_8622cc);
NFS_BIND_CODE(0x00862307, nfs::file::Release_862307);
NFS_DIAGNOSTIC_CODE(0x00862307, nfs::file::Release_862307);
NFS_BIND_CODE(0x0086233d, nfs::file::Finish_86233d);
NFS_DIAGNOSTIC_CODE(0x0086233d, nfs::file::Finish_86233d);
NFS_BIND_CODE(0x00862390, nfs::file::Complete_862390);
NFS_DIAGNOSTIC_CODE(0x00862390, nfs::file::Complete_862390);
NFS_BIND_CODE(0x0086252f, nfs::file::OpenedForRead_86252f);
NFS_DIAGNOSTIC_CODE(0x0086252f, nfs::file::OpenedForRead_86252f);
NFS_BIND_CODE(0x008625cd, nfs::file::ContinueRead_8625cd);
NFS_DIAGNOSTIC_CODE(0x008625cd, nfs::file::ContinueRead_8625cd);
NFS_BIND_CODE(0x0086287e, nfs::file::SetCallback_86287e);
NFS_DIAGNOSTIC_CODE(0x0086287e, nfs::file::SetCallback_86287e);
NFS_BIND_CODE(0x00862905, nfs::file::TakeResult_862905);
NFS_DIAGNOSTIC_CODE(0x00862905, nfs::file::TakeResult_862905);
NFS_BIND_CODE(0x00862640, nfs::file::CreatePool_862640);
NFS_DIAGNOSTIC_CODE(0x00862640, nfs::file::CreatePool_862640);
NFS_BIND_CODE(0x00862a25, nfs::file::Shutdown_862a25);
NFS_DIAGNOSTIC_CODE(0x00862a25, nfs::file::Shutdown_862a25);
