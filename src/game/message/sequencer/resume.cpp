#include "game/message/sequencer/event_sequencer.h"
#include "game/message/sequencer/sequencer_timing.h"

#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/init/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::message {
namespace {
template<class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
}  // namespace

bool EventSequencerSystem::Resume(unsigned timeBits, unsigned value) {
    if (resumeTime >= NFS_OBJ(sharedFloatZero)) return false;
    StoreWord(this, offsetof(EventSequencerSystem, resumeTime), timeBits);
    return Publish(NFS_OBJ(bss_00920424), value);
}

unsigned EventSequencerSystem::FinishResume(float elapsed, unsigned value) {
    const float countdown = resumeTime;
    if (!(countdown >= NFS_OBJ(sharedFloatZero))) return 0;
    StoreWord(this, offsetof(EventSequencerSystem, resumeTime), 0xbf800000u);
    currentTime = ResumedSequencerTime(elapsed, countdown, currentTime);
    return Publish(NFS_OBJ(bss_00920430), value);
}

void EventSequencer::Resume(unsigned timeBits, unsigned value) {
    for (unsigned index = 0; index < Opaque(this)->systemCount; ++index) {
        Opaque(this)->SystemAt(index)->Resume(timeBits, value);
    }
}

bool EventSequencer::Publish(unsigned wanted, unsigned value) {
    bool published = false;
    for (unsigned index = 0; index < Opaque(this)->systemCount; ++index) {
        if (Opaque(this)->SystemAt(index)->Publish(wanted, value)) published = true;
    }
    return published;
}
}  // namespace nfs::message

namespace nfs::init {
bool NFS_THISCALL Start_644b20(void* self, unsigned time, unsigned value) {
    return static_cast<message::EventSequencerSystem*>(self)->Resume(time, value);
}
unsigned NFS_THISCALL Fire_644b50(void* self, float elapsed, unsigned value) {
    return static_cast<message::EventSequencerSystem*>(self)->FinishResume(elapsed, value);
}
void NFS_THISCALL Restart_645800(void* self, unsigned stamp, unsigned value) {
    static_cast<message::EventSequencer*>(self)->Resume(stamp, value);
}
bool NFS_THISCALL PublishIntoMatchingTables_645730(void* self, unsigned wanted, unsigned value) {
    return static_cast<message::EventSequencer*>(self)->Publish(wanted, value);
}
}  // namespace nfs::init

NFS_BIND_CODE(0x00644b20, nfs::init::Start_644b20);
NFS_DIAGNOSTIC_CODE(0x00644b20, nfs::init::Start_644b20);
NFS_BIND_CODE(0x00644b50, nfs::init::Fire_644b50);
NFS_DIAGNOSTIC_CODE(0x00644b50, nfs::init::Fire_644b50);
NFS_BIND_CODE(0x00645800, nfs::init::Restart_645800);
NFS_DIAGNOSTIC_CODE(0x00645800, nfs::init::Restart_645800);
NFS_BIND_CODE(0x00645730, nfs::init::PublishIntoMatchingTables_645730);
NFS_DIAGNOSTIC_CODE(0x00645730, nfs::init::PublishIntoMatchingTables_645730);
