#include "game/net/legacy/bitstreamrecord.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
void Broadcast_79ff50(int , void* packet, int flag);
}  // namespace nfs::net



// PublishSequenced, EA library unit 02.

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

namespace {
// The 0x40C-byte bit record the writer 0x0078A310 and the broadcaster
// 0x0079FF50 share (see net/telemetry.cpp): payload, write and read
// positions at +0x400/+0x404, an active byte at +0x408.
struct Record7a0060 : ::nfs::net::BitStreamRecord {};
static_assert(sizeof(Record7a0060) == sizeof(::nfs::net::BitStreamRecord));
using Broadcast7a0060Fn = void(int kind, void* record, int flag);
}  // namespace

namespace {
// Opens a record and writes the window every publisher starts with:
// max(mark, 0x009B46D8) clamped by 0x009B46DC, less 0x009B46D8, in
// 0x009B46D4 bits (see net/telemetry.cpp).
inline void OpenWindow7a0890(Record7a0060* record, int mark) {
    record->payload[0] = 0;
    record->field_400 = 0;
    record->field_404 = 0;
    record->field_408 = 1;
    const int floor = NFS_OBJ(bss_009B45A8, .low);
    int chosen = mark;
    if (floor > chosen) {
        chosen = floor;
    }
    const int ceiling = NFS_OBJ(bss_009B45A8, .high);
    if (chosen > ceiling) {
        chosen = ceiling;
    }
    ::nfs::net::BitStreamRecord::Write(
        record, static_cast<unsigned>(chosen - floor),
        NFS_OBJ(bss_009B45A8, .bit_count));
}

// `ceil(bits / 8)` the way the original spells it: 0.125 at 0x00890F14,
// `_ftol` (0x007C4B80), `test ah,0x5; jp` stepping by 1.0 only when the
// truncation is strictly below, `_ftol` again. The same spelling as
// CeilBytes in net/streamfragments.cpp; the product is exact.
inline int CeilBytes7a0b50(int bits) {
    const float scaled = static_cast<float>(bits) * 0.125f;
    int whole = static_cast<int>(scaled);
    if (static_cast<float>(whole) < scaled) {
        ++whole;
    }
    return whole;
}

// The payload of a 0x40C-byte record, byte by byte, eight bits each.
inline void PutPayload7a0b50(Record7a0060* record, void* payload) {
    const int whole = CeilBytes7a0b50(reinterpret_cast<const ::nfs::net::BitStreamRecord*>(payload)->field_400);
    for (int index = 0; index < whole; ++index) {
        ::nfs::net::BitStreamRecord::Write(
            record, static_cast<unsigned char*>(payload)[index], 8);
    }
}
}  // namespace

// 0x007A0C20, 229 bytes. Kind 6: the window, the sequence 0x009B4228
// stepped by one and written in 0x20 bits, then the payload as in
// 0x007A0B50, broadcast with flag 0 (0x0079FF50). cdecl, bare `ret`.
void PublishSequenced_7a0c20(void* payload) {
    Record7a0060 record;
    OpenWindow7a0890(&record, 6);
    const unsigned sequence = Global<unsigned>(NFS_AT(bss_009B4228)) + 1u;
    Global<unsigned>(NFS_AT(bss_009B4228)) = sequence;
    ::nfs::net::BitStreamRecord::Write(&record, sequence, 0x20);
    PutPayload7a0b50(&record, payload);
    ::nfs::Named<Broadcast7a0060Fn>(&::nfs::net::Broadcast_79ff50)(6, &record, 0);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x007a0c20, nfs::net::PublishSequenced_7a0c20);
NFS_DIAGNOSTIC_CODE(0x007a0c20, nfs::net::PublishSequenced_7a0c20);
