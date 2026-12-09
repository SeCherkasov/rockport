#include "game/thread/system_mutex.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/audio/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// Belongs next to audio/requestqueue.cpp (queuerequest, 0x004B26B0): the
// other end of the same free list of sound-stream read requests.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x004B2650, 92 bytes (getfreerequest). The stream arrives in edi. Under
// the stream's lock at +0x04 (0x007EC1BD / 0x007EC1C8, thiscall) takes the
// head of its free list at +0x74; an empty list answers null. Otherwise the
// head's successor (+0x0C) becomes the new head, the serial at 0x00911F54
// steps by 0x100 (and starts again at 0x100 when it wraps to zero, `jne`
// on the flags of the `add`), and the request's first word keeps its low
// byte under the new serial. cdecl, bare `ret`, the request in eax.
using Lock4b2650Fn = void NFS_THISCALL(void* mutex);

void* TakeBody_4b2650(unsigned char* stream) {
    void* const mutex = stream + 0x4;
    ::nfs::thread::SystemMutex::Lock(mutex);
    void* const request = At<void*>(stream, 0x74);
    if (request == nullptr) {
        ::nfs::thread::SystemMutex::Unlock(mutex);
        return request;
    }
    At<void*>(stream, 0x74) = At<void*>(request, 0xc);
    const unsigned serial = NFS_OBJ(bss_00911F54) + 0x100u;
    NFS_OBJ(bss_00911F54) = serial;
    if (serial == 0) {
        NFS_OBJ(bss_00911F54) = 0x100u;
    }
    At<unsigned>(request, 0x0) =
        (At<unsigned>(request, 0x0) & 0xffu) | NFS_OBJ(bss_00911F54);
    ::nfs::thread::SystemMutex::Unlock(mutex);
    return request;
}

NFS_TAKE_EDI_CDECL_R(0, void*, TakeFreeRequest_4b2650,
                     ([[maybe_unused]] unsigned char* stream),
                     TakeBody_4b2650)

}  // namespace nfs::audio

NFS_BIND_CODE(0x004b2650, nfs::audio::TakeFreeRequest_4b2650);
NFS_DIAGNOSTIC_CODE(0x004b2650, nfs::audio::TakeFreeRequest_4b2650);
