#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
unsigned TakeText_842b10(void* record, char* buffer, int size);
}  // namespace nfs::net



// A text-length relay through the object's own table, next to
// net/taketext.cpp.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// 0x0078D630, 29 bytes. Asks 0x00842B10 (net/taketext.cpp, cdecl, three
// words, answer in eax) about the record at +0x04 with a null buffer and
// size 0, and hands that answer to slot +0x48 of this object's own table
// (object in ecx, one stack word); the slot's eax is the answer.
// thiscall, no stack words, `ret`.
using TakeText78d630Fn = unsigned(void* record, char* buffer, int size);
using Apply78d630Fn = unsigned NFS_THISCALL(void* self, unsigned length);

unsigned NFS_THISCALL ApplyTextLength_78d630(void* self) {
    const unsigned length = ::nfs::Named<TakeText78d630Fn>(&::nfs::net::TakeText_842b10)(
        At<void*>(self, 0x4), nullptr, 0);
    return Slot<Apply78d630Fn>(self, 0x48)(self, length);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0078d630, nfs::net::ApplyTextLength_78d630);
NFS_DIAGNOSTIC_CODE(0x0078d630, nfs::net::ApplyTextLength_78d630);
