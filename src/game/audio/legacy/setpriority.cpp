#include "game/thread/system_mutex.h"
#include "game/file/async/operation.h"
#include "core/hook.h"
#include "core/original.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// SetPriority, EA library unit 13.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x007EC1BD / 0x007EC1C8 -- RealSystem::Mutex Lock/Unlock, thiscall
// `ret`; import slots 0x0089009C / 0x008900A0 -- stdcall, one word.
using Mutex79a1d0Fn = void NFS_THISCALL(void* self);

// 0x007ED010 -- entry of a handle, cdecl, one word; 0x007ED713 -- request
// lookup, thiscall `ret 0x8`; 0x007ED884 -- requeue, thiscall `ret`.
using Entry7edb0eFn = void*(int handle);
using Find7edb0eFn = void* NFS_THISCALL(void* self, int handle, int flag);
using Requeue7edb0eFn = int NFS_THISCALL (void* request);

// 0x007EDB0E, 75 bytes. FILESYS_priorityop: finds the handle's entry
// (0x007ED010) and, under its lock at +0x28, its request in the list at
// +0x10 (0x007ED713 with 1); a found request gets the priority byte at
// +0x12 and is requeued (0x007ED884, tail call). Callers drop the answer.
// Cdecl, `ret`.
void SetPriority_7edb0e(int handle, unsigned char priority) {
    unsigned char* const entry = static_cast<unsigned char*>(
        ::nfs::CodeAt<Entry7edb0eFn>(0x007ed010u)(handle));
    if (entry == nullptr) {
        return;
    }
    ::nfs::thread::SystemMutex::Lock(entry + 0x28);
    void* const request =
        ::nfs::CodeAt<Find7edb0eFn>(0x007ed713u)(entry + 0x10, handle, 1);
    ::nfs::thread::SystemMutex::Unlock(entry + 0x28);
    if (request == nullptr) {
        return;
    }
    At<unsigned char>(request, 0x12) = priority;
    static_cast<::nfs::file::FileOperation*>(request)->Enqueue();
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x007edb0e, nfs::audio::SetPriority_7edb0e);
NFS_DIAGNOSTIC_CODE(0x007edb0e, nfs::audio::SetPriority_7edb0e);
