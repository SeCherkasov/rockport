#include "game/runtime/flow/launch_flags.h"
#include "game/race/session/runtime_launch_options.h"
#include "game/race/session/session_race_settings.h"
#include "game/race/session/session_startup.h"
#include "game/runtime/flow/manager.h"

#include "core/original.h"
#include "core/hook.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
// Both native addresses 56EBC0/56EC20 bind this accepted mapping operation.
unsigned Identity_56ebc0(unsigned value);
}

namespace nfs::race {
namespace detail {
constexpr char defaultPlayerCar[] = "bmwm3gtre46";
constexpr char defaultRivalCar[] = "911turbo";
extern const char kOriginalEmptyName[] __asm__("sharedZeroSentinel");

constinit RuntimeLaunchOptions runtimeLaunchOptions{
    2000,
    defaultPlayerCar,
    defaultRivalCar,
    kOriginalEmptyName,
    kOriginalEmptyName,
    1,
    2,
    1,
    2,
    0x3f000000u,
    1,
    1,
    -1,
    ~0u,
    kOriginalEmptyName,
};
}  // namespace detail

// 667440 seeds SKIPFETRACKNUMBER only when no launch option selected it.
void SessionRaceSettings::InitializeStartupTrack() {
    auto& track = RuntimeLaunchOptions::Current().trackNumber;
    if (track == -1) track = 2000;
}

namespace {
using Word = unsigned __attribute__((may_alias));

unsigned ReadWord(unsigned address) {
    const unsigned held = *reinterpret_cast<const volatile Word*>(address);
    return held;
}
void WriteWord(unsigned address, unsigned value) {
    *reinterpret_cast<volatile Word*>(address) = value;
}
volatile SessionRaceSettings& CurrentFields() {
    return SessionRaceSettings::Current();
}
unsigned ReadSessionSubobject() {
    const unsigned session = ReadWord(NFS_AT(bss_0091CF90));
    return ReadWord(session + 0x10u);
}

// Held values preserve reads that precede intervening destination publications.
int CopyStartupFields() {
    auto& fields = CurrentFields();
    auto& launch = static_cast<volatile RuntimeLaunchOptions&>(RuntimeLaunchOptions::Current());
    const unsigned restarting = ReadWord(NFS_AT(retailOnlineEnabled));
    const unsigned firstWord = static_cast<unsigned>(launch.trackNumber);
    if (restarting != 0) fields.unk_44 = 1;
    const unsigned at0c = launch.startupScaleBits;
    const unsigned at14 = ReadWord(NFS_AT(bss_00926098));
    fields.unk_c = at0c;
    const unsigned laps = launch.lapCount;
    fields.lapCount = laps;
    const unsigned at50 = ReadWord(NFS_AT(bss_00926088));
    fields.trackCode = firstWord;
    const unsigned at04 = ReadWord(NFS_AT(bss_00926084));
    fields.unk_50 = at50;
    const bool marked = launch.startupMarker != 0;
    fields.unk_4 = at04;
    const unsigned at18 = ReadWord(NFS_AT(bss_0092609C));
    const unsigned sharedOption = launch.catchUp;
    fields.unk_14 = at14;
    const unsigned entries = launch.entryCount;
    fields.unk_18 = at18;
    const unsigned count = ReadWord(NFS_AT(bss_00926080));
    fields.unk_5c = sharedOption;
    fields.unk_54 = sharedOption;
    fields.unk_24 = entries;
    fields.unk_28 = count;
    fields.unk_35 = static_cast<unsigned char>(count + 2u);
    const int first = launch.firstOverride;
    fields.unk_36 = marked ? 1 : 0;
    fields.unk_34 = static_cast<unsigned char>(count + 1u);
    return first;
}
void ApplyOptionalSessionOverrides(int first) {
    if (first != -1) WriteWord(ReadSessionSubobject() + 0x88u, static_cast<unsigned>(first));
    const unsigned second = static_cast<volatile ::nfs::race::RuntimeLaunchOptions&>(::nfs::race::RuntimeLaunchOptions::Current()).secondOverride;
    if (second != ~0u) WriteWord(ReadSessionSubobject() + 0x88u, second);
}
void RestoreStartupFields() {
    const int first = CopyStartupFields();
    ApplyOptionalSessionOverrides(first);
}

void CopyEntryIndices(unsigned initialCount) {
    if (static_cast<int>(initialCount) <= 0) return;
    const unsigned source = ReadWord(NFS_AT(bss_0091CF90));
    auto& fields = CurrentFields();
    unsigned index = 0;
    while (index < static_cast<unsigned>(SessionRaceSettings::kStartupEntryIndexCapacity)) {
        const signed char value = *reinterpret_cast<const volatile signed char*>(source + index + 0xcu);
        SessionRaceSettings::StoreStartupEntryIndex(index, value);
        const unsigned bound = fields.unk_24;
        ++index;
        if (static_cast<int>(index) >= static_cast<int>(bound)) break;
    }
}
void CompleteStartupTransition() {
    const unsigned restarting = ReadWord(NFS_AT(retailOnlineEnabled));
    auto& fields = CurrentFields();
    fields.unk_64 = 0x3f800000u;
    fields.unk_68 = 0x3f800000u;
    fields.unk_78 = 0;
    if (restarting != 0) {
        CompleteSessionStartup();
        return;
    }
    if (ReadWord(NFS_AT(publishedGameFlow) + 0x20u) == 3) {
        ::nfs::game::GameFlowManager::Current().UnloadFrontend();
    } else {
        ::nfs::game::GameFlowManager::Current().RequestRegion();
    }
}
} // namespace

void SessionRaceSettings::RestoreFromStartupSettings() {
    RestoreStartupFields();
    auto& launch = static_cast<volatile RuntimeLaunchOptions&>(RuntimeLaunchOptions::Current());
    const unsigned mapped = ::nfs::frontend::Identity_56ebc0(
        launch.frontendMappingOption);
    WriteWord(ReadSessionSubobject() + 0x8cu, mapped);
    const unsigned mappedAgain = ::nfs::frontend::Identity_56ebc0(
        launch.frontendMappingOption);
    WriteWord(ReadSessionSubobject() + 0xa0u, mappedAgain);
    CopyEntryIndices(CurrentFields().unk_24);
    CompleteStartupTransition();
}
} // namespace nfs::race

NFS_BIND_CODE(0x00667440, nfs::race::SessionRaceSettings::InitializeStartupTrack);
NFS_DIAGNOSTIC_CODE(0x00667440, nfs::race::SessionRaceSettings::InitializeStartupTrack);
