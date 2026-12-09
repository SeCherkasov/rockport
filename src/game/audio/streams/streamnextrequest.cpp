#include "game/thread/system_mutex.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
void restartstream(void* self, int wanted);
}  // namespace nfs::audio



// StartNextRequest, zEAXSound.obj.

// zEAXSound.obj: startnextrequest, the next request of a sound stream.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

using Lock4b2a30Fn = void NFS_THISCALL(void* mutex);
using Restart4b2a30Fn = void(void* stream, int context);
using Open4b2a30Fn = int(const char* name, int mode, int context,
                         void* stream);
using Reopen4b2a30Fn = int(int handle, int context, void* stream);
using Callback4b2a30Fn = void(int handle, unsigned callback);

// The two names compared byte by byte; only equality matters here.
bool SameName4b2a30(const char* left, const char* right) {
    for (;;) {
        const char byte = *left;
        if (byte != *right) {
            return false;
        }
        if (byte == '\0') {
            return true;
        }
        ++left;
        ++right;
    }
}

}  // namespace

// 0x004B2A30, 319 bytes. startnextrequest. Under the stream's mutex (+0x04;
// 0x007EC1BD and 0x007EC1C8, thiscall) the current request +0x6C, when its
// state +0x04 is not 1, is replaced by its successor +0x0C (taken whatever
// its state); with neither, +0x44 is cleared and nothing more is done.
// The taken request gets the stream's +0x60 at +0x124 and state 2, and
// +0x60 is copied to +0x64 after the unlock. A request of kind +0x10 == 1
// zeroes +0x180 and restarts the stream (0x004BAEC0, cdecl); any other one
// puts its +0x11C at +0x180 and, when its name +0x14 is the stream's name
// +0x78, restarts it too. A new name is copied in, and the file is opened
// by name (0x007EE03A) or, with a handle at +0x17C, through 0x007EDB59;
// the answer goes to +0x184 and, when not null, gets its callback
// (0x004B2990 or 0x004B29F0) through a tail jump to 0x007EDABB, whose
// answer no caller reads. cdecl, two stack words, bare `ret`.
void StartNextRequest_4b2a30(unsigned char* stream, int context) {
    unsigned char* const mutex = stream + 0x4;
    ::nfs::thread::SystemMutex::Lock(mutex);
    bool none = true;
    unsigned char* request = At<unsigned char*>(stream, 0x6c);
    if (request != nullptr) {
        if (At<int>(request, 0x4) != 1) {
            request = At<unsigned char*>(request, 0xc);
            if (request != nullptr) {
                At<unsigned char*>(stream, 0x6c) = request;
            }
        }
    }
    if (request != nullptr) {
        request = At<unsigned char*>(stream, 0x6c);
        none = false;
        At<unsigned>(request, 0x124) = At<unsigned>(stream, 0x60);
        At<int>(request, 0x4) = 2;
    } else {
        At<unsigned>(stream, 0x44) = 0;
    }
    ::nfs::thread::SystemMutex::Unlock(mutex);
    if (none) {
        return;
    }
    At<unsigned>(stream, 0x64) = At<unsigned>(stream, 0x60);
    if (At<int>(request, 0x10) == 1) {
        At<unsigned>(stream, 0x180) = 0;
        ::nfs::Named<Restart4b2a30Fn>(&::nfs::audio::restartstream)(stream, context);
        return;
    }
    At<unsigned>(stream, 0x180) = At<unsigned>(request, 0x11c);
    char* const name = reinterpret_cast<char*>(stream + 0x78);
    const char* const wanted = reinterpret_cast<const char*>(request + 0x14);
    if (SameName4b2a30(wanted, name)) {
        ::nfs::Named<Restart4b2a30Fn>(&::nfs::audio::restartstream)(stream, context);
        return;
    }
    ::nfs::CopyText(name, wanted);
    const int current = At<int>(stream, 0x17c);
    if (current == 0) {
        const int handle =
            ::nfs::CodeAt<Open4b2a30Fn>(0x007ee03au)(name, 1, context, stream);
        At<int>(stream, 0x184) = handle;
        if (handle != 0) {
            ::nfs::CodeAt<Callback4b2a30Fn>(0x007edabbu)(handle,
                CodeAddress(0x004b2990u));
        }
        return;
    }
    const int handle =
        ::nfs::CodeAt<Reopen4b2a30Fn>(0x007edb59u)(current, context, stream);
    At<int>(stream, 0x184) = handle;
    if (handle != 0) {
        ::nfs::CodeAt<Callback4b2a30Fn>(0x007edabbu)(handle,
                                                     CodeAddress(0x004b29f0u));
    }
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004b2a30, nfs::audio::StartNextRequest_4b2a30);
NFS_DIAGNOSTIC_CODE(0x004b2a30, nfs::audio::StartNextRequest_4b2a30);
