#include "core/hook.h"
#include "game/containers/linked_list.h"
#include "game/runtime/exit_registry.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"

// The car sound-effect factories: sixty-one named emitters handed to the two
// lists that own them.
//
// Each entry of the table is a static descriptor already sitting in .data —
// {packed tag; name pointer; parent descriptor; factory pointer}. The later
// readers at 0x004E5770/0x004E5870 compare the tag, follow the +8 parent
// chain and call the +12 factory with the low nibble of tag byte +3.
// Separate source owners retain that prefix and any additional data.
// What this function does is pair each descriptor with the
// list that should hold it, and it does so sixty-one times in a row.
//
// The two lists are 0x009148BC (thirty-four entries) and 0x0091494C
// (twenty-seven). Which one an entry goes to does not follow from the entry —
// the split is the file's own, so the pairing is written out rather than
// computed.
//
// The descriptors are not in address order and there is no stride to exploit:
// the file registers them in the order the sound designers wrote them, and
// 0x008EFB3C is followed by 0x008EFB4C and then by 0x008EFB2C. That order is
// preserved here because the list keeps insertion order — the registration at
// 0x004EA670 pushes onto the tail — and anything that walks it sees this
// sequence.

namespace nfs::stl {
void* NFS_THISCALL ListLinkTail(void* self, unsigned value);
}  // namespace nfs::stl

namespace nfs::audio {
namespace {


containers::RingLinks* SoundControllerClasses() {
    return reinterpret_cast<containers::RingLinks*>(NFS_AT(bss_0091494C));
}
void ReleaseSoundControllerClasses() { SoundControllerClasses()->ClearPooled(); }
__attribute__((force_align_arg_pointer))
int InitializeSoundControllerClasses() {
    containers::RingLinks::InitializeSentinel(SoundControllerClasses());
    return runtime::ExitRegistry::RegisterAtExit(&ReleaseSoundControllerClasses);
}

containers::RingLinks* SoundEffectClasses() {
    return reinterpret_cast<containers::RingLinks*>(NFS_AT(bss_009148BC));
}
void ReleaseSoundEffectClasses() { SoundEffectClasses()->ClearPooled(); }
__attribute__((force_align_arg_pointer))
int InitializeSoundEffectClasses() {
    containers::RingLinks::InitializeSentinel(SoundEffectClasses());
    return runtime::ExitRegistry::RegisterAtExit(&ReleaseSoundEffectClasses);
}

containers::RingLinks* SoundStateClasses() {
    return reinterpret_cast<containers::RingLinks*>(NFS_AT(bss_009145B0));
}
void ReleaseSoundStateClasses() { SoundStateClasses()->ClearPooled(); }
__attribute__((force_align_arg_pointer))
int InitializeSoundStateClasses() {
    containers::RingLinks::InitializeSentinel(SoundStateClasses());
    return runtime::ExitRegistry::RegisterAtExit(&ReleaseSoundStateClasses);
}

struct Registration {
    unsigned descriptor;  // address of the packed tag at the descriptor prefix
    unsigned list;        // address of the list object that receives it
};

const Registration kRegistrations[] = {
    { NFS_AT_INT(data_008EFB3C), NFS_AT_INT(bss_009148BC) },  // [ 0] CARSFX_SingleGinsuEng
    { NFS_AT_INT(data_008EFB4C), NFS_AT_INT(bss_009148BC) },  // [ 1] CARSFX_DualGinsuEng
    { NFS_AT_INT(data_008EFB2C), NFS_AT_INT(bss_009148BC) },  // [ 2] CARSFX_AEMSEngine
    { NFS_AT_INT(data_008EFDD4), NFS_AT_INT(bss_009148BC) },  // [ 3] SFXObj_TruckFX
    { NFS_AT_INT(data_008EFDE4), NFS_AT_INT(bss_009148BC) },  // [ 4] CARSFX_TruckWoosh
    { NFS_AT_INT(data_008EFB5C), NFS_AT_INT(bss_009148BC) },  // [ 5] CARSFX_PreColWoosh
    { NFS_AT_INT(data_008EFADC), NFS_AT_INT(bss_009148BC) },  // [ 6] CARSFX_Skids
    { NFS_AT_INT(data_008EFA8C), NFS_AT_INT(bss_009148BC) },  // [ 7] CARSFX_RoadNoise
    { NFS_AT_INT(data_008EFA54), NFS_AT_INT(bss_009148BC) },  // [ 8] CARSFX_Shift
    { NFS_AT_INT(data_008EFA68), NFS_AT_INT(bss_009148BC) },  // [ 9] CARSFX_Turbo
    { NFS_AT_INT(data_008EFB6C), NFS_AT_INT(bss_009148BC) },  // [10] CARSFX_Nitrous
    { NFS_AT_INT(data_008EFA78), NFS_AT_INT(bss_009148BC) },  // [11] CARSFX_SparkChatter
    { NFS_AT_INT(data_008EFABC), NFS_AT_INT(bss_009148BC) },  // [12] CARSFX_WindNoise
    { NFS_AT_INT(data_008EFACC), NFS_AT_INT(bss_009148BC) },  // [13] CARSFX_WindWeather
    { NFS_AT_INT(data_008EFC70), NFS_AT_INT(bss_009148BC) },  // [14] CARSFX_BottomOut
    { NFS_AT_INT(data_008EFB7C), NFS_AT_INT(bss_009148BC) },  // [15] CARSFX_Rain
    { NFS_AT_INT(data_008EFBBC), NFS_AT_INT(bss_009148BC) },  // [16] SFXObj_Ambience
    { NFS_AT_INT(data_008EFB8C), NFS_AT_INT(bss_009148BC) },  // [17] SFXObj_Collision
    { NFS_AT_INT(data_008EFA40), NFS_AT_INT(bss_009148BC) },  // [18] SFX_Common
    { NFS_AT_INT(data_008EFB9C), NFS_AT_INT(bss_009148BC) },  // [19] SFXObj_Woosh
    { NFS_AT_INT(data_008EFBCC), NFS_AT_INT(bss_009148BC) },  // [20] SFXObj_Speech
    { NFS_AT_INT(data_008EFBFC), NFS_AT_INT(bss_009148BC) },  // [21] SFXObj_FEHUD
    { NFS_AT_INT(data_008EFCF4), NFS_AT_INT(bss_009148BC) },  // [22] CARSFX_Siren
    { NFS_AT_INT(data_008EFD58), NFS_AT_INT(bss_009148BC) },  // [23] SFXObj_PFEATrax
    { NFS_AT_INT(data_008EFC0C), NFS_AT_INT(bss_009148BC) },  // [24] CARSFX_TrafficEngine
    { NFS_AT_INT(data_008EFC2C), NFS_AT_INT(bss_009148BC) },  // [25] CARSFX_TrafficHorn
    { NFS_AT_INT(data_008EFC4C), NFS_AT_INT(bss_009148BC) },  // [26] CARSFX_TrafficWoosh
    { NFS_AT_INT(data_008EFB0C), NFS_AT_INT(bss_009148BC) },  // [27] CARSFX_TrafficSkids
    { NFS_AT_INT(data_008EFD68), NFS_AT_INT(bss_009148BC) },  // [28] SFXObj_Helicopter
    { NFS_AT_INT(data_008EFD84), NFS_AT_INT(bss_009148BC) },  // [29] SFXObj_NISStream
    { NFS_AT_INT(data_008EFD94), NFS_AT_INT(bss_009148BC) },  // [30] SFXObj_MomentStrm
    { NFS_AT_INT(data_008EFC80), NFS_AT_INT(bss_009148BC) },  // [31] SFXObj_Reverb
    { NFS_AT_INT(data_008EFDC4), NFS_AT_INT(bss_009148BC) },  // [32] SFXObj_WorldObject
    { NFS_AT_INT(data_008EFC3C), NFS_AT_INT(bss_009148BC) },  // [33] CARSFX_TruckHorn
    { NFS_AT_INT(data_008EE7D8), NFS_AT_INT(bss_0091494C) },  // [34] SFXCTL_Pathfinder
    { NFS_AT_INT(data_008EE704), NFS_AT_INT(bss_0091494C) },  // [35] SFXCTL_AccelTrans
    { NFS_AT_INT(data_008EE6E8), NFS_AT_INT(bss_0091494C) },  // [36] SFXCTL_Engine
    { NFS_AT_INT(data_008EE714), NFS_AT_INT(bss_0091494C) },  // [37] SFXCTL_HybridMotor
    { NFS_AT_INT(data_008EE724), NFS_AT_INT(bss_0091494C) },  // [38] SFXCTL_Physics
    { NFS_AT_INT(data_008EE744), NFS_AT_INT(bss_0091494C) },  // [39] SFXCTL_TruckPhysics
    { NFS_AT_INT(data_008EE6C8), NFS_AT_INT(bss_0091494C) },  // [40] SFXCTL_Shifting
    { NFS_AT_INT(data_008EE698), NFS_AT_INT(bss_0091494C) },  // [41] SFXCTL_Wheel
    { NFS_AT_INT(data_008EE754), NFS_AT_INT(bss_0091494C) },  // [42] SFXCTL_Tunnel
    { NFS_AT_INT(data_008EE76C), NFS_AT_INT(bss_0091494C) },  // [43] SFXCTL_MasterVol
    { NFS_AT_INT(data_008EE780), NFS_AT_INT(bss_0091494C) },  // [44] SFXCTL_GameState
    { NFS_AT_INT(data_008EFDA4), NFS_AT_INT(bss_0091494C) },  // [45] SFXCTL_3DMomentPos
    { NFS_AT_INT(data_008EEA98), NFS_AT_INT(bss_0091494C) },  // [46] SFXCTL_Helicopter
    { NFS_AT_INT(data_008EE7C0), NFS_AT_INT(bss_0091494C) },  // [47] SFXCTL_3DCarPos
    { NFS_AT_INT(data_008EFA14), NFS_AT_INT(bss_0091494C) },  // [48] SFXCTL_3DRearPos
    { NFS_AT_INT(data_008EE7A0), NFS_AT_INT(bss_0091494C) },  // [49] SFXCTL_3DColPos
    { NFS_AT_INT(data_008EE7B0), NFS_AT_INT(bss_0091494C) },  // [50] SFXCTL_3DScrapePos
    { NFS_AT_INT(data_008EFC1C), NFS_AT_INT(bss_0091494C) },  // [51] SFXCTL_3DTrafficPos
    { NFS_AT_INT(data_008EFDB4), NFS_AT_INT(bss_0091494C) },  // [52] SFXCTL_3DFountainPos
    { NFS_AT_INT(data_008EFBAC), NFS_AT_INT(bss_0091494C) },  // [53] SFXCTL_3DWooshPos
    { NFS_AT_INT(data_008EFAEC), NFS_AT_INT(bss_0091494C) },  // [54] SFXCTL_3DRightWheelPos
    { NFS_AT_INT(data_008EFAFC), NFS_AT_INT(bss_0091494C) },  // [55] SFXCTL_3DLeftWheelPos
    { NFS_AT_INT(data_008EFAAC), NFS_AT_INT(bss_0091494C) },  // [56] SFXCTL_3DRightWindPos
    { NFS_AT_INT(data_008EFA9C), NFS_AT_INT(bss_0091494C) },  // [57] SFXCTL_3DLeftWindPos
    { NFS_AT_INT(data_008EFDF4), NFS_AT_INT(bss_0091494C) },  // [58] SFXCTL_3DTrailerPos
    { NFS_AT_INT(data_008EEA88), NFS_AT_INT(bss_0091494C) },  // [59] SFXCTL_3DHeliPos
    { NFS_AT_INT(data_008EFBDC), NFS_AT_INT(bss_0091494C) },  // [60] SFXCTL_3DVoiceActorPos
};

constexpr unsigned kRegistrationCount =
    sizeof(kRegistrations) / sizeof(kRegistrations[0]);
static_assert(kRegistrationCount == 61, "");

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using ListLinkTailFn = decltype(::nfs::stl::ListLinkTail);

// 0x004EA670, thiscall with one stack argument, ret 4. A push onto the tail of
// a doubly-linked list, allocating the node from 0x00466410. That address is
// ours now (stl/listlink.cpp, one of seventeen identical copies), so the call
// goes by name -- through OriginalAt it would come straight back here.
void Register(void* list, const void* desc) {
    ::nfs::Named<ListLinkTailFn>(&::nfs::stl::ListLinkTail)(list, reinterpret_cast<unsigned>(desc));
}

}  // namespace

containers::RingLinks* ClearSoundClassRegistries() {
    ReleaseSoundEffectClasses();
    ReleaseSoundControllerClasses();
    return SoundStateClasses()->ClearPooled();
}

containers::RingLinks* ResetSoundClassRegistries() {
    ClearSoundClassRegistries();
    containers::RingLinks::InitializeSentinel(SoundEffectClasses());
    containers::RingLinks::InitializeSentinel(SoundControllerClasses());
    return containers::RingLinks::InitializeSentinel(SoundStateClasses());
}

void RegisterSFX() {
    for (unsigned i = 0; i < kRegistrationCount; ++i) {
        Register(reinterpret_cast<void*>(kRegistrations[i].list),
                 reinterpret_cast<const void*>(kRegistrations[i].descriptor));
    }
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004f2760, nfs::audio::RegisterSFX);
NFS_DIAGNOSTIC_CODE(0x004f2760, nfs::audio::RegisterSFX);

NFS_BIND_CODE(0x008859b0, nfs::audio::InitializeSoundControllerClasses);
NFS_DIAGNOSTIC_CODE(0x008859b0, nfs::audio::InitializeSoundControllerClasses);
NFS_BIND_CODE(0x008859d0, nfs::audio::InitializeSoundEffectClasses);
NFS_DIAGNOSTIC_CODE(0x008859d0, nfs::audio::InitializeSoundEffectClasses);
NFS_BIND_CODE(0x008859f0, nfs::audio::InitializeSoundStateClasses);
NFS_DIAGNOSTIC_CODE(0x008859f0, nfs::audio::InitializeSoundStateClasses);
NFS_BIND_CODE(0x004f2db0, nfs::audio::ClearSoundClassRegistries);
NFS_DIAGNOSTIC_CODE(0x004f2db0, nfs::audio::ClearSoundClassRegistries);
NFS_BIND_CODE(0x004f4bd0, nfs::audio::ResetSoundClassRegistries);
NFS_DIAGNOSTIC_CODE(0x004f4bd0, nfs::audio::ResetSoundClassRegistries);
