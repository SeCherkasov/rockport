#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
void NFS_REGPARM3 Unlink_4b2730(void* node, int, void* self);
}  // namespace nfs::audio



// OpenCallback, zEAXSound.obj.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x004B2990, 95 bytes. opencallback: the request is the third cdecl
// argument. The pending file operation at +0x184 is completed
// (FILESYS_completeop64 0x007EDA45, cdecl) and its status kept at +0x17C.
// A non-zero status restarts the stream (0x004BAEC0, cdecl: request, +0x4C);
// otherwise +0x44 is cleared, the node at +0x68 is freed (freerequest
// 0x004B2730: node in eax, request in ecx) and the next request starts
// (0x004B2A30, cdecl) with +0x4C when +0x54 is set and +0x48 otherwise.
using CompleteFn = int(unsigned operation);
using RequestWordFn = void(void* request, unsigned word);
using FreeRequestFn = void NFS_REGPARM3(void* node, int, void* self);
void OpenCallback_4b2990(void*, void*, void* request) {
    const int status =
        ::nfs::CodeAt<CompleteFn>(0x007eda45u)(At<unsigned>(request, 0x184));
    At<int>(request, 0x17c) = status;
    if (status != 0) {
        ::nfs::CodeAt<RequestWordFn>(0x004baec0u)(
            request, At<unsigned>(request, 0x4c));
        return;
    }
    At<int>(request, 0x44) = 0;
    ::nfs::Named<FreeRequestFn>(&::nfs::audio::Unlink_4b2730)(At<void*>(request, 0x68), 0,
                                              request);
    if (At<unsigned>(request, 0x54) != 0) {
        ::nfs::CodeAt<RequestWordFn>(0x004b2a30u)(
            request, At<unsigned>(request, 0x4c));
    } else {
        ::nfs::CodeAt<RequestWordFn>(0x004b2a30u)(
            request, At<unsigned>(request, 0x48));
    }
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004b2990, nfs::audio::OpenCallback_4b2990);
NFS_DIAGNOSTIC_CODE(0x004b2990, nfs::audio::OpenCallback_4b2990);
