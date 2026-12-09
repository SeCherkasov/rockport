#include "game/audio/speech/current_sound_ai.h"
#include "game/audio/speech/pursuit_speech_receivers.h"
#include "game/audio/speech/scheduled_speech_event.h"
#include "core/original_data/location.h"
#include "game/nis/original_data/objects.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/nis/eaxcop.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::nis {
}  // namespace nfs::nis



// Seven copies of one report: build a two-word record on the frame and hand it
// to 0x00713B20 along with two objects of the copy's own.
//
// The second word of the record is 1 or 2, and which of the two is decided by
// the world at 0x00993CC8 and the state it holds at +0x184: two counts and two
// floats. The float half is written as it stands in the original rather than
// as the plainer `less than`, because `fcomp` calls an unordered pair less and
// C++ does not: the answer for a NaN must stay the original's.

namespace nfs::nis {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}



bool WithinBudget() {
    void* const world = *reinterpret_cast<void**>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
    void* const state = At<void*>(world, 0x184);
    if (At<int>(world, 0x104) >= At<signed char>(state, 0xb0)) {
        return true;
    }
    return At<float>(world, 0x140) >= At<float>(state, 0x94);
}

}  // namespace

template <auto First, auto Second>
void NFS_THISCALL ReportPair(void* self) {
    auto* const obj = static_cast<::nfs::nis::EAXCop*>(self);
    const unsigned record[2] = {obj->field_c,
                                WithinBudget() ? 2u : 1u};
    reinterpret_cast<unsigned>(::nfs::audio::ScheduledSpeechEvent::Schedule(
        8, reinterpret_cast<const void*>(record),
        static_cast<unsigned>(Second.Address()), static_cast<unsigned>(First.Address()), reinterpret_cast<void*>(self)));
}

}  // namespace nfs::nis

NFS_BIND_CODE(0x00718950, nfs::nis::ReportPair<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::RollingStrategy_CallToPositionRem>{}, ::nfs::audio::pursuit_speech::DescriptorLocation<::nfs::audio::pursuit_speech::Event::RollingStrategy_CallToPositionRem>{}>);
NFS_DIAGNOSTIC_CODE(0x00718950, nfs::nis::ReportPair<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::RollingStrategy_CallToPositionRem>{}, ::nfs::audio::pursuit_speech::DescriptorLocation<::nfs::audio::pursuit_speech::Event::RollingStrategy_CallToPositionRem>{}>);
NFS_BIND_CODE(0x007189c0, nfs::nis::ReportPair<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::RollingStrategy_StrategyExecute>{}, ::nfs::audio::pursuit_speech::DescriptorLocation<::nfs::audio::pursuit_speech::Event::RollingStrategy_StrategyExecute>{}>);
NFS_DIAGNOSTIC_CODE(0x007189c0, nfs::nis::ReportPair<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::RollingStrategy_StrategyExecute>{}, ::nfs::audio::pursuit_speech::DescriptorLocation<::nfs::audio::pursuit_speech::Event::RollingStrategy_StrategyExecute>{}>);
NFS_BIND_CODE(0x00718a30, nfs::nis::ReportPair<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_IntentToRam>{}, ::nfs::audio::pursuit_speech::DescriptorLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_IntentToRam>{}>);
NFS_DIAGNOSTIC_CODE(0x00718a30, nfs::nis::ReportPair<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_IntentToRam>{}, ::nfs::audio::pursuit_speech::DescriptorLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_IntentToRam>{}>);
NFS_BIND_CODE(0x00718b00, nfs::nis::ReportPair<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_LostSuspect>{}, ::nfs::audio::pursuit_speech::DescriptorLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_LostSuspect>{}>);
NFS_DIAGNOSTIC_CODE(0x00718b00, nfs::nis::ReportPair<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_LostSuspect>{}, ::nfs::audio::pursuit_speech::DescriptorLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_LostSuspect>{}>);
NFS_BIND_CODE(0x00718b70, nfs::nis::ReportPair<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Arrest_Arrest>{}, ::nfs::audio::pursuit_speech::DescriptorLocation<::nfs::audio::pursuit_speech::Event::Arrest_Arrest>{}>);
NFS_DIAGNOSTIC_CODE(0x00718b70, nfs::nis::ReportPair<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Arrest_Arrest>{}, ::nfs::audio::pursuit_speech::DescriptorLocation<::nfs::audio::pursuit_speech::Event::Arrest_Arrest>{}>);
NFS_BIND_CODE(0x00718be0, nfs::nis::ReportPair<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_LostVisual>{}, ::nfs::audio::pursuit_speech::DescriptorLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_LostVisual>{}>);
NFS_DIAGNOSTIC_CODE(0x00718be0, nfs::nis::ReportPair<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_LostVisual>{}, ::nfs::audio::pursuit_speech::DescriptorLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_LostVisual>{}>);
NFS_BIND_CODE(0x00718c50, nfs::nis::ReportPair<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_RegainVisual>{}, ::nfs::audio::pursuit_speech::DescriptorLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_RegainVisual>{}>);
NFS_DIAGNOSTIC_CODE(0x00718c50, nfs::nis::ReportPair<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_RegainVisual>{}, ::nfs::audio::pursuit_speech::DescriptorLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_RegainVisual>{}>);
