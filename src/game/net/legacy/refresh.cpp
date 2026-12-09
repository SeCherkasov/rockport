#include "game/net/parameters/parameter_lookup.h"
#include "platform/clock.h"
#include "platform/window.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "platform/win32/strmtrap.h"
#include "game/net/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::str {
int ParseInt(const char* text, int fallback);
}  // namespace nfs::str



namespace nfs::net {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// A string that lives in the image, named by its address as the original
// pushes it.
const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

// Five words the caller passes by value to 0x008471F0 and whose address
// the original hands on (`lea eax,[esp+0x14]` at 0x00847238).
struct Reply8471f0 {
    unsigned words[5];
};

}  // namespace

// 0x0083F560, 110 bytes. Refresh a link's cached status: call the flat
// table slot +0x28 of the object at +0x0 (object as first argument) into
// +0x24 until +0x28 stops changing across a call, then read the state
// from slot +0x24: +0x78 = state 2, +0x79 = state 2 or 3; copy the object's
// +0x64..+0x6C into +0x68..+0x70. Answers the address of +0x24 (0x0083F5C9).
// cdecl, `ret`.
void* Refresh_83f560(void* link) {
    using PollFn = int(void*);
    using StateFn = int(void*);

    unsigned before;
    do {
        before = At<unsigned>(link, 0x28);
        void* const object = At<void*>(link, 0);
        At<int>(link, 0x24) = At<PollFn*>(object, 0x28)(object);
    } while (At<unsigned>(link, 0x28) != before);

    void* const object = At<void*>(link, 0);
    const int state = At<StateFn*>(object, 0x24)(object);
    At<unsigned char>(link, 0x78) = state == 2 ? 1 : 0;
    At<unsigned char>(link, 0x79) = (state == 2 || state == 3) ? 1 : 0;
    void* const table = At<void*>(link, 0);
    At<unsigned>(link, 0x68) = At<unsigned>(table, 0x64);
    At<unsigned>(link, 0x6c) = At<unsigned>(table, 0x68);
    At<unsigned>(link, 0x70) = At<unsigned>(table, 0x6c);
    return static_cast<unsigned char*>(link) + 0x24;
}

// 0x008471F0, 110 bytes. Complete a pending request: the record `index` at
// +0x914 + index*0x14 holds an id, a context (+0x91C) and a handler
// (+0x920). With a handler present and the "ID" field of `fields`
// (0x0083A670, then 0x0083ABC0 with fallback 0) equal to the id, call the
// handler (owner, &reply, context) and clear the handler and +0x918. The
// reply is five words passed by value, handed on by address. cdecl, `ret`.
void Complete_8471f0(void* owner, Reply8471f0 reply, char* fields,
                     int index) {
    using NumberFn = int(const char*, int);
    using HandlerFn = void(void*, Reply8471f0*, unsigned);

    unsigned char* const record =
        static_cast<unsigned char*>(owner) + index * 0x14;
    if (At<HandlerFn*>(record, 0x920) == nullptr) {
        return;
    }
    char* const id =
        const_cast<char*>(::nfs::net::ParameterLookup::Find(reinterpret_cast<const char*>(fields), Text(NFS_AT(rdata_008C6CE4, 0x10))));
    if (::nfs::Named<NumberFn>(&::nfs::str::ParseInt)(id, 0) !=
        At<int>(record, 0x914)) {
        return;
    }
    At<HandlerFn*>(record, 0x920)(owner, &reply, At<unsigned>(record, 0x91c));
    At<unsigned>(record, 0x920) = 0;
    At<unsigned>(record, 0x918) = 0;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0083f560, nfs::net::Refresh_83f560);
NFS_DIAGNOSTIC_CODE(0x0083f560, nfs::net::Refresh_83f560);
NFS_BIND_CODE(0x008471f0, nfs::net::Complete_8471f0);
NFS_DIAGNOSTIC_CODE(0x008471f0, nfs::net::Complete_8471f0);
