#include "game/net/sessions/runtime_storage.h"
#include "game/net/sessions/state_publication.h"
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
void Broadcast_79ff50(int , void* packet, int flag);
}  // namespace nfs::net



// PublishCount, EA library unit 02.

namespace nfs::net {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

namespace {
// The 0x40C-byte bit record the writer 0x0078A310 and the broadcaster
// 0x0079FF50 share (see net/telemetry.cpp): payload, write and read
// positions at +0x400/+0x404, an active byte at +0x408.
struct Record7a0060 : ::nfs::net::BitStreamRecord {};
static_assert(sizeof(Record7a0060) == sizeof(::nfs::net::BitStreamRecord));
using Broadcast7a0060Fn = void(int kind, void* record, int flag);
}  // namespace

// 0x007A0060, 137 bytes. Keeps the count at 0x009B4220; a positive count
// goes out as kind 0xC: the window (max(12, 0x009B46D8) clamped by
// 0x009B46DC, less 0x009B46D8, 0x009B46D4 bits wide), then the count in
// 0x20 bits, broadcast with flag 1 (0x0079FF50). cdecl, bare `ret`.
void PublishSessionCount(int count) {
    Global<int>(NFS_AT(networkSessionPumpState)) = count;
    if (count <= 0) {
        return;
    }
    Record7a0060 record;
    record.payload[0] = 0;
    record.field_400 = 0;
    record.field_404 = 0;
    record.field_408 = 1;
    const int floor = NFS_OBJ(bss_009B45A8, .low);
    int chosen = 0xc;
    if (floor > chosen) {
        chosen = floor;
    }
    const int ceiling = NFS_OBJ(bss_009B45A8, .high);
    if (chosen > ceiling) {
        chosen = ceiling;
    }
    ::nfs::net::BitStreamRecord::Write(
        &record, static_cast<unsigned>(chosen - floor),
        NFS_OBJ(bss_009B45A8, .bit_count));
    ::nfs::net::BitStreamRecord::Write(
        &record, static_cast<unsigned>(count), 0x20);
    ::nfs::Named<Broadcast7a0060Fn>(&::nfs::net::Broadcast_79ff50)(0xc, &record, 1);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x007a0060, nfs::net::PublishSessionCount);
NFS_DIAGNOSTIC_CODE(0x007a0060, nfs::net::PublishSessionCount);
