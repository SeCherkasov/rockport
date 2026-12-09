#include "game/net/transport/session_packet_dispatcher.h"
#include "game/net/legacy/bitstreamrecord.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"

namespace nfs::net {
namespace {

// 0x007A1588: the other six entries go straight to the return instruction.
enum class SessionPacketKind : unsigned char {
    PrimaryFragments = 1,
    RacerEvent = 2,
    BestSample = 3,
    Notice = 5,
    SecondaryFragments = 7,
    PeerMode = 8,
    PeerState = 11,
    PlayerState = 13,
    StreamEvent = 15,
};

constexpr auto kKindWidth = NFS_DATA_LOCATION(bss_009B45A8, 0x12c);
constexpr auto kKindBase = NFS_DATA_LOCATION(bss_009B45A8, 0x130);

template <class T>
inline T Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

void SessionPacketDispatcher::Dispatch(unsigned source, const void* payload,
                                       unsigned bytes, unsigned /*tagged*/) {
    BitStreamRecord reader;
    reader.payload[0] = 0;
    reader.field_404 = 0;
    ::nfs::CopyBlock(reader.payload, payload, bytes);
    reader.field_408 = 0;
    const unsigned bitLength = bytes << 3;
    __builtin_memcpy(&reader.field_400, &bitLength, sizeof(bitLength));

    unsigned taken = 0;
    BitStreamRecord::Read(
        &reader, &taken, static_cast<int>(Global<unsigned>(NFS_LOCATION_ADDRESS(kKindWidth))));

    const auto kind = static_cast<SessionPacketKind>(static_cast<unsigned char>(
        Global<unsigned char>(NFS_LOCATION_ADDRESS(kKindBase)) + static_cast<unsigned char>(taken)));
    switch (kind) {
        case SessionPacketKind::PrimaryFragments:
            DrainPrimaryFragments(&reader, source);
            return;
        case SessionPacketKind::RacerEvent:
            RelayRacerEvent(&reader, source);
            return;
        case SessionPacketKind::BestSample:
            RecordBestSample(&reader, source);
            return;
        case SessionPacketKind::Notice:
            ForwardNotice(&reader, source);
            return;
        case SessionPacketKind::SecondaryFragments:
            DrainSecondaryFragments(&reader, source);
            return;
        case SessionPacketKind::PeerMode:
            SetPeerMode(static_cast<int>(source), 1u);
            return;
        case SessionPacketKind::PeerState:
            ApplyPeerState(&reader, source);
            return;
        case SessionPacketKind::PlayerState:
            ForwardPlayerState(&reader, source);
            return;
        case SessionPacketKind::StreamEvent:
            PublishStreamEvent(&reader, source);
            return;
        default:
            return;
    }
}

}  // namespace nfs::net

NFS_BIND_CODE(0x007a1400, nfs::net::SessionPacketDispatcher::Dispatch);
NFS_DIAGNOSTIC_CODE(0x007a1400, nfs::net::SessionPacketDispatcher::Dispatch);
