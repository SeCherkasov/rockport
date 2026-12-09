#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/audio/speech/current_sound_ai.h"
#include "game/audio/speech/pursuit_speech_receivers.h"
#include "game/audio/speech/scheduled_speech_event.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/legacy/audiomem.h"
#include "game/memory/allocation/heap.h"
#include "game/memory/legacy/memory.h"
#include "game/string/string.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
void* NFS_THISCALL GetRoadblock_704e00(void* self);
}  // namespace nfs::audio
namespace nfs::nis {
}  // namespace nfs::nis



// PickCount, zSpeech.obj.

namespace nfs::math {
long double RandomScaled(float scale);
}  // namespace nfs::math

namespace nfs::sweep28 {
namespace {
template <class T>
T& AtGlobal(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

void ScheduleRecord(int kind, int* value, void* labels, void* counter,
                   int extra) {
        reinterpret_cast<unsigned>(::nfs::audio::ScheduledSpeechEvent::Schedule(
        kind, reinterpret_cast<const void*>(value),
        reinterpret_cast<unsigned>(labels), reinterpret_cast<unsigned>(counter), reinterpret_cast<void*>(extra)));
}

}  // namespace

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using RandomScaledFn = decltype(::nfs::math::RandomScaled);

// ---------------------------------------------------------------------------
// 0x0071DA00 .. 0x0071DB50  68, 68, 63, 65 and 69 bytes. Five reports of one
// number into the same five-argument sink at 0x00713B20, differing in how the
// number is arrived at and in which pair of tables it is reported against.
//
// The first two roll it when the caller passes nothing above zero; the third
// folds a signed range into one of three answers; the last two ask the world
// and count from one. The truncation the first two do is the CRT's _ftol,
// which is a cast here.
int PickCount_71da00(int requested) {
    int value = requested;
    if (value <= 0) {
        value = static_cast<int>(::nfs::Named<RandomScaledFn>(&::nfs::math::RandomScaled)(6.0f) +
                                 AtGlobal<float>(NFS_AT_INT(sharedFloat3)));
    }
    ScheduleRecord(4, &value, reinterpret_cast<void*>(static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::AnytimeEvents_Unit911Reply))),
                  reinterpret_cast<void*>(static_cast<int>(::nfs::audio::pursuit_speech::ReceiverAddress<::nfs::audio::pursuit_speech::Event::AnytimeEvents_Unit911Reply>())), 0);
    return value;
}

}  // namespace nfs::sweep28

namespace nfs::sweep28 {
int PickCount_71da50(int requested) {
    int value = requested;
    if (value <= 0) {
        value = static_cast<int>(::nfs::Named<RandomScaledFn>(&::nfs::math::RandomScaled)(4.0f) +
                                 AtGlobal<float>(NFS_AT_INT(sharedFloat3)));
    }
    ScheduleRecord(4, &value, reinterpret_cast<void*>(static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::Setup_MoreDetails))),
                  reinterpret_cast<void*>(NFS_AT_INT(bss_009926A0)), 0);
    return value;
}

}  // namespace nfs::sweep28

namespace nfs::sweep28 {
void PickCount_71dac0(int level) {
    int value;
    if (level <= -4) {
        value = 1;
    } else {
        value = 2 + 2 * static_cast<int>(level > 4);
    }
    ScheduleRecord(4, &value, reinterpret_cast<void*>(static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::ExtraCops_RBPosition))),
                  reinterpret_cast<void*>(NFS_AT_INT(bss_009924FC)), 0);
}

}  // namespace nfs::sweep28

namespace nfs::sweep28 {
namespace {
void* NFS_THISCALL Current_704e00(void* self) {
    return ::nfs::Named<void* NFS_THISCALL(void*)>(&::nfs::audio::GetRoadblock_704e00)(self);
}

}  // namespace

void PickCount_71db00(char flag) {
    void* const world = AtGlobal<void*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
    if (world == nullptr) {
        return;
    }
    if (Current_704e00(world) == nullptr) {
        return;
    }
    int value = 1 + static_cast<int>(flag != 0);
    ScheduleRecord(4, &value, reinterpret_cast<void*>(static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::ExtraCops_ExtraRBEngage))),
                  reinterpret_cast<void*>(NFS_AT_INT(bss_00993CA8)), 0);
}

}  // namespace nfs::sweep28

namespace nfs::sweep28 {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

}  // namespace

void PickCount_71db50() {
    void* const world = AtGlobal<void*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
    if (world == nullptr) {
        return;
    }
    void* const current = Current_704e00(world);
    if (current == nullptr) {
        return;
    }
    using AskFn = short NFS_THISCALL(void*);
    const short answer = At<AskFn**>(current, 0x00)[18](current);
    int value = 1 + static_cast<int>(answer > 0);
    ScheduleRecord(4, &value, reinterpret_cast<void*>(static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::ExtraCops_ExtraRBAverted))),
                  reinterpret_cast<void*>(NFS_AT_INT(bss_0099230C)), 0);
}

}  // namespace nfs::sweep28

NFS_BIND_CODE(0x0071da00, nfs::sweep28::PickCount_71da00);
NFS_DIAGNOSTIC_CODE(0x0071da00, nfs::sweep28::PickCount_71da00);
NFS_BIND_CODE(0x0071da50, nfs::sweep28::PickCount_71da50);
NFS_DIAGNOSTIC_CODE(0x0071da50, nfs::sweep28::PickCount_71da50);
NFS_BIND_CODE(0x0071dac0, nfs::sweep28::PickCount_71dac0);
NFS_DIAGNOSTIC_CODE(0x0071dac0, nfs::sweep28::PickCount_71dac0);
NFS_BIND_CODE(0x0071db00, nfs::sweep28::PickCount_71db00);
NFS_DIAGNOSTIC_CODE(0x0071db00, nfs::sweep28::PickCount_71db00);
NFS_BIND_CODE(0x0071db50, nfs::sweep28::PickCount_71db50);
NFS_DIAGNOSTIC_CODE(0x0071db50, nfs::sweep28::PickCount_71db50);
