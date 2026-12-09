#pragma once

namespace nfs::frontend { struct OnlineRacer; }

namespace nfs::net {

struct BitStreamRecord;

class SessionPacketDispatcher {
public:
    // 0x007A1400. The last word is carried by the drain caller but not read.
    static void Dispatch(unsigned source, const void* payload, unsigned bytes,
                         unsigned tagged) __attribute__((noipa));

    static void DrainPrimaryFragments(BitStreamRecord* reader, unsigned slot);
    static void RelayRacerEvent(BitStreamRecord* reader, unsigned key);
    static void RecordBestSample(BitStreamRecord* reader, unsigned key);
    // Read a complete slot index and activate that participant in the manager.
    static frontend::OnlineRacer* SelectParticipant(BitStreamRecord* reader)
        __attribute__((noipa));
    static frontend::OnlineRacer* SelectParticipantEntry(BitStreamRecord*)
        __attribute__((naked, noipa));
    static void ForwardNotice(BitStreamRecord* reader, unsigned source);
    static void DrainSecondaryFragments(BitStreamRecord* reader, unsigned slot);
    static void SetPeerMode(int id, unsigned on);
    static void ApplyPeerState(BitStreamRecord* reader, unsigned key);
    static void ForwardPlayerState(BitStreamRecord* reader, unsigned source);
    static void PublishStreamEvent(BitStreamRecord* reader, unsigned key);
};

}  // namespace nfs::net
