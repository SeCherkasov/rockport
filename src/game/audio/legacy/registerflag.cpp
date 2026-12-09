#include "game/audio/speech/pursuit_speech_catalog.h"
#include "game/audio/speech/scheduled_speech_event.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"
#include "core/original_data/location.h"
#include "game/audio/original_data/objects.h"

namespace nfs::shape3 {

// A name and a text are registered, with an uninitialised byte for the answer.
// The original leaves that byte alone too: `push ecx` only makes room for it.
template <unsigned Target, auto Name, auto Text, unsigned Kind,
          unsigned Extra>
unsigned RegisterFlag() {
    unsigned char slot;
    if constexpr (Target == 0x00713b20u) {
        return reinterpret_cast<unsigned>(::nfs::audio::ScheduledSpeechEvent::Schedule(
        Kind, reinterpret_cast<const void*>(&slot),
        static_cast<unsigned>(Text.Address()), static_cast<unsigned>(Name.Address()), reinterpret_cast<void*>(Extra)));
    } else {
        return CodeAt<unsigned(unsigned, void*, unsigned, unsigned,
                               unsigned)>(Target)(Kind, &slot, Text.Address(), Name.Address(),
                                                  Extra);
    }
}

}  // namespace nfs::shape3

namespace {

NFS_BIND_CODE(0x0071daa0, nfs::shape3::RegisterFlag<0x713b20u, NFS_COPY_LOCATION(bss_009923AC), ::nfs::audio::pursuit_speech::DescriptorLocation<::nfs::audio::pursuit_speech::Event::ExtraCops_RBWarning>{}, 0x1u, 0x0u>);
NFS_DIAGNOSTIC_CODE(0x0071daa0, nfs::shape3::RegisterFlag<0x713b20u, NFS_COPY_LOCATION(bss_009923AC), ::nfs::audio::pursuit_speech::DescriptorLocation<::nfs::audio::pursuit_speech::Event::ExtraCops_RBWarning>{}, 0x1u, 0x0u>);
NFS_BIND_CODE(0x0071dc00, nfs::shape3::RegisterFlag<0x713b20u, NFS_COPY_LOCATION(bss_009923FC), ::nfs::audio::pursuit_speech::DescriptorLocation<::nfs::audio::pursuit_speech::Event::ExtraCops_QuadrentForming>{}, 0x1u, 0x0u>);
NFS_DIAGNOSTIC_CODE(0x0071dc00, nfs::shape3::RegisterFlag<0x713b20u, NFS_COPY_LOCATION(bss_009923FC), ::nfs::audio::pursuit_speech::DescriptorLocation<::nfs::audio::pursuit_speech::Event::ExtraCops_QuadrentForming>{}, 0x1u, 0x0u>);
NFS_BIND_CODE(0x0071dc20, nfs::shape3::RegisterFlag<0x713b20u, NFS_COPY_LOCATION(bss_00992690), ::nfs::audio::pursuit_speech::DescriptorLocation<::nfs::audio::pursuit_speech::Event::ExtraCops_SuspectPossiblyGone>{}, 0x1u, 0x0u>);
NFS_DIAGNOSTIC_CODE(0x0071dc20, nfs::shape3::RegisterFlag<0x713b20u, NFS_COPY_LOCATION(bss_00992690), ::nfs::audio::pursuit_speech::DescriptorLocation<::nfs::audio::pursuit_speech::Event::ExtraCops_SuspectPossiblyGone>{}, 0x1u, 0x0u>);
NFS_BIND_CODE(0x0071dc40, nfs::shape3::RegisterFlag<0x713b20u, NFS_COPY_LOCATION(bss_0099254C), ::nfs::audio::pursuit_speech::DescriptorLocation<::nfs::audio::pursuit_speech::Event::ExtraCops_QuadrentMoving>{}, 0x1u, 0x0u>);
NFS_DIAGNOSTIC_CODE(0x0071dc40, nfs::shape3::RegisterFlag<0x713b20u, NFS_COPY_LOCATION(bss_0099254C), ::nfs::audio::pursuit_speech::DescriptorLocation<::nfs::audio::pursuit_speech::Event::ExtraCops_QuadrentMoving>{}, 0x1u, 0x0u>);
NFS_BIND_CODE(0x0071dc60, nfs::shape3::RegisterFlag<0x713b20u, NFS_COPY_LOCATION(bss_0099263C), ::nfs::audio::pursuit_speech::DescriptorLocation<::nfs::audio::pursuit_speech::Event::ExtraCops_OtherLead>{}, 0x1u, 0x0u>);
NFS_DIAGNOSTIC_CODE(0x0071dc60, nfs::shape3::RegisterFlag<0x713b20u, NFS_COPY_LOCATION(bss_0099263C), ::nfs::audio::pursuit_speech::DescriptorLocation<::nfs::audio::pursuit_speech::Event::ExtraCops_OtherLead>{}, 0x1u, 0x0u>);
NFS_BIND_CODE(0x0071dc80, nfs::shape3::RegisterFlag<0x713b20u, NFS_COPY_LOCATION(bss_00992574), ::nfs::audio::pursuit_speech::DescriptorLocation<::nfs::audio::pursuit_speech::Event::ExtraCops_PossibleSuspect>{}, 0x1u, 0x0u>);
NFS_DIAGNOSTIC_CODE(0x0071dc80, nfs::shape3::RegisterFlag<0x713b20u, NFS_COPY_LOCATION(bss_00992574), ::nfs::audio::pursuit_speech::DescriptorLocation<::nfs::audio::pursuit_speech::Event::ExtraCops_PossibleSuspect>{}, 0x1u, 0x0u>);
NFS_BIND_CODE(0x0071dca0, nfs::shape3::RegisterFlag<0x713b20u, NFS_COPY_LOCATION(bss_0099261C), ::nfs::audio::pursuit_speech::DescriptorLocation<::nfs::audio::pursuit_speech::Event::ExtraCops_WrongSuspect>{}, 0x1u, 0x0u>);
NFS_DIAGNOSTIC_CODE(0x0071dca0, nfs::shape3::RegisterFlag<0x713b20u, NFS_COPY_LOCATION(bss_0099261C), ::nfs::audio::pursuit_speech::DescriptorLocation<::nfs::audio::pursuit_speech::Event::ExtraCops_WrongSuspect>{}, 0x1u, 0x0u>);

}  // namespace
