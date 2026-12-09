#include "game/time/published_clock_ticks.h"
#include "game/net/legacy/bitstreamrecord.h"
#include "game/net/legacy/onlinemanager.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
int NFS_THISCALL CodeOf_78a700(void* self, float value);
unsigned AnyPending_78eba0();
void Publish_7a10b0(void* payload);
}  // namespace nfs::net



// SendClock, zWorld.obj.

namespace nfs::world {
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

// 0x00735EF0, 120 bytes. When the byte +0x68 is set, builds a 0x40C-byte
// bit packet on the stack (reset 0x0078F8A0), writes that byte in 8 bits
// (0x0078A310), then the code of the clock -- the int at 0x00925AE8 times
// the float at 0x00890984, rounded to a float (`fstp` at 0x00735F32) --
// quantised by the ranges at +0x8B4 (0x0078A700) in as many bits as the
// word +0x9E0 says; the word is pushed first at 0x00735F2B and is the
// SECOND argument of the write. When anything is pending (0x0078EBA0) the
// packet is sent (0x007A10B0, cdecl). Thiscall, bare `ret`.
using Send735ef0CodeFn = int NFS_THISCALL(void* self, float value);
using Send735ef0PendingFn = unsigned();
using Send735ef0SendFn = void(void* packet);

void NFS_THISCALL SendClock_735ef0(void* self) {
    if (static_cast<::nfs::net::OnlineManager*>(self)->field_68 == 0) {
        return;
    }
    alignas(4) unsigned char packet[0x40c];
    ::nfs::net::BitStreamRecord::Reset(packet);
    ::nfs::net::BitStreamRecord::Write(
        packet, static_cast<::nfs::net::OnlineManager*>(self)->field_68, 8);
    const int count = At<int>(self, 0x9e0);
    volatile float clock = static_cast<float>(
        static_cast<long double>(NFS_OBJ(publishedWorldClockTicks)) *
        NFS_OBJ(sharedQuarterMillisecond));
    const int code = ::nfs::Named<Send735ef0CodeFn>(&::nfs::net::CodeOf_78a700)(
        static_cast<unsigned char*>(self) + 0x8b4, clock);
    ::nfs::net::BitStreamRecord::Write(
        packet, static_cast<unsigned>(code), count);
    if ((::nfs::Named<Send735ef0PendingFn>(&::nfs::net::AnyPending_78eba0)() & 0xffu) != 0) {
        ::nfs::Named<Send735ef0SendFn>(&::nfs::net::Publish_7a10b0)(packet);
    }
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00735ef0, nfs::world::SendClock_735ef0);
NFS_DIAGNOSTIC_CODE(0x00735ef0, nfs::world::SendClock_735ef0);
