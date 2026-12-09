#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
bool NFS_STDCALL LookupAndTag_78b120(void* key, void* record, unsigned char* found_is_five);
void DispatchPeerPacket_79f720(const void* packet, unsigned bytes, unsigned);
}  // namespace nfs::net



// DrainPackets, EA library unit 02.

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

}  // namespace

namespace {// 0x0078B120 -- stdcall, three stack words, `ret 0xc`; ecx is not read.
using Lookup7a0290Fn = bool NFS_STDCALL(void* key, void* record,
                                        unsigned char* tagged);
// 0x0079F720 -- cdecl, three stack words, bare `ret`.
using Dispatch7a0290Fn = void(const void* packet, unsigned bytes,
                              unsigned tagged);
}  // namespace

// 0x007A0290, 137 bytes. With a session at 0x009B4218 whose state +0x88 is
// 3 and key +0x9C set, drains every waiting record for that key
// (0x0078B120 into a 0x218-byte frame buffer) and dispatches its payload
// (+0x8, length the word at +0x4) with the tag byte (0x0079F720).
// cdecl, bare `ret`.
void DrainPackets_7a0290() {
    void* const session = NFS_OBJ(bss_009B4218);
    if (session == nullptr) {
        return;
    }
    if (At<int>(session, 0x88) != 3) {
        return;
    }
    void* const key = At<void*>(session, 0x9c);
    unsigned char tagged = 0;
    if (key == nullptr) {
        return;
    }
    alignas(4) unsigned char record[0x218];
    while (::nfs::Named<Lookup7a0290Fn>(&::nfs::net::LookupAndTag_78b120)(key, record,
                                                      &tagged)) {
        ::nfs::Named<Dispatch7a0290Fn>(&::nfs::net::DispatchPeerPacket_79f720)(
            record + 0x8, At<unsigned short>(record, 0x4), tagged);
    }
}

}  // namespace nfs::net

NFS_BIND_CODE(0x007a0290, nfs::net::DrainPackets_7a0290);
NFS_DIAGNOSTIC_CODE(0x007a0290, nfs::net::DrainPackets_7a0290);
