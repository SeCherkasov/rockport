#include "core/hook.h"
#include "core/original.h"
#include "game/net/legacy/cwebofferug2.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
void StartRequest_842e20(void* context);
}  // namespace nfs::net
namespace nfs::sweep49 {
void ReadWait_8436e0(void* parser, void* out);
}  // namespace nfs::sweep49



// Three of the five tag handlers Dispatch_791700 (net/lib00helpers.cpp)
// hands a message to -- 'altr', 'prom' and 'http'; 'card' and 'news' are
// Refresh_78d330 and Refresh_78d3c0 in net/construct.cpp. Each
// reads the parser at +0x4 into a local form with its reader from
// net/beginthenstate.cpp, hands the form to one slot of its own table and
// sets the byte at +0xF0.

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

// The readers, cdecl, two words: the parser and the form they clear and
// fill (ReadMessage_8437b0 clears 0x518 bytes, ReadOffer_843dd0 0x600,
// ReadWait_8436e0 0x471).
using ReadForm78d2b0Fn = void(void* parser, void* form);
// The slots, thiscall with the form as the one word (the esp balance after
// the call shows the slot pops it).
using DeliverForm78d2b0Fn = void NFS_THISCALL(void* self, void* form);

// 0x0078D2B0 ('altr': ReadMessage 0x008437B0, 0x518 bytes, slot +0x4) and
// 0x0078D2F0 ('prom': ReadOffer 0x00843DD0, 0x600 bytes, slot +0x8), 53
// bytes each. Thiscall, bare `ret`.
template <unsigned Bytes, unsigned Reader, unsigned SlotOffset>
void NFS_THISCALL DeliverForm(void* self) {
    auto* const obj = static_cast<CWebOfferUG2*>(self);
    alignas(4) unsigned char form[Bytes];
    ::nfs::CodeAt<ReadForm78d2b0Fn>(Reader)(At<void*>(self, 0x4), form);
    Slot<DeliverForm78d2b0Fn>(self, SlotOffset)(self, form);
    obj->field_f0 = 1;
}

// 0x00842E20, cdecl, one word: starts the request an "http" reply asks for.
using Start78d370Fn = void(void* parser);

// 0x0078D370, 65 bytes. 'http': the waiting form (ReadWait 0x008436E0 into
// a 0x474-byte local, of which it clears 0x471) goes to slot +0x10, then
// the request is started on the parser (0x00842E20) before the byte at
// +0xF0 is set. Thiscall, bare `ret`.
void NFS_THISCALL DeliverHttp_78d370(void* self) {
    auto* const obj = static_cast<CWebOfferUG2*>(self);
    alignas(4) unsigned char form[0x474];
    ::nfs::Named<ReadForm78d2b0Fn>(&::nfs::sweep49::ReadWait_8436e0)(At<void*>(self, 0x4), form);
    Slot<DeliverForm78d2b0Fn>(self, 0x10)(self, form);
    ::nfs::Named<Start78d370Fn>(&::nfs::net::StartRequest_842e20)(At<void*>(self, 0x4));
    obj->field_f0 = 1;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0078D2B0, nfs::net::DeliverForm<0x518u, 0x008437b0u, 0x4u>);
NFS_DIAGNOSTIC_CODE(0x0078D2B0, nfs::net::DeliverForm<0x518u, 0x008437b0u, 0x4u>);
NFS_BIND_CODE(0x0078D2F0, nfs::net::DeliverForm<0x600u, 0x00843dd0u, 0x8u>);
NFS_DIAGNOSTIC_CODE(0x0078D2F0, nfs::net::DeliverForm<0x600u, 0x00843dd0u, 0x8u>);
NFS_BIND_CODE(0x0078D370, nfs::net::DeliverHttp_78d370);
NFS_DIAGNOSTIC_CODE(0x0078D370, nfs::net::DeliverHttp_78d370);
