#include "game/net/sessions/online_manager_storage.h"
#include "game/net/transport/session_packet_dispatcher.h"
#include "game/net/sessions/session_peer_table.h"
#include "game/net/legacy/bitstreamrecord.h"
#include "game/net/legacy/onlinemanager.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::race {
}  // namespace nfs::race



namespace nfs::sweep51 {

namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

// A read of a fixed address of the game, kept opaque so that -O3 cannot fold
// a walk over neighbouring words into addresses the original never names.
template <class T>
inline T& Global(unsigned address) {
    return *::nfs::OpaqueAt<T>(address);
}

}  // namespace

// -------------------------------------------------------- the second sweep

// 0x007A0EB0. A 0x409-byte builder is opened on the stack, filled with two
// fields and handed to 0x0079FEB0. The frame is 0x40C bytes and the object
// starts at its base: the byte at +0, the words at +0x400 and +0x404 and the
// byte at +0x408 are all the original writes itself.
void Publish_7a0eb0(unsigned first, unsigned second) {
    ::nfs::net::BitStreamRecord builder;
    reinterpret_cast<::nfs::net::OnlineManager*>(NFS_AT(onlineManagerStorage))->
        ActivateParticipant(second);
    const int base = NFS_OBJ(bss_009B45A8, .low);
    builder.payload[0] = 0u;
    builder.field_400 = 0u;
    builder.field_404 = 0u;
    builder.field_408 = 1u;
    int bound = 0x0e;
    if (base > bound) {
        bound = base;
    }
    const int ceiling = NFS_OBJ(bss_009B45A8, .high);
    if (bound > ceiling) {
        bound = ceiling;
    }
    ::nfs::net::BitStreamRecord::Write(&builder,
        static_cast<unsigned>(bound - base),
        NFS_OBJ(bss_009B45A8, .bit_count));
    ::nfs::net::BitStreamRecord::Write(
        &builder, second, 0x20);
    ::nfs::CodeAt<void(unsigned, unsigned, void*, unsigned)>(0x0079feb0u)(
        first, 0x0eu, &builder, 1u);
}

}  // namespace nfs::sweep51

namespace nfs::net {

// 0x007A1230. The three records at 0x009B4250 are searched by their second
// word; the walk runs to 0x009B42A4 in steps of 0x1C. When nothing matches the
// original still writes through the answer, and this keeps that.
void SessionPacketDispatcher::ApplyPeerState(BitStreamRecord* reader, unsigned key) {
    using ::nfs::sweep51::At;
    using ::nfs::sweep51::Publish_7a0eb0;

    unsigned value = 0u;
    ::nfs::net::BitStreamRecord::Read(reader, &value, 0x20);
    unsigned char* record = nullptr;
    unsigned char* entry = ::nfs::OpaqueAt<unsigned char>(::nfs::net::SessionPeerTableAddress());
    const int end = reinterpret_cast<int>(
        ::nfs::Opaque(entry + ::nfs::net::kSessionPeerTableSize));
    do {
        if (At<unsigned>(entry, 0x04) == key) {
            record = entry;
            break;
        }
        entry += 0x1c;
    } while (reinterpret_cast<int>(entry) < end);
    const unsigned previous = At<unsigned>(record, 0x10);
    At<unsigned>(record, 0x10) = value;
    if (value == 4u) {
        if (previous != 3u) {
            Publish_7a0eb0(key, At<unsigned>(record, 0x00));
        }
        return;
    }
    if (value != 6u) {
        return;
    }
    value = 0u;
    ::nfs::net::BitStreamRecord::Read(reader, &value, 0x20);
    At<unsigned>(record, 0x0c) = value;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x007a0eb0, nfs::sweep51::Publish_7a0eb0);
NFS_DIAGNOSTIC_CODE(0x007a0eb0, nfs::sweep51::Publish_7a0eb0);
NFS_BIND_CODE(0x007a1230, nfs::net::SessionPacketDispatcher::ApplyPeerState);
NFS_DIAGNOSTIC_CODE(0x007a1230, nfs::net::SessionPacketDispatcher::ApplyPeerState);
