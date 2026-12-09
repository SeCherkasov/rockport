#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/net/sessions/online_manager_storage.h"
#include "game/containers/static_ring_cleanup.h"
#include "game/time/clock.h"
#include "game/runtime/exit_registry.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/net/legacy/bitstreamrecord.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
int TakeFragment_792300(void* wire, void* list);
unsigned PollTimers_78ea20();
void PackQueuedBitBlocks_794420(void* writer, void* list);
void Publish_7921d0(int , void* record, int extra);
}  // namespace nfs::net
namespace nfs::world {
void NFS_THISCALL Dispatch_758e90(void* self, void* stream);
}  // namespace nfs::world



// PostStream, ReceiveFragment, SendRound, SendTicker, EA library unit 01.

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

// 0x0045CE40 bGetTicker: cdecl, no words.

// The 0x40C-byte packet the stream writer fills: 0x400 bytes of payload,
// write and read positions, an active flag.
struct Packet_792230 : ::nfs::net::BitStreamRecord {};
static_assert(sizeof(Packet_792230) == sizeof(::nfs::net::BitStreamRecord));

using Publish792230Fn = void(int kind, void* packet, int flag);

void OpenPacket_793be0(Packet_792230* packet) {
    packet->payload[0] = 0u;
    packet->field_400 = 0;
    packet->field_404 = 0;
    packet->field_408 = 1u;
}

// The message id: `kind` clamped to [[0x009B46D8], [0x009B46DC]], less the
// floor, in [0x009B46D4] bits (0x0078A310).
[[gnu::always_inline]] inline void PutKind_793be0(Packet_792230* packet,
                                                  int kind) {
    const int floor = NFS_OBJ(bss_009B45A8, .low);
    int chosen = kind;
    if (floor > chosen) {
        chosen = floor;
    }
    const int ceiling = NFS_OBJ(bss_009B45A8, .high);
    if (chosen > ceiling) {
        chosen = ceiling;
    }
    ::nfs::net::BitStreamRecord::Write(
        packet, static_cast<unsigned>(chosen - floor),
        NFS_OBJ(bss_009B45A8, .bit_count));
}

// 0x0078EA20: cdecl, no words -- the current round, zero for none.
using Round793be0Fn = unsigned();
// 0x00732F60: thiscall, `ret 0x8` -- writes a value through its field
// descriptor.
using PutField793be0Fn = void NFS_THISCALL(void* packet, unsigned value,
                                           void* descriptor);
// 0x007552A0: thiscall, `ret 0xc`.
using Report793be0Fn = void NFS_THISCALL(void* self, int slot,
                                         void* packet, unsigned round);

// 0x00793BE0, 244 bytes. When the session at 0x009B4218 is in state 3
// (+0x88), our slot 0x00905DDC is not negative, both 0x009B41FC and
// 0x009B420C are at least 6, a round is running (0x0078EA20) and the racer
// table 0x009B0FA8 has our slot: builds a packet of 2 (0x009B45A8), the
// slot (0x009B42D8) and the round's low four bits (0x009B4440), lets the
// online manager 0x009B0FA0 note it (0x007552A0) and publishes it as kind
// 2 (0x007921D0, flag 0). Cdecl, bare `ret`.
void SendRound_793be0() {
    void* const session = NFS_OBJ(bss_009B4218);
    if (session == nullptr || At<int>(session, 0x88) != 3) {
        return;
    }
    const unsigned round = ::nfs::Named<Round793be0Fn>(&::nfs::net::PollTimers_78ea20)();
    const int slot = Global<int>(NFS_AT(data_00905DDC));
    if (slot < 0 || static_cast<unsigned>(slot) >= 4u ||
        Global<int>(NFS_AT(bss_009B41FC)) < 6 ||
        Global<int>(NFS_AT(bss_009B420C)) < 6 || round == 0u ||
        Global<void*>(NFS_ADDR(NFS_OBJ(onlineManagerStorage, .field_08[0])) +
                      static_cast<unsigned>(slot) * 4u) ==
            nullptr) {
        return;
    }
    Packet_792230 packet;
    OpenPacket_793be0(&packet);
    ::nfs::CodeAt<PutField793be0Fn>(0x00732f60u)(
        &packet, 2u, reinterpret_cast<void*>(NFS_AT(bss_009B45A8)));
    ::nfs::CodeAt<PutField793be0Fn>(0x00732f60u)(
        &packet, static_cast<unsigned>(slot),
        reinterpret_cast<void*>(NFS_AT(bss_009B42D8)));
    ::nfs::CodeAt<PutField793be0Fn>(0x00732f60u)(
        &packet, round & 0xfu, reinterpret_cast<void*>(NFS_AT(bss_009B4440)));
    ::nfs::CodeAt<Report793be0Fn>(0x007552a0u)(
        reinterpret_cast<void*>(NFS_AT(onlineManagerStorage)), slot, &packet, round);
    ::nfs::Named<Publish792230Fn>(&::nfs::net::Publish_7921d0)(2, &packet, 0);
}

// 0x00793D10, 147 bytes. With 0x009B41FC positive and 0x009B420C equal to
// 6, publishes kind 15 carrying bGetTicker in 32 bits (0x007921D0, flag
// 0). Cdecl, bare `ret`.
void SendTicker_793d10() {
    if (Global<int>(NFS_AT(bss_009B41FC)) <= 0 || Global<int>(NFS_AT(bss_009B420C)) != 6) {
        return;
    }
    Packet_792230 packet;
    OpenPacket_793be0(&packet);
    PutKind_793be0(&packet, 0xf);
    ::nfs::net::BitStreamRecord::Write(
        &packet, ::nfs::time::ReadTicker(), 0x20);
    ::nfs::Named<Publish792230Fn>(&::nfs::net::Publish_7921d0)(0xf, &packet, 0);
}

// 0x00794020, 208 bytes. Puts a whole bit stream back on the wire as kind
// 13: the id, then ceil(bits * [0x00890F14]) payload bytes of eight bits.
// The ceiling is the original's: _ftol of the wide product, compared with
// the product rounded to float (`fst` at 0x0079408F); `test ah,0x5` + `jp`
// at 0x007940A9 adds [0x0089096C] only when the truncation is below
// (unordered skips), then _ftol again. Publishes with flag 1. Cdecl, bare
// `ret`.
void PostStream_794020(unsigned char* stream) {
    Packet_792230 packet;
    OpenPacket_793be0(&packet);
    PutKind_793be0(&packet, 0xd);
    const long double product =
        static_cast<long double>(reinterpret_cast<const ::nfs::net::BitStreamRecord*>(stream)->field_400) *
        static_cast<long double>(Global<const float>(NFS_AT(earlySharedFloatOneEighth)));
    volatile float slot = product;
    const float rounded = slot;
    long double whole = ::nfs::math::IntegerConversion::ToInt32(product);
    if (whole < static_cast<long double>(rounded)) {
        whole += static_cast<long double>(Global<const float>(NFS_AT(sharedUnitAndBaseInterface)));
    }
    const int count = ::nfs::math::IntegerConversion::ToInt32(whole);
    for (int index = 0; index < count; ++index) {
        ::nfs::net::BitStreamRecord::Write(&packet, stream[index],
            8);
    }
    ::nfs::Named<Publish792230Fn>(&::nfs::net::Publish_7921d0)(0xd, &packet, 1);
}

// 0x00792300: cdecl, two words -- takes one fragment onto the list,
// answers 1 when the message is whole.
using Take797450Fn = int(void* wire, void* list);
// 0x00794420: cdecl, two words -- joins the fragments into a packet.
using Join797450Fn = void(void* packet, void* list);
// 0x00758E90: thiscall, `ret 0x4`.
using Deliver797450Fn = void NFS_THISCALL(void* self, void* packet);

// 0x00797450, 149 bytes. On first use makes the fragment list at
// 0x009B5AA0 empty (guard bit 0 of 0x009B5AA8, destructor 0x0088F050
// through atexit); takes the fragment (0x00792300) and, when its answer's
// low byte is 1, joins the list into a fresh packet (0x00794420) and
// delivers it to the online manager 0x009B0FA0 (0x00758E90). Cdecl, bare
// `ret`.
void ReceiveFragment_797450(void* wire) {
    void* const list = reinterpret_cast<void*>(NFS_AT(bss_009B5AA0));
    if ((Global<unsigned char>(NFS_AT(bss_009B5AA8)) & 1u) == 0u) {
        Global<unsigned>(NFS_AT(bss_009B5AA8)) = Global<unsigned>(NFS_AT(bss_009B5AA8)) | 1u;
        Global<void*>(NFS_AT(bss_009B5AA0)) = list;
        Global<void*>(NFS_AT(bss_009B5AA4)) = list;
        ::nfs::runtime::ExitRegistry::RegisterAtExit(
            [] { containers::ClearRuntimeStaticRing(NFS_AT(bss_009B5AA0)); });
    }
    if (static_cast<unsigned char>(
            ::nfs::Named<Take797450Fn>(&::nfs::net::TakeFragment_792300)(wire, list)) != 1u) {
        return;
    }
    Packet_792230 packet;
    OpenPacket_793be0(&packet);
    ::nfs::Named<Join797450Fn>(&::nfs::net::PackQueuedBitBlocks_794420)(&packet, list);
    ::nfs::Named<Deliver797450Fn>(&::nfs::world::Dispatch_758e90)(
        reinterpret_cast<void*>(NFS_AT(onlineManagerStorage)), &packet);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00793be0, nfs::net::SendRound_793be0);
NFS_DIAGNOSTIC_CODE(0x00793be0, nfs::net::SendRound_793be0);
NFS_BIND_CODE(0x00793d10, nfs::net::SendTicker_793d10);
NFS_DIAGNOSTIC_CODE(0x00793d10, nfs::net::SendTicker_793d10);
NFS_BIND_CODE(0x00794020, nfs::net::PostStream_794020);
NFS_DIAGNOSTIC_CODE(0x00794020, nfs::net::PostStream_794020);
NFS_BIND_CODE(0x00797450, nfs::net::ReceiveFragment_797450);
NFS_DIAGNOSTIC_CODE(0x00797450, nfs::net::ReceiveFragment_797450);
