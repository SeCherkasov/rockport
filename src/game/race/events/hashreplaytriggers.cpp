#include "core/original_data/shared/text_tokens.h"
#include "core/field.h"
#include <cstddef>
#include "core/hook.h"
#include "core/original.h"
#include "game/camera/controllers/camera_track_kinds.h"
#include "game/race/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::str {
unsigned Hash(const char* text);
}  // namespace nfs::str



namespace nfs::race {

namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// A string constant of the image, read and never written, at exactly the
// address the original names.
const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

struct ReplayTriggerSample;
enum class ReplayTrigger { Nos, Jump, Speed, Corner, Burnout };

// These descriptors publish an AL-only predicate; each slot keeps its identity.
template <ReplayTrigger>
__attribute__((naked, noipa)) unsigned char DefaultReplayTrigger(
    const ReplayTriggerSample*) {
    asm volatile("xorb %%al, %%al\n\tret" ::: "eax", "cc");
}

// The playback callback for PowerSlide / ReplaySlide (0x0046EE50).
struct __attribute__((may_alias)) ReplaySlideSample {
    unsigned char opaque[0x84];
    float slideValue;
};
static_assert(offsetof(ReplaySlideSample, slideValue) == 0x84);

int IsPowerSlideActive(const ReplaySlideSample* sample) {
    return sample->slideValue < NFS_OBJ(sharedFloatZero) ? 1 : 0;
}

}  // namespace

// 0x00885040. Finish the statically populated NOS kind, then publish the
// other five camera track kinds in their native order.
void HashReplayTriggers_885040() {
    using HashFn = unsigned(const char*);
    HashFn* const hash = ::nfs::Named<HashFn>(&::nfs::str::Hash);

    auto& kinds = camera::CameraTrackKinds();
    kinds[0].replayKey = hash(Text(NFS_AT(rdata_008953C8)));
    kinds[0].key = hash(Text(NFS_AT(nosFieldToken)));

    kinds[1].name = Text(NFS_AT(rdata_008953BC));
    kinds[1].replayName = Text(NFS_AT(rdata_008953C8));
    kinds[1].weight = reinterpret_cast<camera::CameraTrackCallback>(CodeAddress(0x0046ebb0u));
    kinds[1].flag = reinterpret_cast<camera::CameraTrackCallback>(
        &DefaultReplayTrigger<ReplayTrigger::Jump>);
    kinds[1].replayKey = hash(Text(NFS_AT(rdata_008953C8)));
    kinds[1].key = hash(Text(NFS_AT(rdata_008953BC)));

    kinds[2].name = Text(NFS_AT(rdata_008953B4));
    kinds[2].replayName = Text(NFS_AT(rdata_008953C8));
    kinds[2].weight = reinterpret_cast<camera::CameraTrackCallback>(CodeAddress(0x0046ebf0u));
    kinds[2].flag = reinterpret_cast<camera::CameraTrackCallback>(
        &DefaultReplayTrigger<ReplayTrigger::Speed>);
    kinds[2].replayKey = hash(Text(NFS_AT(rdata_008953C8)));
    kinds[2].key = hash(Text(NFS_AT(rdata_008953B4)));

    kinds[3].name = Text(NFS_AT(rdata_0089539C));
    kinds[3].replayName = Text(NFS_AT(rdata_008953A4));
    kinds[3].weight = reinterpret_cast<camera::CameraTrackCallback>(CodeAddress(0x0046ec70u));
    kinds[3].flag = reinterpret_cast<camera::CameraTrackCallback>(
        &DefaultReplayTrigger<ReplayTrigger::Corner>);
    kinds[3].replayKey = hash(Text(NFS_AT(rdata_008953A4)));
    kinds[3].key = hash(Text(NFS_AT(rdata_0089539C)));

    kinds[4].name = Text(NFS_AT(rdata_00895384));
    kinds[4].replayName = Text(NFS_AT(rdata_0089538C));
    kinds[4].weight = reinterpret_cast<camera::CameraTrackCallback>(CodeAddress(0x0046ec90u));
    kinds[4].flag = reinterpret_cast<camera::CameraTrackCallback>(
        &DefaultReplayTrigger<ReplayTrigger::Burnout>);
    kinds[4].replayKey = hash(Text(NFS_AT(rdata_0089538C)));
    kinds[4].key = hash(Text(NFS_AT(rdata_00895384)));

    kinds[5].name = Text(NFS_AT(rdata_0089536C));
    kinds[5].replayName = Text(NFS_AT(rdata_00895378));
    kinds[5].weight = reinterpret_cast<camera::CameraTrackCallback>(CodeAddress(0x0046edb0u));
    kinds[5].flag = reinterpret_cast<camera::CameraTrackCallback>(&IsPowerSlideActive);
    kinds[5].replayKey = hash(Text(NFS_AT(rdata_00895378)));
    kinds[5].key = hash(Text(NFS_AT(rdata_0089536C)));
}

}  // namespace nfs::race

NFS_BIND_CODE(0x00885040, nfs::race::HashReplayTriggers_885040);
NFS_DIAGNOSTIC_CODE(0x00885040, nfs::race::HashReplayTriggers_885040);

NFS_BIND_CODE(0x0046eba0, nfs::race::DefaultReplayTrigger<nfs::race::ReplayTrigger::Nos>);
NFS_DIAGNOSTIC_CODE(0x0046eba0, nfs::race::DefaultReplayTrigger<nfs::race::ReplayTrigger::Nos>);

NFS_BIND_CODE(0x0046ebe0, nfs::race::DefaultReplayTrigger<nfs::race::ReplayTrigger::Jump>);
NFS_DIAGNOSTIC_CODE(0x0046ebe0, nfs::race::DefaultReplayTrigger<nfs::race::ReplayTrigger::Jump>);

NFS_BIND_CODE(0x0046ec60, nfs::race::DefaultReplayTrigger<nfs::race::ReplayTrigger::Speed>);
NFS_DIAGNOSTIC_CODE(0x0046ec60, nfs::race::DefaultReplayTrigger<nfs::race::ReplayTrigger::Speed>);

NFS_BIND_CODE(0x0046ec80, nfs::race::DefaultReplayTrigger<nfs::race::ReplayTrigger::Corner>);
NFS_DIAGNOSTIC_CODE(0x0046ec80, nfs::race::DefaultReplayTrigger<nfs::race::ReplayTrigger::Corner>);

NFS_BIND_CODE(0x0046eda0, nfs::race::DefaultReplayTrigger<nfs::race::ReplayTrigger::Burnout>);
NFS_DIAGNOSTIC_CODE(0x0046eda0, nfs::race::DefaultReplayTrigger<nfs::race::ReplayTrigger::Burnout>);
