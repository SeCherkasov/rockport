#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// DropCallback, EA library unit 23.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00837090, 42 bytes. Drops a stream's callback: when the routine at
// +0x2C is set it is called (cdecl, four words: the stream, 0xA, -0x6C and
// the context at +0x28) and cleared; the status at +0x10 becomes -0x6C
// either way. cdecl, ret.
using Callback837090Fn = void(void* stream, int reason, int status,
                              void* context);

void DropCallback_837090(void* stream) {
    Callback837090Fn* const callback = At<Callback837090Fn*>(stream, 0x2c);
    if (callback != nullptr) {
        callback(stream, 0xa, -0x6c, At<void*>(stream, 0x28));
        At<Callback837090Fn*>(stream, 0x2c) = nullptr;
    }
    At<int>(stream, 0x10) = -0x6c;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00837090, nfs::net::DropCallback_837090);
NFS_DIAGNOSTIC_CODE(0x00837090, nfs::net::DropCallback_837090);
