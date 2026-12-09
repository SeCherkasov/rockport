#include "game/audio/streams/stream_request_lifecycle.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/x87.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
void* Advance_4b3030(void* handle);
void* CreateStreamManager_4b2ba0(int count, int buffers, int channels, void* block, int size);
}  // namespace nfs::audio



// HasAllChunks, zEAXSound.obj.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x004CA4B0, 278 bytes. Opens a stream over a 0x4000-byte stack buffer
// (0x004B2BA0, cdecl: 2, 1, 1, buffer, 0x4000), binds it to the first two
// arguments with the tag 'SCEl' (0x004B2ED0, cdecl) and pulls chunks
// (0x004B3030, cdecl) until the stream's head is 'STRM' with +0x44 clear
// and its own +0x8 clear. Each chunk's tag marks one of 'SCHl', 'SCEl',
// 'SCCl', 'SCDl' (unsigned compares at 0x004CA515) and the chunk is
// released (0x004BB220, cdecl). A last tag of 'SCEl' marks a fifth flag;
// the stream is closed (0x004C7F30, cdecl) and the answer is all five
// flags. The third argument is never read. The frame is the original's
// `mov eax,0x4004; call 0x7C94B0`. Stdcall, `ret 0xc`.
using Scan4ca4b0CreateFn = void*(int, int, int, void*, int);
using Scan4ca4b0BindFn = void*(void*, int, int, int);
using Scan4ca4b0GetFn = void*(void* stream);
using Scan4ca4b0CloseFn = void(void* stream);

bool NFS_STDCALL HasAllChunks_4ca4b0(int first, int second, int unused) {
    (void)unused;
    unsigned char buffer[0x4000];
    void* const stream = ::nfs::Named<Scan4ca4b0CreateFn>(&::nfs::audio::CreateStreamManager_4b2ba0)(
        2, 1, 1, buffer, 0x4000);
    bool header = false;
    bool events = false;
    bool curves = false;
    bool data = false;
    bool last = false;
    ::nfs::CodeAt<Scan4ca4b0BindFn>(0x004b2ed0u)(stream, first, second,
                                                0x6c454353);
    unsigned tag = 0u;
    for (;;) {
        void* const chunk = ::nfs::Named<Scan4ca4b0GetFn>(&::nfs::audio::Advance_4b3030)(
            stream);
        if (chunk != nullptr) {
            tag = *static_cast<unsigned*>(chunk);
            if (tag > 0x6c454353u) {
                if (tag == 0x6c484353u) {
                    header = true;
                }
            } else if (tag == 0x6c454353u) {
                events = true;
            } else if (tag == 0x6c434353u) {
                curves = true;
            } else if (tag == 0x6c444353u) {
                data = true;
            }
            StreamRequestLifecycle::ReleaseBlock(stream, static_cast<unsigned*>(chunk));
        }
        if (stream == nullptr) {
            continue;
        }
        void* const head = *static_cast<void**>(stream);
        if (At<unsigned>(head, 0x0) != 0x4d525453u) {
            continue;
        }
        if (At<int>(head, 0x44) != 0) {
            continue;
        }
        if (At<int>(stream, 0x8) != 0) {
            continue;
        }
        break;
    }
    if (tag == 0x6c454353u) {
        last = true;
    }
    ::nfs::CodeAt<Scan4ca4b0CloseFn>(0x004c7f30u)(stream);
    return header && curves && data && events && last;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004ca4b0, nfs::audio::HasAllChunks_4ca4b0);
NFS_DIAGNOSTIC_CODE(0x004ca4b0, nfs::audio::HasAllChunks_4ca4b0);
