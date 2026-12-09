#pragma once
#include <cstdint>
namespace nfs::world {
struct SceneryCausality {
    std::uintptr_t vehicle=0;
    float time=0;
};
// Destroy_637D30 forwards a kind1 pair only from a claimed party to an
// unclaimed party. ReadCollision429A3A rejects a pinned kind2 recipient;
// PublishCollision4299B0 still forwards the notice when Recent declines CTS.
inline bool TransferSceneryCausality(SceneryCausality& recipient,
    const SceneryCausality& source,unsigned flags,bool first,unsigned kind,
    float now,bool& recent) {
    recent=false;
    if((flags&7u)!=1u || recipient.vehicle || !source.vehicle ||
       (kind==2u && (flags&(first?8u:0x20u))))return false;
    recipient=source;
    // The two input floats are exact in double; do not round their difference
    // before the original <=2 comparison or refresh the sender's notice time.
    recent=double(now)-double(source.time)<=2.0;
    // A scenery peer is not the player vehicle: ReadCollisionFacing leaves
    // blame=0 for this indirect kind1 recipient. HandleVehicleCollision sets
    // zeroTime; only the recent branch runs that handler before publication.
    if(recent && kind==1u)recipient.time=0.f;
    return true;
}
}
